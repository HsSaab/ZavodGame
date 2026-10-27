"""Bounded FFmpeg preprocessing and opt-in local Whisper model downloads."""

from __future__ import annotations

import json
import math
import os
import shutil
import subprocess
import tempfile
import threading
import time
from collections.abc import Callable
from pathlib import Path

from .importer import import_file
from .models import MediaResult, Settings


class MediaError(RuntimeError):
    pass


class MediaCancelled(MediaError):
    pass


class MediaProcessor:
    """One processor per task. Frame paths remain valid until cleanup/context exit."""

    def __init__(self, settings: Settings, temp_root: Path):
        self.settings = settings
        root = Path(temp_root)
        root.mkdir(parents=True, exist_ok=True)
        self.directory = Path(tempfile.mkdtemp(prefix="media-", dir=root))
        self.model_cache = root.parent / "models"

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.cleanup()

    def cleanup(self) -> None:
        shutil.rmtree(self.directory, ignore_errors=True)

    @staticmethod
    def _check_cancel(cancel: threading.Event) -> None:
        if cancel.is_set():
            raise MediaCancelled("Обработка отменена.")

    def _run(self, args: list[str], cancel: threading.Event, timeout: float = 120) -> str:
        self._check_cancel(cancel)
        # File-backed output avoids pipe deadlocks and retains bounded diagnostic output.
        flags = subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0
        try:
            with tempfile.TemporaryFile() as stdout, tempfile.TemporaryFile() as stderr:
                process = subprocess.Popen(
                    args, stdout=stdout, stderr=stderr, stdin=subprocess.DEVNULL, creationflags=flags
                )
                started = time.monotonic()
                try:
                    while process.poll() is None:
                        self._check_cancel(cancel)
                        if time.monotonic() - started > timeout:
                            raise MediaError("Обработка видео заняла слишком много времени. Сократите ролик.")
                        cancel.wait(0.1)
                finally:
                    if process.poll() is None:
                        process.kill()
                        process.wait(timeout=10)
                if process.returncode:
                    raise MediaError("FFmpeg не смог прочитать видео. Проверьте, что файл не повреждён.")
                stdout.seek(0)
                return stdout.read(1024 * 1024).decode("utf-8", errors="replace")
        except FileNotFoundError as exc:
            raise MediaError(
                "FFmpeg/FFprobe не найден. Установите FFmpeg и укажите путь к ffmpeg.exe в настройках."
            ) from exc
        except PermissionError as exc:
            raise MediaError("Нет разрешения на запуск FFmpeg. Проверьте путь и права доступа.") from exc

    def _tools(self) -> tuple[str, str]:
        configured = self.settings.ffmpeg.strip() or "ffmpeg"
        ffmpeg = shutil.which(configured)
        if not ffmpeg:
            raise MediaError("FFmpeg не найден. Установите FFmpeg и задайте путь к ffmpeg.exe в настройках.")
        sibling = Path(ffmpeg).with_name("ffprobe.exe" if os.name == "nt" else "ffprobe")
        ffprobe = str(sibling) if sibling.is_file() else shutil.which("ffprobe")
        if not ffprobe:
            raise MediaError("FFprobe не найден. Установите полный комплект FFmpeg с ffprobe.exe.")
        return ffmpeg, ffprobe

    def process(
        self, file_path: str, cancel: threading.Event, progress: Callable[[str], None] | None = None
    ) -> MediaResult:
        progress = progress or (lambda _: None)
        self._check_cancel(cancel)
        material = import_file(file_path, self.settings.max_file_mb)
        ffmpeg, ffprobe = self._tools()
        progress("Проверка длительности видео")
        raw = self._run(
            [ffprobe, "-v", "error", "-show_format", "-show_streams", "-of", "json", material.file_path],
            cancel,
            timeout=30,
        )
        try:
            metadata = json.loads(raw)
            duration = float(metadata["format"]["duration"])
            streams = metadata["streams"]
            if not math.isfinite(duration) or duration <= 0:
                raise ValueError("duration")
        except (ValueError, KeyError, TypeError) as exc:
            raise MediaError("Не удалось определить длительность видео. Пересохраните ролик в MP4.") from exc
        if duration > self.settings.max_duration_seconds:
            raise MediaError(
                f"Видео длиннее {self.settings.max_duration_seconds} секунд. Сократите ролик или измените лимит."
            )
        if not any(stream.get("codec_type") == "video" for stream in streams):
            raise MediaError("В файле отсутствует видеодорожка.")
        result = MediaResult()
        count = 2 if self.settings.media_quality == "Быстрое" else 4
        for index in range(count):
            self._check_cancel(cancel)
            progress(f"Извлечение кадра {index + 1}/{count}")
            output = self.directory / f"frame-{index}.jpg"
            position = duration * (index + 0.5) / count
            self._run(
                [
                    ffmpeg,
                    "-nostdin",
                    "-hide_banner",
                    "-loglevel",
                    "error",
                    "-y",
                    "-ss",
                    str(position),
                    "-i",
                    material.file_path,
                    "-frames:v",
                    "1",
                    "-vf",
                    "scale=640:640:force_original_aspect_ratio=decrease",
                    "-q:v",
                    "3",
                    str(output),
                ],
                cancel,
            )
            if output.is_file() and output.stat().st_size:
                result.frames.append(str(output))
        if any(stream.get("codec_type") == "audio" for stream in streams):
            progress("Извлечение звука")
            audio = self.directory / "audio.wav"
            self._run(
                [
                    ffmpeg,
                    "-nostdin",
                    "-hide_banner",
                    "-loglevel",
                    "error",
                    "-y",
                    "-i",
                    material.file_path,
                    "-vn",
                    "-ac",
                    "1",
                    "-ar",
                    "16000",
                    "-c:a",
                    "pcm_s16le",
                    str(audio),
                ],
                cancel,
            )
            try:
                result.transcript = self._transcribe(audio, cancel, progress)
            except MediaCancelled:
                raise
            except MediaError as exc:
                result.warnings.append(str(exc))
        else:
            result.warnings.append(
                "В видео нет звука. Добавьте текстовый контекст или включите облачный анализ кадров."
            )
        if not result.transcript.strip():
            result.warnings.append(
                "Транскрипт отсутствует. По одному имени файла содержание не определяется."
            )
        return result

    def _transcribe(self, audio: Path, cancel: threading.Event, progress: Callable[[str], None]) -> str:
        self._check_cancel(cancel)
        try:
            from faster_whisper import WhisperModel
        except ModuleNotFoundError as exc:
            raise MediaError(
                "Распознавание речи не установлено. Установите пакет commentflow-ai[media]."
            ) from exc
        progress("Загрузка локальной модели распознавания")
        try:
            # CPU int8 is the reliable default; GPU is explicitly selected by the user.
            device = self.settings.whisper_device
            model = WhisperModel(
                self.settings.whisper_model,
                device=device,
                compute_type="float16" if device == "cuda" else "int8",
                cpu_threads=min(4, os.cpu_count() or 1),
                download_root=str(self.model_cache),
                local_files_only=not self.settings.allow_model_download,
            )
            self._check_cancel(cancel)
            segments, _ = model.transcribe(str(audio), beam_size=1, vad_filter=True)
            text = []
            for segment in segments:
                self._check_cancel(cancel)
                progress(f"Распознавание речи — {int(segment.end)} с")
                text.append(segment.text.strip())
            return " ".join(text)
        except MediaCancelled:
            raise
        except Exception as exc:
            if not self.settings.allow_model_download:
                raise MediaError(
                    "Локальная модель распознавания недоступна. Разрешите загрузку модели в настройках или добавьте транскрипт вручную."
                ) from exc
            raise MediaError(
                "Не удалось запустить распознавание. Проверьте доступ к модели, свободное место и выбор CPU/GPU в настройках."
            ) from exc
