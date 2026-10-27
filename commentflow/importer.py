"""Local imports and strict source identifiers. No unofficial video downloading."""

from __future__ import annotations

import csv
import hashlib
import re
from pathlib import Path
from urllib.parse import urlsplit, urlunsplit

from .models import ImportedMaterial

VIDEO_EXTENSIONS = frozenset({".mp4", ".mov", ".webm", ".mkv"})
MAX_CONTEXT_CHARS = 100_000
MAX_BATCH = 500


class ImportError(ValueError):
    """An actionable input validation error (not Python's module ImportError)."""


def _context(value: str) -> str:
    value = value.strip()
    if len(value) > MAX_CONTEXT_CHARS:
        raise ImportError("Контекст превышает 100 000 символов. Сократите текст.")
    return value


def normalize_url(url: str) -> tuple[str, str, str]:
    """Return canonical URL, platform, stable key. Never follows a redirect."""
    url = url.strip()
    if len(url) > 4096 or any(ord(c) < 32 for c in url):
        raise ImportError("Некорректная ссылка на ролик.")
    try:
        parsed = urlsplit(url)
        port = parsed.port
    except ValueError as exc:
        raise ImportError("Некорректная ссылка на ролик.") from exc
    if parsed.scheme.lower() != "https" or parsed.username or parsed.password or port not in (None, 443):
        raise ImportError("Используйте HTTPS-ссылку TikTok или Instagram без пароля и нестандартного порта.")
    host = (parsed.hostname or "").lower().rstrip(".")
    path = parsed.path.rstrip("/")
    if host in {"www.tiktok.com", "tiktok.com", "m.tiktok.com"}:
        match = re.fullmatch(r"/@[A-Za-z0-9_.-]+/video/(\d{5,30})", path)
        if match:
            key = f"tiktok:video:{match.group(1)}"
            host = "www.tiktok.com"
        else:
            match = re.fullmatch(r"/t/([A-Za-z0-9_-]{4,100})", path)
            if not match:
                raise ImportError("Нужна ссылка на конкретный ролик TikTok, а не на профиль или ленту.")
            host = "www.tiktok.com"
            key = f"tiktok:short:t:{match.group(1)}"
        platform = "TikTok"
    elif host in {"vm.tiktok.com", "vt.tiktok.com"}:
        if not re.fullmatch(r"/[A-Za-z0-9_-]{4,100}", path):
            raise ImportError("Некорректная короткая ссылка TikTok.")
        key = f"tiktok:short:{host}:{path[1:]}"
        platform = "TikTok"
    elif host in {"instagram.com", "www.instagram.com", "m.instagram.com"}:
        match = re.fullmatch(r"/(reel|reels|p)/([A-Za-z0-9_-]{3,100})", path)
        if not match:
            raise ImportError("Нужна ссылка на Reel или публикацию Instagram.")
        kind, code = match.groups()
        path = f"/{'reel' if kind == 'reels' else kind}/{code}"
        host = "www.instagram.com"
        key = f"instagram:{code}"
        platform = "Instagram"
    else:
        raise ImportError("Поддерживаются только ссылки TikTok и Instagram.")
    normalized = urlunsplit(("https", host, path + "/", "", ""))
    return normalized, platform, key


def import_url(url: str, context: str = "") -> ImportedMaterial:
    normalized, platform, key = normalize_url(url)
    return ImportedMaterial(source_key=key, platform=platform, url=normalized, context=_context(context))


def import_text(context: str, title: str = "") -> ImportedMaterial:
    context = _context(context)
    if not context:
        raise ImportError("Добавьте описание, субтитры или транскрипт ролика.")
    # Case-insensitive whitespace normalization catches accidental repeat pastes.
    digest = hashlib.sha256(" ".join(context.casefold().split()).encode("utf-8")).hexdigest()
    return ImportedMaterial(
        source_key=f"text:{digest}",
        platform="Текст",
        context=context,
        title=(title.strip() or context.splitlines()[0])[:150],
    )


def import_file(path: str, max_file_mb: int = 500) -> ImportedMaterial:
    file = Path(path).expanduser().resolve()
    if file.suffix.lower() not in VIDEO_EXTENSIONS:
        raise ImportError("Поддерживаются MP4, MOV, WEBM и MKV.")
    if not file.is_file():
        raise ImportError("Видеофайл не найден. Выберите его заново.")
    try:
        size = file.stat().st_size
        if size == 0:
            raise ImportError("Видеофайл пуст.")
        if size > max_file_mb * 1024 * 1024:
            raise ImportError(f"Размер видео превышает ограничение {max_file_mb} МБ.")
        digest = hashlib.sha256()
        with file.open("rb") as stream:
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(chunk)
    except OSError as exc:
        raise ImportError("Не удалось прочитать видео. Проверьте доступ к файлу.") from exc
    return ImportedMaterial(
        source_key=f"file:{digest.hexdigest()}",
        platform="Локальное видео",
        title=file.name,
        file_path=str(file),
    )


def import_csv(path: str) -> list[ImportedMaterial]:
    """CSV fields url/context/title; utf-8 BOM accepted; validates whole batch first."""
    file = Path(path)
    try:
        if file.stat().st_size > 20 * 1024 * 1024:
            raise ImportError("CSV превышает 20 МБ. Разделите импорт на части.")
        result = []
        with file.open("r", encoding="utf-8-sig", newline="") as stream:
            reader = csv.DictReader(stream)
            if not reader.fieldnames or "url" not in reader.fieldnames:
                raise ImportError("CSV должен содержать заголовок url; context и title необязательны.")
            for index, row in enumerate(reader, start=2):
                if len(result) >= MAX_BATCH:
                    raise ImportError(f"За один импорт допускается не более {MAX_BATCH} материалов.")
                if not any(value for value in row.values()):
                    continue
                try:
                    material = import_url(row.get("url") or "", row.get("context") or "")
                    material.title = (row.get("title") or "")[:150]
                    result.append(material)
                except (ValueError, TypeError) as exc:
                    raise ImportError(f"Строка {index}: {exc}") from exc
        return result
    except (OSError, UnicodeError, csv.Error) as exc:
        raise ImportError("Не удалось прочитать CSV. Используйте UTF-8 и поля url,context,title.") from exc
