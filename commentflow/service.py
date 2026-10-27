"""Application use cases and a durable, single-worker task queue."""

from __future__ import annotations

import logging
import shutil
import threading
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import keyring
from PySide6.QtCore import QObject, QTimer, Signal

from .credentials import ensure_secure_backend
from .database import Database
from .importer import import_csv, import_file, import_text, import_url
from .media import MediaCancelled, MediaProcessor
from .models import Analysis, Candidate, ImportedMaterial, QualityReport, Settings, Status, Subject
from .provider import OpenAIProvider, ProviderError
from .quality import validate_local

log = logging.getLogger(__name__)


class AppService(QObject):
    changed = Signal()
    message = Signal(str)
    progress = Signal(int, str)
    models_available = Signal(list)

    def __init__(self, data_dir: Path, provider_factory=None):
        super().__init__()
        self.data_dir = Path(data_dir)
        self.data_dir.mkdir(parents=True, exist_ok=True)
        self.db = Database(self.data_dir / "commentflow.sqlite3")
        self.settings = self.db.load_settings()
        self.executor = ThreadPoolExecutor(max_workers=1, thread_name_prefix="commentflow")
        self.events: dict[int, threading.Event] = {}
        self.lock = threading.RLock()
        self.closing = False
        self._import_cancel = threading.Event()
        self.provider_factory = provider_factory or OpenAIProvider
        self._provider = None
        self._provider_signature = None
        self._session_usage = {"requests": 0, "input_tokens": 0, "output_tokens": 0, "estimated_tokens": 0}
        self._session_key = ""
        self._restore()

    def _restore(self):
        # Only jobs which provably never started can be resumed automatically.
        with self.db.connection() as c:
            interrupted = [r[0] for r in c.execute("SELECT material_id FROM tasks WHERE state='running'")]
            queued = [r[0] for r in c.execute("SELECT material_id FROM tasks WHERE state='queued'")]
        for ident in interrupted:
            self.db.update_material(
                ident,
                status=Status.ERROR,
                error="Предыдущий сеанс прерван. Результат последнего API-запроса может быть неизвестен. Проверьте сохранённые варианты и продолжите вручную.",
            )
            self.db.set_task(ident, "interrupted")
        if queued:
            QTimer.singleShot(0, lambda: [self.process(i) for i in queued])

    def get_key(self):
        if self._session_key:
            return self._session_key
        try:
            ensure_secure_backend()
            return keyring.get_password("CommentFlow AI", "openai") or ""
        except Exception:
            return ""

    def store_key(self, key):
        try:
            ensure_secure_backend()
            if key.strip():
                keyring.set_password("CommentFlow AI", "openai", key.strip())
            else:
                if keyring.get_password("CommentFlow AI", "openai") is not None:
                    keyring.delete_password("CommentFlow AI", "openai")
            self._session_key = key.strip()
            self.message.emit(
                "API-ключ сохранён в системном хранилище."
                if key.strip()
                else "API-ключ удалён из системного хранилища."
            )
        except Exception:
            # Never fall back to plaintext or an arbitrary third-party file backend.
            if not key.strip():
                raise ValueError(
                    "Не удалось удалить API-ключ. Проверьте системное хранилище. Удаление не подтверждено."
                ) from None
            self.message.emit(
                "Защищённое хранилище недоступно. Ключ не сохранён. В Windows проверьте службу диспетчера учётных данных."
            )
            raise ValueError(
                "Не удалось сохранить ключ в системном хранилище. Ключ не записан в файл."
            ) from None

    def save_settings(self, settings):
        settings = Settings.model_validate(settings)
        if settings.min_chars > settings.max_chars or settings.min_lines > settings.max_lines:
            raise ValueError("Минимальная длина не должна превышать максимальную")
        if settings.model.strip() == "":
            raise ValueError("Укажите модель API")
        self.db.save_settings(settings)
        self.settings = settings
        self.changed.emit()

    def _remember_usage(self, payload):
        self.db.record_usage(payload)
        for name in self._session_usage:
            self._session_usage[name] += int(payload.get(name, 0) or 0)
        self.changed.emit()

    def _get_provider(self, settings):
        key = self.get_key()
        signature = (key, settings.model_dump_json())
        if self._provider is None or signature != self._provider_signature:
            provider = self.provider_factory(key, settings, self._remember_usage)
            if self._provider:
                self._provider.close()
            # Settings changes do not reset session spending limits.
            for name, value in self._session_usage.items():
                setattr(provider, name, value)
            self._provider = provider
            self._provider_signature = signature
        return self._provider

    def connection_test(self):
        def work():
            try:
                models = self._get_provider(self.settings.model_copy(deep=True)).connection_test()
                self.models_available.emit(models)
                self.message.emit(
                    f"Соединение установлено. Доступно моделей: {len(models)}. Поддержка Structured Outputs проверяется при обработке."
                )
            except Exception as exc:
                self._report_error(exc)

        self.executor.submit(work)

    def add_url(self, url, context=""):
        ident = self.db.add_material(import_url(url, context))
        self.changed.emit()
        if self.settings.auto_process:
            self.process(ident)
        return ident

    def add_text(self, context, title=""):
        ident = self.db.add_material(import_text(context, title))
        self.changed.emit()
        if self.settings.auto_process:
            self.process(ident)
        return ident

    def add_urls(self, urls, context=""):
        added, errors = [], []
        for url in urls.splitlines():
            if not url.strip():
                continue
            try:
                added.append(self.add_url(url.strip(), context))
            except ValueError as exc:
                errors.append(str(exc))
            if len(added) >= 500:
                break
        if errors:
            self.message.emit(f"Добавлено {len(added)}. Ошибок: {len(errors)}. {errors[0]}")
        return added

    def _background_import(self, paths, csv=False):
        import_cancel = self._import_cancel

        # Hashing and CSV IO are performed off the GUI thread, before entering processing queue.
        def work():
            for path in paths:
                if self.closing or import_cancel.is_set():
                    break
                try:
                    items = import_csv(path) if csv else [import_file(path, self.settings.max_file_mb)]
                    for item in items:
                        if self.closing or import_cancel.is_set():
                            break
                        ident = self.db.add_material(item)
                        self.changed.emit()
                        if self.settings.auto_process:
                            self.process(ident)
                except Exception as exc:
                    self._report_error(exc)

        self.executor.submit(work)
        return []

    def add_files(self, paths):
        return self._background_import(paths)

    def add_csv(self, path):
        return self._background_import([path], csv=True)

    def update_context(self, material_id, context, subject_override=""):
        if len(context) > 100000:
            raise ValueError("Контекст ограничен 100 000 символов")
        if subject_override and subject_override not in list(Subject):
            raise ValueError("Неизвестный предмет")
        with self.lock:
            if material_id in self.events:
                raise ValueError("Сначала отмените обработку и дождитесь завершения задачи")
            self.db.update_material(
                material_id,
                context=context,
                subject_override=subject_override,
                analysis=None,
                error="",
                status=Status.WAITING,
            )
            # Context changes invalidate pending and old quality assessments, never erase history.
            for comment in self.db.comments(material_id):
                if comment["status"] not in {"Опубликовано"}:
                    self.db.edit_comment(comment["id"], comment["text"])
        self.changed.emit()

    def process(self, material_id, force=False, feedback=""):
        with self.lock:
            if self.closing or material_id in self.events:
                return
            row = self.db.get_material(material_id)
            if not row:
                return
            if not force and row["status"] in {Status.READY, Status.REVIEW, Status.SKIPPED}:
                return
            event = threading.Event()
            self.events[material_id] = event
            self.db.set_task(material_id, "queued")
            self.db.update_material(material_id, status=Status.WAITING, error="")
            self.executor.submit(self._run, material_id, event, force, feedback)
        self.changed.emit()

    def regenerate(self, material_id, feedback=""):
        self.process(material_id, force=True, feedback=feedback)

    def cancel(self, material_id=None):
        with self.lock:
            if material_id is None:
                self._import_cancel.set()
                self._import_cancel = threading.Event()
            for ident, event in self.events.items():
                if material_id is None or ident == material_id:
                    event.set()
        self.changed.emit()

    def _check(self, event):
        if event.is_set():
            raise MediaCancelled("Задача отменена. Уже выполненные запросы API могут быть оплачены.")

    def _stage(self, ident, status, detail=""):
        self.db.update_material(ident, status=status, error=detail)
        self.progress.emit(ident, detail or str(status))
        self.changed.emit()

    def _run(self, ident, event, force, feedback):
        # A graceful close preserves work which never started; it resumes next launch.
        if self.closing:
            with self.lock:
                self.events.pop(ident, None)
            self.changed.emit()
            return
        settings = self.settings.model_copy(deep=True)
        task_state = "done"
        try:
            self._check(event)
            if not self.db.get_material(ident):
                return
            self.db.set_task(ident, "running")
            row = self.db.get_material(ident)
            if row["is_demo"]:
                self._run_demo(ident, event)
                return
            if settings.demo_mode:
                self._stage(
                    ident,
                    Status.NEEDS_CONTEXT,
                    "Деморежим не анализирует пользовательские материалы. Откройте демонстрационный пример либо отключите деморежим и настройте API.",
                )
                return
            with MediaProcessor(settings, self.data_dir / "temp") as media:
                context, frames = row["context"], []
                if row["file_path"] and not row["analysis"]:
                    self._stage(ident, Status.IMPORTING)
                    result = media.process(
                        row["file_path"], event, lambda text: self.progress.emit(ident, text)
                    )
                    if result.transcript:
                        context += "\n\nТранскрипт локального видео\n" + result.transcript
                        self.db.update_material(ident, context=context)
                    frames = result.frames if settings.cloud_vision else []
                    if result.warnings:
                        self.progress.emit(ident, " ".join(result.warnings))
                    if not context.strip() and not frames:
                        self._stage(
                            ident,
                            Status.NEEDS_CONTEXT,
                            " ".join(result.warnings) or "Добавьте описание или субтитры.",
                        )
                        return
                if not context.strip() and not frames:
                    self._stage(
                        ident,
                        Status.NEEDS_CONTEXT,
                        "Публичная ссылка не даёт доступа к содержимому. Добавьте описание, субтитры или своё локальное видео. Авторизованные API платформ не подключены; обход ограничений не выполняется.",
                    )
                    return
                self._check(event)
                if not settings.allow_cloud_text:
                    raise ProviderError("Разрешите отправку контекста в OpenAI в настройках приватности.")
                provider = self._get_provider(settings)
                if row["analysis"]:
                    analysis = Analysis.model_validate_json(row["analysis"])
                else:
                    self._stage(ident, Status.ANALYZING)
                    analysis = provider.analyze(context, row["subject_override"], frames)
                    if row["subject_override"] and analysis.sufficient_context:
                        analysis.subject = Subject(row["subject_override"])
                    self.db.save_analysis(ident, analysis)
                self._check(event)
                if not analysis.sufficient_context or analysis.subject == Subject.UNKNOWN:
                    self._stage(
                        ident,
                        Status.NEEDS_CONTEXT,
                        " ".join(analysis.warnings)
                        or "Модель не получила достаточно контекста. Дополните описание.",
                    )
                    return
                if analysis.subject == Subject.OTHER:
                    self._stage(ident, Status.SKIPPED, "Материал не относится к подготовке к ЕГЭ.")
                    return
                history_rows = [r for r in self.db.recent_comments() if r["status"] != "Ожидает проверки"]
                # Provider/history expect the most recent entry last. Pending rows are not
                # previous comments and must not match themselves when a task is resumed.
                history = [r["text"] for r in reversed(history_rows)]
                previous_resource = next((r["resource"] for r in history_rows if r["resource"]), "")
                resources, facts = self.db.resources(), self.db.facts()
                # A saved pending batch survives failures in semantic validation. Regenerate is explicit.
                pending = [r for r in self.db.comments(ident) if r["status"] == "Ожидает проверки"]
                if pending and not force:
                    candidates = [Candidate(text=r["text"], resource=r["resource"]) for r in pending]
                else:
                    self._stage(ident, Status.GENERATING)
                    generated = provider.generate(
                        context, analysis, history, resources, facts, [feedback] if feedback else []
                    )
                    candidates = generated.comments
                    if len(candidates) != settings.variants:
                        raise ProviderError(
                            f"Модель вернула {len(candidates)} вариантов вместо {settings.variants}. Запустите генерацию вручную."
                        )
                    pending_report = QualityReport(
                        passed=False,
                        relevance=0,
                        naturalness=0,
                        factuality=0,
                        reasons=["Семантическая проверка ещё не завершена."],
                    )
                    for candidate in candidates:
                        self.db.add_comment(ident, candidate, pending_report, "Ожидает проверки")
                    pending = self.db.comments(ident)[-len(candidates) :]
                for candidate, stored in zip(candidates, pending):
                    self._check(event)
                    report = None
                    for attempt in range(settings.retries + 1):
                        self._check(event)
                        self._stage(ident, Status.VALIDATING)
                        reasons = validate_local(
                            candidate, analysis, settings, history, resources, previous_resource
                        )
                        report = provider.validate(context, analysis, candidate, history, facts)
                        if min(report.relevance, report.naturalness, report.factuality) < 7:
                            reasons.append("Одна из оценок ИИ ниже 7/10.")
                        if not report.passed and not report.reasons:
                            reasons.append("Семантическая проверка не пройдена.")
                        report.reasons = list(dict.fromkeys(reasons + report.reasons))
                        report.passed = report.passed and not report.reasons
                        self._save_checked(stored["id"], candidate, report)
                        if report.passed or attempt == settings.retries:
                            break
                        self._check(event)
                        self._stage(ident, Status.GENERATING)
                        # Regenerate a single failed candidate without re-requesting successful variants.
                        old_count = provider.settings.variants
                        provider.settings.variants = 1
                        try:
                            replacement = provider.generate(
                                context, analysis, history, resources, facts, report.reasons
                            )
                        finally:
                            provider.settings.variants = old_count
                        if len(replacement.comments) != 1:
                            raise ProviderError(
                                "Исправление должно вернуть один вариант. Проверьте сохранённый результат."
                            )
                        candidate = replacement.comments[0]
                        # Persist the paid replacement before another network call. A failure
                        # during its semantic review resumes validation, not paid generation.
                        with self.db.connection() as c:
                            c.execute(
                                "UPDATE comments SET text=?,resource=?,quality=?,status=? WHERE id=?",
                                (
                                    candidate.text,
                                    candidate.resource,
                                    QualityReport(
                                        passed=False,
                                        relevance=0,
                                        naturalness=0,
                                        factuality=0,
                                        reasons=["Исправленный вариант ожидает семантической проверки."],
                                    ).model_dump_json(),
                                    "Ожидает проверки",
                                    stored["id"],
                                ),
                            )
                    history.append(candidate.text)
                    if candidate.resource:
                        previous_resource = candidate.resource
                    self.changed.emit()
                final = (
                    Status.REVIEW
                    if any(c["status"] == Status.REVIEW for c in self.db.comments(ident))
                    else Status.READY
                )
                self._stage(ident, final)
        except MediaCancelled as exc:
            if self.closing:
                task_state = "interrupted"
                self._stage(
                    ident,
                    Status.ERROR,
                    "Приложение закрыто во время обработки. Сохранённые результаты доступны. Продолжите вручную, чтобы избежать повторного платного запроса.",
                )
            else:
                self._stage(ident, Status.CANCELLED, str(exc))
        except Exception as exc:
            message = self._safe_error(exc)
            if self.db.get_material(ident):
                self._stage(ident, Status.ERROR, message)
            log.warning("Task %s failed (%s)", ident, type(exc).__name__)
        finally:
            if self.db.get_material(ident):
                self.db.set_task(ident, task_state)
            with self.lock:
                self.events.pop(ident, None)
            self.changed.emit()

    def _save_checked(self, comment_id, candidate, report):
        with self.db.connection() as c:
            c.execute(
                "UPDATE comments SET text=?,resource=?,quality=?,status=? WHERE id=?",
                (
                    candidate.text,
                    candidate.resource,
                    report.model_dump_json(),
                    Status.READY if report.passed else Status.REVIEW,
                    comment_id,
                ),
            )

    def seed_demo(self):
        ident = self.db.add_material(
            ImportedMaterial(
                source_key="demo:exam-russian-v1",
                platform="Демонстрация",
                title="ДЕМО • Как готовиться к заданию с паронимами",
                context="Учебный демонстрационный пример, не реальный ролик. Автор советует готовиться к ЕГЭ по русскому через пары паронимов в контексте и разбирать ошибки после небольших тестов.",
                is_demo=True,
            )
        )
        if not self.db.comments(ident):
            self.process(ident, force=True)
        self.changed.emit()
        return ident

    def _run_demo(self, ident, event):
        self._check(event)
        self._stage(ident, Status.ANALYZING, "ДЕМО • Подготовленный пример. Запросов к ИИ нет.")
        analysis = Analysis(
            topic="Паронимы в контексте",
            subject=Subject.RUSSIAN,
            summary="Демонстрационный материал о тренировке паронимов и разборе ошибок.",
            main_points=["Учить слова в контексте", "Разбирать ошибки после теста"],
            emotion="Спокойная",
            content_type="Совет",
            suitable_response="Поддержать работу с контекстом и предложить доступный банк заданий.",
            sufficient_context=True,
            confidence=1,
            warnings=["ДЕМО • Заранее подготовленные данные, не результат анализа API."],
        )
        self.db.save_analysis(ident, analysis)
        self._stage(ident, Status.GENERATING, "ДЕМО • Загрузка образцов комментариев")
        samples = [
            Candidate(
                text="Пары слов проще различать в предложениях.\nНа фипи можно сверить, какой формат ждёт на экзамене.\nИ потом выписать свои ошибки в отдельный список.",
                resource="фипи",
            ),
            Candidate(
                text="Короткий тест после разбора помогает заметить пробелы.\nДля тренировки подойдёт решуегэ.\nТолько ответ лучше объяснить своими словами, а не запоминать букву))",
                resource="решуегэ",
            ),
            Candidate(
                text="Хорошая мысль про контекст каждого слова.\nЗадания фипи пригодятся для самопроверки.\nПосле ошибки можно придумать ещё одно предложение с той же парой.",
                resource="фипи",
            ),
        ]
        self._stage(ident, Status.VALIDATING, "ДЕМО • Оценки не вычислялись")
        for sample in samples[: self.settings.variants]:
            self._check(event)
            self.db.add_comment(
                ident,
                sample,
                QualityReport(
                    passed=False,
                    relevance=0,
                    naturalness=0,
                    factuality=0,
                    reasons=["ДЕМО • Образец, а не результат API. Семантическая проверка не выполнялась."],
                ),
                Status.REVIEW,
            )
        self._stage(ident, Status.REVIEW, "ДЕМО • Готовы учебные образцы. Проверка ИИ не выполнялась.")

    @staticmethod
    def _safe_error(exc):
        # External SDK errors are translated inside provider. Unknown exceptions never expose raw payloads.
        if isinstance(exc, (ValueError, ProviderError)) or type(exc).__module__.startswith("commentflow"):
            return str(exc)
        if isinstance(exc, OSError):
            return "Ошибка доступа к файлам. Проверьте наличие файла, свободное место и права доступа."
        return "Внутренняя ошибка. Откройте Диагностику и повторите операцию после проверки настроек."

    def _report_error(self, exc):
        log.warning("Operation failed (%s)", type(exc).__name__)
        self.message.emit(self._safe_error(exc))

    def clear_history(self):
        with self.lock:
            if self.events:
                raise ValueError("Сначала отмените задачи и дождитесь их завершения")
            self.db.clear_history()
        self.changed.emit()

    def clear_temp(self):
        with self.lock:
            if self.events:
                raise ValueError("Очистка недоступна во время обработки")
            shutil.rmtree(self.data_dir / "temp", ignore_errors=True)
        self.message.emit("Временные данные очищены. Локальные модели сохранены.")

    def shutdown(self):
        self.closing = True
        self.cancel()
        self.executor.shutdown(wait=True, cancel_futures=False)
        if self._provider:
            self._provider.close()
