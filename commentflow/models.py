from enum import StrEnum

from pydantic import BaseModel, Field


class Subject(StrEnum):
    RUSSIAN = "ЕГЭ по русскому языку"
    SOCIAL = "ЕГЭ по обществознанию"
    GENERAL = "Общая подготовка к ЕГЭ"
    OTHER = "Не относится к целевой тематике"
    UNKNOWN = "Недостаточно данных"


class Status(StrEnum):
    WAITING = "Ожидает"
    IMPORTING = "Получение данных"
    NEEDS_CONTEXT = "Нужен контекст"
    ANALYZING = "Анализ"
    GENERATING = "Генерация"
    VALIDATING = "Проверка"
    READY = "Готово"
    REVIEW = "Требуется проверка"
    ERROR = "Ошибка"
    CANCELLED = "Отменено"
    SKIPPED = "Пропущено"


class Analysis(BaseModel):
    topic: str
    subject: Subject
    summary: str
    main_points: list[str]
    emotion: str
    content_type: str
    suitable_response: str
    sufficient_context: bool
    confidence: float = Field(ge=0, le=1)
    warnings: list[str] = Field(default_factory=list)


class Candidate(BaseModel):
    text: str
    resource: str = ""


class Generation(BaseModel):
    comments: list[Candidate]


class QualityReport(BaseModel):
    passed: bool
    relevance: int = Field(ge=0, le=10)
    naturalness: int = Field(ge=0, le=10)
    factuality: int = Field(ge=0, le=10)
    reasons: list[str] = Field(default_factory=list)


class Settings(BaseModel):
    demo_mode: bool = True
    model: str = "gpt-4.1-mini"
    variants: int = Field(default=3, ge=1, le=5)
    retries: int = Field(default=2, ge=0, le=4)
    min_chars: int = Field(default=70, ge=10, le=1000)
    max_chars: int = Field(default=500, ge=30, le=2000)
    min_lines: int = Field(default=3, ge=1, le=8)
    max_lines: int = Field(default=4, ge=1, le=10)
    style: str = "Разговорный"
    banned: list[str] = Field(
        default_factory=lambda: [
            "реально",
            "вообще",
            "особенно",
            "в своё время",
            "мой главный совет",
            "проседают",
        ]
    )
    instructions: str = "Не выдумывай факты и личный опыт. Пиши естественно, без рекламных обещаний."
    subject_rules: dict[str, str] = Field(default_factory=dict)
    ffmpeg: str = "ffmpeg"
    whisper_model: str = "base"
    whisper_device: str = "cpu"
    media_quality: str = "Стандартное"
    max_file_mb: int = Field(default=500, ge=1, le=4000)
    max_duration_seconds: int = Field(default=600, ge=5, le=7200)
    cloud_vision: bool = False
    allow_cloud_text: bool = False
    allow_model_download: bool = False
    auto_process: bool = True
    clipboard_watch: bool = False
    theme: str = "Тёмная"
    max_requests_per_run: int = Field(default=60, ge=1, le=10000)
    token_budget: int = Field(default=100000, ge=100, le=10000000)
    advertising_disclosure: str = ""


class ImportedMaterial(BaseModel):
    source_key: str
    platform: str
    url: str = ""
    title: str = ""
    context: str = ""
    file_path: str = ""
    is_demo: bool = False


class MediaResult(BaseModel):
    transcript: str = ""
    frames: list[str] = Field(default_factory=list)
    warnings: list[str] = Field(default_factory=list)
