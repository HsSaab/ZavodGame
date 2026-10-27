"""Durable queue integration tests with real SQLite and deterministic, offline AI contracts."""

import threading

import pytest

from commentflow.database import Database
from commentflow.models import (
    Analysis,
    Candidate,
    Generation,
    ImportedMaterial,
    QualityReport,
    Settings,
    Status,
    Subject,
)
from commentflow.provider import ProviderError
from commentflow.service import AppService


def sample_analysis():
    return Analysis(
        topic="Аргументы сочинения",
        subject=Subject.RUSSIAN,
        summary="Связь аргумента с тезисом",
        main_points=["Проверять связь"],
        emotion="Нейтральная",
        content_type="Совет",
        suitable_response="Поддержать конкретный приём",
        sufficient_context=True,
        confidence=0.9,
    )


TEXTS = [
    "Полезно сначала сформулировать тезис, затем проверить связь аргумента с ним.",
    "На черновике удобно выписать опорную мысль и отдельно подобрать пример из текста.",
    "Разбор одной неточности помогает понять критерий лучше, чем быстрое чтение целой работы.",
]


class FakeProvider:
    def __init__(self, key, settings, usage_callback):
        self.settings = settings
        self.calls = []
        self.generations = 0
        self.validations = 0
        self.fail_validation_at = set()
        self.reject_validation_at = set()
        self.started = threading.Event()
        self.release = None
        self.sufficient = True
        self.closed = False

    def analyze(self, context, subject_override="", frames=None):
        self.calls.append(("analyze", context))
        self.started.set()
        if self.release:
            assert self.release.wait(5), "test gate timed out"
        analysis = sample_analysis()
        analysis.sufficient_context = self.sufficient
        return analysis

    def generate(self, context, analysis, history, resources, facts, feedback=None):
        self.generations += 1
        self.calls.append(("generate", list(history), feedback))
        offset = (self.generations - 1) % len(TEXTS)
        return Generation(
            comments=[Candidate(text=TEXTS[(offset + i) % len(TEXTS)]) for i in range(self.settings.variants)]
        )

    def validate(self, context, analysis, candidate, history, facts):
        self.validations += 1
        self.calls.append(("validate", candidate.text, list(history)))
        if self.validations in self.fail_validation_at:
            raise ProviderError("Проверка временно недоступна")
        passed = self.validations not in self.reject_validation_at
        return QualityReport(
            passed=passed,
            relevance=9,
            naturalness=9,
            factuality=9,
            reasons=[] if passed else ["Фраза звучит шаблонно"],
        )

    def close(self):
        self.closed = True


@pytest.fixture
def services(qapp, monkeypatch):
    monkeypatch.setattr(AppService, "get_key", lambda self: "test-not-a-real-key")
    monkeypatch.setattr("commentflow.service.ensure_secure_backend", lambda: None)
    monkeypatch.setattr("commentflow.service.keyring.get_password", lambda *args: "mock-existing-key")
    created = []

    def make(path, configure=None):
        providers = []

        def factory(key, settings, usage_callback):
            provider = FakeProvider(key, settings, usage_callback)
            if configure:
                configure(provider)
            providers.append(provider)
            return provider

        service = AppService(path, provider_factory=factory)
        settings = service.settings.model_copy(
            update=dict(
                demo_mode=False,
                allow_cloud_text=True,
                auto_process=False,
                min_chars=10,
                min_lines=1,
                variants=1,
                retries=1,
            )
        )
        service.save_settings(settings)
        service.db.save_resources([])
        created.append(service)
        return service, providers

    yield make
    for service in created:
        if not service.closing:
            service.shutdown()


def finish(qtbot, service):
    qtbot.waitUntil(lambda: not service.events, timeout=10000)


def test_full_three_variant_pipeline_persists_analysis_and_quality(services, tmp_path, qtbot):
    service, providers = services(tmp_path)
    service.save_settings(service.settings.model_copy(update={"variants": 3}))
    ident = service.add_text("Автор объясняет связь тезиса и аргумента при подготовке к сочинению ЕГЭ.")
    service.process(ident)
    finish(qtbot, service)
    assert service.db.get_material(ident)["status"] == Status.READY
    assert len(service.db.comments(ident)) == 3
    assert all(row["status"] == Status.READY for row in service.db.comments(ident))
    assert providers[0].generations == 1
    assert providers[0].validations == 3
    assert service.db.get_material(ident)["analysis"]


def test_quality_failure_repairs_only_failed_candidate(services, tmp_path, qtbot):
    service, providers = services(tmp_path, lambda p: p.reject_validation_at.add(1))
    ident = service.add_text("Разбор критериев сочинения ЕГЭ по русскому языку.")
    service.process(ident)
    finish(qtbot, service)
    assert providers[0].generations == 2
    assert providers[0].validations == 2
    assert len(service.db.comments(ident)) == 1
    assert service.db.comments(ident)[0]["text"] == TEXTS[1]
    assert service.db.get_material(ident)["status"] == Status.READY


def test_semantic_failure_resumes_saved_candidates_without_paid_generation(services, tmp_path, qtbot):
    service, providers = services(tmp_path, lambda p: p.fail_validation_at.add(1))
    ident = service.add_text("Тезис и аргумент в задании ЕГЭ по русскому.")
    service.process(ident)
    finish(qtbot, service)
    assert service.db.get_material(ident)["status"] == Status.ERROR
    assert service.db.comments(ident)[0]["status"] == "Ожидает проверки"
    service.process(ident)
    finish(qtbot, service)
    assert providers[0].generations == 1
    assert providers[0].validations == 2
    assert service.db.get_material(ident)["status"] == Status.READY
    # A resumed candidate must never be compared against its own pending text.
    assert providers[0].calls[-1][2] == []


def test_paid_repair_is_saved_before_next_semantic_request(services, tmp_path, qtbot):
    def configure(provider):
        provider.reject_validation_at.add(1)
        provider.fail_validation_at.add(2)

    service, providers = services(tmp_path, configure)
    ident = service.add_text("В ролике показывают, как проверить аргумент в сочинении.")
    service.process(ident)
    finish(qtbot, service)
    assert service.db.get_material(ident)["status"] == Status.ERROR
    row = service.db.comments(ident)[0]
    assert row["text"] == TEXTS[1]
    assert row["status"] == "Ожидает проверки"
    service.process(ident)
    finish(qtbot, service)
    assert providers[0].generations == 2
    assert service.db.get_material(ident)["status"] == Status.READY


def test_url_without_context_needs_context_without_api_key(services, tmp_path, qtbot, monkeypatch):
    service, providers = services(tmp_path)
    monkeypatch.setattr(service, "get_key", lambda: "")
    ident = service.add_url("https://www.tiktok.com/@teacher/video/123456789")
    service.process(ident)
    finish(qtbot, service)
    assert service.db.get_material(ident)["status"] == Status.NEEDS_CONTEXT
    assert providers == []
    assert service.db.comments(ident) == []


def test_no_cloud_consent_does_not_construct_provider(services, tmp_path, qtbot):
    service, providers = services(tmp_path)
    service.save_settings(service.settings.model_copy(update={"allow_cloud_text": False}))
    ident = service.add_text("Разбор сочинения ЕГЭ по русскому языку.")
    service.process(ident)
    finish(qtbot, service)
    assert service.db.get_material(ident)["status"] == Status.ERROR
    assert "приватности" in service.db.get_material(ident)["error"]
    assert not providers


def test_insufficient_analyzed_context_never_generates(services, tmp_path, qtbot):
    service, providers = services(tmp_path, lambda p: setattr(p, "sufficient", False))
    ident = service.add_text("Слишком мало деталей о содержании.")
    service.process(ident)
    finish(qtbot, service)
    assert service.db.get_material(ident)["status"] == Status.NEEDS_CONTEXT
    assert providers[0].generations == 0


def test_duplicate_scheduling_and_cancelled_queued_job(services, tmp_path, qtbot):
    release = threading.Event()
    service, providers = services(tmp_path, lambda p: setattr(p, "release", release))
    first = service.add_text("Первый материал о подготовке к сочинению ЕГЭ.")
    second = service.add_text("Второй материал с советами по русскому языку.")
    service.process(first)
    qtbot.waitUntil(lambda: bool(providers) and providers[0].started.is_set())
    service.process(first)
    service.process(second)
    service.cancel(second)
    release.set()
    finish(qtbot, service)
    assert service.db.get_material(first)["status"] == Status.READY
    assert service.db.get_material(second)["status"] == Status.CANCELLED
    assert sum(call[0] == "analyze" for call in providers[0].calls) == 1


def test_active_cancellation_keeps_analysis_and_skips_generation(services, tmp_path, qtbot):
    release = threading.Event()
    service, providers = services(tmp_path, lambda p: setattr(p, "release", release))
    ident = service.add_text("Отмена разбора сочинения ЕГЭ.")
    service.process(ident)
    qtbot.waitUntil(lambda: bool(providers) and providers[0].started.is_set())
    service.cancel(ident)
    release.set()
    finish(qtbot, service)
    assert service.db.get_material(ident)["status"] == Status.CANCELLED
    assert service.db.get_material(ident)["analysis"]
    assert providers[0].generations == 0


def test_recovery_resumes_only_provably_unstarted_jobs(services, tmp_path, qtbot):
    db = Database(tmp_path / "commentflow.sqlite3")
    db.save_settings(
        Settings(
            demo_mode=False, allow_cloud_text=True, auto_process=False, min_chars=10, min_lines=1, variants=1
        )
    )
    queued = db.add_material(
        ImportedMaterial(source_key="queued", platform="Текст", context="Разбор критериев ЕГЭ.")
    )
    running = db.add_material(
        ImportedMaterial(source_key="running", platform="Текст", context="Неизвестный платный запрос.")
    )
    db.set_task(queued, "queued")
    db.set_task(running, "running")
    service, providers = services(tmp_path)
    assert service.db.get_material(running)["status"] == Status.ERROR
    qtbot.waitUntil(lambda: service.db.get_material(queued)["status"] == Status.READY, timeout=10000)
    finish(qtbot, service)
    assert sum(call[0] == "analyze" for call in providers[0].calls) == 1
    with service.db.connection() as c:
        assert (
            c.execute("SELECT state FROM tasks WHERE material_id=?", (running,)).fetchone()[0]
            == "interrupted"
        )


def test_shutdown_preserves_queued_jobs_and_marks_active_interrupted(services, tmp_path, qtbot):
    release = threading.Event()
    service, providers = services(tmp_path, lambda p: setattr(p, "release", release))
    first = service.add_text("Первый материал про сочинение ЕГЭ.")
    second = service.add_text("Второй материал про критерии оценивания сочинения.")
    service.process(first)
    qtbot.waitUntil(lambda: bool(providers) and providers[0].started.is_set())
    service.process(second)
    # shutdown is deliberately invoked away from the UI in this synchronization test.
    thread = threading.Thread(target=service.shutdown)
    thread.start()
    qtbot.waitUntil(lambda: service.closing)
    release.set()
    qtbot.waitUntil(lambda: not thread.is_alive(), timeout=10000)
    with service.db.connection() as c:
        states = dict(c.execute("SELECT material_id,state FROM tasks"))
    assert states[first] == "interrupted"
    assert states[second] == "queued"
    assert service.db.get_material(second)["status"] == Status.WAITING


def test_manual_subject_override_is_applied_after_sufficient_analysis(services, tmp_path, qtbot):
    service, _ = services(tmp_path)
    ident = service.add_text("Подготовка к экзамену и разбор аргументов в письменных ответах.")
    service.update_context(ident, "Разбор аргументов в письменных ответах ЕГЭ.", Subject.SOCIAL)
    service.process(ident)
    finish(qtbot, service)
    saved = service.db.get_material(ident)
    assert saved["subject"] == Subject.SOCIAL
    assert Analysis.model_validate_json(saved["analysis"]).subject == Subject.SOCIAL
    assert saved["status"] == Status.READY


def test_manual_subject_never_turns_insufficient_context_into_generation(services, tmp_path, qtbot):
    service, providers = services(tmp_path, lambda p: setattr(p, "sufficient", False))
    ident = service.add_text("Слишком мало сведений о содержании.")
    service.update_context(ident, "Слишком мало сведений о содержании.", Subject.SOCIAL)
    service.process(ident)
    finish(qtbot, service)
    assert service.db.get_material(ident)["status"] == Status.NEEDS_CONTEXT
    assert providers[0].generations == 0
    assert service.db.comments(ident) == []


def test_context_update_invalidates_old_pending_without_erasing_history(services, tmp_path, qtbot):
    service, providers = services(tmp_path, lambda p: p.fail_validation_at.add(1))
    ident = service.add_text("Первоначальное описание урока про аргументы ЕГЭ.")
    service.process(ident)
    finish(qtbot, service)
    old = service.db.comments(ident)[0]
    assert old["status"] == "Ожидает проверки"
    service.update_context(ident, "Новое описание того, как работать с примером на черновике.")
    assert service.db.get_material(ident)["analysis"] is None
    old_after_edit = service.db.comments(ident)[0]
    assert old_after_edit["id"] == old["id"]
    assert old_after_edit["text"] == old["text"]
    assert old_after_edit["status"] == Status.REVIEW
    service.process(ident)
    finish(qtbot, service)
    assert sum(call[0] == "analyze" for call in providers[0].calls) == 2
    assert providers[0].generations == 2
    comments = service.db.comments(ident)
    assert len(comments) == 2
    assert comments[-1]["text"] == TEXTS[1]
    assert comments[-1]["status"] == Status.READY


def test_quality_retries_stop_at_configured_limit(services, tmp_path, qtbot):
    service, providers = services(tmp_path, lambda p: p.reject_validation_at.update({1, 2, 3, 4}))
    ident = service.add_text("Совет о работе с критериями сочинения ЕГЭ.")
    service.process(ident)
    finish(qtbot, service)
    assert providers[0].generations == 2
    assert providers[0].validations == 2
    assert service.db.get_material(ident)["status"] == Status.REVIEW
    assert "Фраза звучит шаблонно" in service.db.comments(ident)[0]["quality"]


def test_session_usage_survives_provider_rebuild_on_settings_change(services, tmp_path):
    service, providers = services(tmp_path)
    first = service._get_provider(service.settings.model_copy(deep=True))
    service._remember_usage(
        {"requests": 3, "input_tokens": 22, "output_tokens": 11, "total_tokens": 33, "estimated_tokens": 17}
    )
    service.save_settings(service.settings.model_copy(update={"theme": "Светлая"}))
    second = service._get_provider(service.settings.model_copy(deep=True))
    assert second is not first
    assert first.closed
    assert len(providers) == 2
    assert second.requests == 3
    assert second.input_tokens == 22
    assert second.output_tokens == 11
    assert second.estimated_tokens == 17
    assert service.db.usage()["total_tokens"] == 33
    assert service.db.usage()["estimated_tokens"] == 17


def test_key_is_stored_only_through_keyring_not_sqlite_or_files(services, tmp_path, monkeypatch):
    service, _ = services(tmp_path)
    calls = []
    secret_marker = "test-secret-marker-never-persist-924582"
    monkeypatch.setattr("commentflow.service.keyring.set_password", lambda *args: calls.append(args))
    service.store_key(secret_marker)
    assert calls == [("CommentFlow AI", "openai", secret_marker)]
    assert service._session_key == secret_marker
    for file in tmp_path.rglob("*"):
        if file.is_file():
            assert secret_marker.encode() not in file.read_bytes()


def test_keyring_storage_failure_has_no_plaintext_fallback(services, tmp_path, monkeypatch):
    service, _ = services(tmp_path)
    secret_marker = "test-secret-storage-failure-928437"
    messages = []
    service.message.connect(messages.append)

    def fail(*args):
        raise RuntimeError("backend failed with " + secret_marker)

    monkeypatch.setattr("commentflow.service.keyring.set_password", fail)
    with pytest.raises(ValueError, match="Ключ не записан в файл") as exc:
        service.store_key(secret_marker)
    assert secret_marker not in str(exc.value)
    assert service._session_key == ""
    assert all(secret_marker not in message for message in messages)
    for file in tmp_path.rglob("*"):
        if file.is_file():
            assert secret_marker.encode() not in file.read_bytes()


def test_keyring_successful_delete_clears_session_without_plaintext(services, tmp_path, monkeypatch):
    service, _ = services(tmp_path)
    calls = []
    service._session_key = "previous-test-key"
    monkeypatch.setattr("commentflow.service.keyring.delete_password", lambda *args: calls.append(args))
    service.store_key("")
    assert calls == [("CommentFlow AI", "openai")]
    assert service._session_key == ""


def test_keyring_delete_failure_is_reported_and_never_claims_success(services, tmp_path, monkeypatch):
    import keyring

    service, _ = services(tmp_path)
    service._session_key = "previous-test-key"
    messages = []
    service.message.connect(messages.append)

    def fail(*args):
        raise keyring.errors.PasswordDeleteError("vault deletion failed")

    monkeypatch.setattr("commentflow.service.keyring.delete_password", fail)
    with pytest.raises(ValueError, match="удалить API-ключ"):
        service.store_key("")
    assert not any("API-ключ сохранён" in message for message in messages)


def test_keyring_delete_when_absent_is_successful_without_unnecessary_delete(services, tmp_path, monkeypatch):
    service, _ = services(tmp_path)
    calls = []
    monkeypatch.setattr("commentflow.service.keyring.get_password", lambda *args: None)
    monkeypatch.setattr("commentflow.service.keyring.delete_password", lambda *args: calls.append(args))
    service.store_key("")
    assert service._session_key == ""
    assert calls == []


def test_secure_backend_failure_prevents_key_storage_even_if_global_backend_works(
    services, tmp_path, monkeypatch
):
    service, _ = services(tmp_path)
    calls = []

    def unavailable():
        raise RuntimeError("secure OS backend unavailable")

    monkeypatch.setattr("commentflow.service.ensure_secure_backend", unavailable)
    monkeypatch.setattr("commentflow.service.keyring.set_password", lambda *args: calls.append(args))
    with pytest.raises(ValueError, match="Ключ не записан в файл"):
        service.store_key("test-never-store-on-insecure-backend")
    assert calls == []
    assert service._session_key == ""


def test_provider_rebuild_failure_does_not_poison_previous_configuration(services, tmp_path):
    service, _ = services(tmp_path)
    original_settings = service.settings.model_copy(deep=True)
    first = service._get_provider(original_settings)
    factory = service.provider_factory

    def fail(*args):
        raise ProviderError("Нет доступного API-ключа")

    service.provider_factory = fail
    with pytest.raises(ProviderError):
        service._get_provider(original_settings.model_copy(update={"model": "another-model"}))
    service.provider_factory = factory
    recovered = service._get_provider(original_settings)
    assert not recovered.closed
    assert recovered is first or first.closed


def test_near_duplicate_is_checked_beyond_recent_hundred(services, tmp_path, qtbot):
    service, _ = services(tmp_path)
    previous = service.add_text("Исторический материал")
    quality = QualityReport(passed=True, relevance=9, naturalness=9, factuality=9)
    service.db.add_comment(previous, Candidate(text=TEXTS[0]), quality, Status.READY)
    for index in range(110):
        service.db.add_comment(
            previous, Candidate(text=f"Иная запись {index} о подготовке к математике"), quality, Status.READY
        )
    service.save_settings(service.settings.model_copy(update={"retries": 0}))
    current = service.add_text("Автор объясняет аргументы сочинения ЕГЭ")
    service.process(current)
    finish(qtbot, service)
    import json

    reasons = json.loads(service.db.comments(current)[0]["quality"])["reasons"]
    assert any("совпадение" in reason for reason in reasons)
