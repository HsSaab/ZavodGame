import shutil
import subprocess
import sys
import threading
import time

import pytest

from commentflow.media import MediaCancelled, MediaError, MediaProcessor
from commentflow.models import Settings


@pytest.fixture
def video(tmp_path):
    if not shutil.which("ffmpeg") or not shutil.which("ffprobe"):
        pytest.skip("FFmpeg is required for actual media smoke checks")
    output = tmp_path / "input.mp4"
    subprocess.run(
        [
            "ffmpeg",
            "-nostdin",
            "-v",
            "error",
            "-y",
            "-f",
            "lavfi",
            "-i",
            "color=c=blue:s=160x120:d=6",
            "-c:v",
            "mpeg4",
            str(output),
        ],
        check=True,
    )
    return output


def test_real_ffmpeg_extracts_frames_and_cleans_owned_temps(video, tmp_path):
    with MediaProcessor(Settings(), tmp_path / "temp") as processor:
        result = processor.process(str(video), threading.Event())
        assert len(result.frames) == 4
        assert not result.transcript
        assert any("нет звука" in warning for warning in result.warnings)
        directory = processor.directory
        for path in result.frames:
            assert __import__("pathlib").Path(path).read_bytes().startswith(b"\xff\xd8")
    assert not directory.exists()
    assert video.exists()


def test_duration_rejected_before_transcription(video, tmp_path):
    with MediaProcessor(Settings(max_duration_seconds=5), tmp_path / "temp") as processor:
        with pytest.raises(MediaError, match="длиннее"):
            processor.process(str(video), threading.Event())
        assert not list(processor.directory.iterdir())


def test_missing_ffmpeg_has_actionable_message(tmp_path):
    with (
        MediaProcessor(Settings(ffmpeg="/definitely/missing/ffmpeg"), tmp_path / "temp") as processor,
        pytest.raises(MediaError, match="FFmpeg не найден"),
    ):
        processor._tools()


def test_cancellation_kills_active_subprocess(tmp_path):
    event = threading.Event()
    timer = threading.Timer(0.2, event.set)
    with MediaProcessor(Settings(), tmp_path / "temp") as processor:
        timer.start()
        started = time.monotonic()
        try:
            with pytest.raises(MediaCancelled):
                processor._run([sys.executable, "-c", "import time; time.sleep(30)"], event)
        finally:
            timer.cancel()
        assert time.monotonic() - started < 5


def test_corrupt_media_rejected(video, tmp_path):
    video.write_bytes(b"not a media container")
    with (
        MediaProcessor(Settings(), tmp_path / "temp") as processor,
        pytest.raises(MediaError, match="не смог прочитать"),
    ):
        processor.process(str(video), threading.Event())


def test_actual_audio_extraction_is_mono_16khz(video, tmp_path, monkeypatch):
    import wave

    combined = tmp_path / "with-audio.mp4"
    subprocess.run(
        [
            "ffmpeg",
            "-nostdin",
            "-v",
            "error",
            "-y",
            "-i",
            str(video),
            "-f",
            "lavfi",
            "-i",
            "sine=frequency=440:sample_rate=44100:duration=6",
            "-c:v",
            "copy",
            "-c:a",
            "aac",
            "-shortest",
            str(combined),
        ],
        check=True,
    )
    with MediaProcessor(Settings(), tmp_path / "temp") as processor:

        def inspect_pcm(path, cancel, progress):
            with wave.open(str(path)) as wav:
                assert wav.getnchannels() == 1
                assert wav.getframerate() == 16000
                assert wav.getsampwidth() == 2
                assert wav.getnframes() >= 16000 * 5
            return "Тестовый транскрипт, распознавание в этом тесте подменено"

        monkeypatch.setattr(processor, "_transcribe", inspect_pcm)
        result = processor.process(str(combined), threading.Event())
        assert result.transcript.startswith("Тестовый транскрипт")
        assert len(result.frames) == 4
