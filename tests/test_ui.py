"""GUI workflows are exercised without a network connection or real credentials."""

import json

import pytest
from PySide6.QtCore import QObject, Signal
from PySide6.QtWidgets import QApplication, QTextEdit

from commentflow.database import Database
from commentflow.importer import import_text, import_url
from commentflow.models import Candidate, QualityReport, Settings, Status
from commentflow.ui import MainWindow


class UIService(QObject):
    changed = Signal()
    message = Signal(str)
    progress = Signal(int, str)

    def __init__(self, path):
        super().__init__()
        self.data_dir = path
        self.settings = Settings(auto_process=False)
        self.db = Database(path / "test.sqlite")
        self.cancelled = []
        self.processed = []
        self.closed = False
        self.key = ""

    def add_url(self, url, context=""):
        mid = self.db.add_material(import_url(url, context))
        self.changed.emit()
        return mid

    def add_text(self, text, title=""):
        mid = self.db.add_material(import_text(text, title))
        self.changed.emit()
        return mid

    def cancel(self, mid=None):
        self.cancelled.append(mid)

    def process(self, mid):
        self.processed.append(mid)

    def regenerate(self, mid, feedback=""):
        self.processed.append(mid)

    def update_context(self, mid, context, subject_override=""):
        self.db.update_material(mid, context=context, subject_override=subject_override)

    def save_settings(self, settings):
        self.settings = settings
        self.db.save_settings(settings)

    def store_key(self, key):
        self.key = key

    def shutdown(self):
        self.closed = True

    def clear_history(self):
        self.db.clear_history()

    def clear_temp(self):
        pass

    def seed_demo(self):
        return self.add_text("Демонстрация подготовки к ЕГЭ")

    def connection_test(self):
        self.message.emit("Проверка завершена")


def window(qtbot, tmp_path):
    service = UIService(tmp_path)
    result = MainWindow(service)
    qtbot.addWidget(result)
    result.show()
    return result, service


def test_text_import_queue_and_history(qtbot, tmp_path):
    ui, service = window(qtbot, tmp_path)
    ui.new_context.setPlainText("Как распределить время на сочинение ЕГЭ по русскому языку?")
    ui.add_text()
    assert ui.queue.count() == 1
    assert ui.history.rowCount() == 1
    assert ui.current_id is not None
    assert "ДЕМОНСТРАЦИЯ" in ui.mode_label.text()
    assert service.db.get_material(ui.current_id)["context"].startswith("Как распределить")
    assert not ui.new_context.toPlainText()


def test_copy_does_not_mark_published(qtbot, tmp_path, monkeypatch):
    ui, service = window(qtbot, tmp_path)
    mid = service.add_url("https://www.instagram.com/reel/Abcdef/", "Контекст")
    quality = QualityReport(passed=True, relevance=8, naturalness=8, factuality=8)
    service.db.add_comment(
        mid, Candidate(text="Полезно проверить критерии задания в фипи."), quality, Status.READY
    )
    comment = service.db.comments(mid)[0]
    opened = []
    monkeypatch.setattr(
        "commentflow.ui.QDesktopServices.openUrl", lambda url: opened.append(url.toString()) or True
    )
    ui.copy_open(comment, service.db.get_material(mid))
    saved = service.db.comments(mid)[0]
    assert QApplication.clipboard().text() == comment["text"]
    assert saved["copied_at"]
    assert saved["published_at"] is None
    assert saved["status"] == Status.READY
    assert opened == ["https://www.instagram.com/reel/Abcdef/"]


def test_settings_and_rules_are_persisted(qtbot, tmp_path):
    ui, service = window(qtbot, tmp_path)
    ui.setting_fields["theme"].setCurrentText("Светлая")
    ui.setting_fields["variants"].setValue(2)
    ui.setting_fields["allow_cloud_text"].setChecked(True)
    ui.save_settings()
    assert service.db.load_settings().variants == 2
    assert service.settings.allow_cloud_text
    assert service.settings.theme == "Светлая"
    ui.instructions.setPlainText("Не придумывать личный опыт")
    ui.banned.setPlainText("реально\nвообще")
    ui.save_rules()
    assert service.db.load_settings().instructions == "Не придумывать личный опыт"
    assert service.settings.banned == ["реально", "вообще"]


def test_clipboard_tracking_requires_opt_in(qtbot, tmp_path):
    ui, service = window(qtbot, tmp_path)
    QApplication.clipboard().setText("https://www.instagram.com/reel/Abcdef/")
    assert not ui.last_clipboard
    service.settings.clipboard_watch = True
    ui.check_clipboard()
    assert ui.last_clipboard == "https://www.instagram.com/reel/Abcdef/"
    assert ui.queue.count() == 0  # proposal only, no import until explicit click
    QApplication.clipboard().setText("private unrelated clipboard content")
    ui.check_clipboard()
    assert "private" not in ui.last_clipboard
    ui.import_clipboard()
    assert ui.queue.count() == 1


def test_manual_edit_resets_quality(qtbot, tmp_path):
    ui, service = window(qtbot, tmp_path)
    mid = service.add_text("Подготовка к сочинению по русскому языку")
    quality = QualityReport(passed=True, relevance=8, naturalness=8, factuality=8)
    service.db.add_comment(mid, Candidate(text="Первоначальный текст"), quality, Status.READY)
    comment = service.db.comments(mid)[0]
    service.db.edit_comment(comment["id"], "Изменённый пользователем текст")
    ui.refresh()
    updated = service.db.comments(mid)[0]
    assert updated["status"] == Status.REVIEW
    assert json.loads(updated["quality"])["passed"] is False
    assert ui.history.rowCount() == 1


def test_background_refresh_preserves_unsaved_edits(qtbot, tmp_path):
    from PySide6.QtWidgets import QTextEdit

    ui, service = window(qtbot, tmp_path)
    mid = service.add_text("Оригинальный контекст подготовки к ЕГЭ")
    quality = QualityReport(passed=True, relevance=8, naturalness=8, factuality=8)
    service.db.add_comment(mid, Candidate(text="Первоначальный текст"), quality, Status.READY)
    ui.current_id = mid
    ui.refresh()
    ui.card_context.setPlainText("Несохранённое описание")
    ui.card_context.setFocus()
    comment = service.db.comments(mid)[0]
    editor = ui.card.findChild(QTextEdit, f"commentEditor_{comment['id']}")
    ui.comment_editing.add(comment["id"])
    editor.setReadOnly(False)
    editor.setPlainText("Несохранённый комментарий")
    service.changed.emit()
    assert ui.card_context.toPlainText() == "Несохранённое описание"
    editor = ui.card.findChild(QTextEdit, f"commentEditor_{comment['id']}")
    assert editor.toPlainText() == "Несохранённый комментарий"
    assert not editor.isReadOnly()
    assert service.db.get_material(mid)["context"] == "Оригинальный контекст подготовки к ЕГЭ"
    assert service.db.comments(mid)[0]["text"] == "Первоначальный текст"


def test_shutdown_keeps_gui_responsive(qtbot, tmp_path):
    import threading

    ui, service = window(qtbot, tmp_path)
    finish = threading.Event()
    service.shutdown = lambda: finish.wait(1)
    ui.close()
    assert ui.isVisible()
    assert "Завершение" in ui.notice.text()
    assert not ui.pages.isEnabled()
    finish.set()
    qtbot.waitUntil(lambda: not ui.isVisible(), timeout=2000)


@pytest.mark.parametrize("cycle", range(3))
def test_real_service_demo_pipeline_renders_comments(qtbot, tmp_path, cycle):
    from commentflow.service import AppService

    service = AppService(tmp_path / f"launch-{cycle}")
    ui = MainWindow(service)
    qtbot.addWidget(ui)
    ui.show()
    mid = service.seed_demo()
    qtbot.waitUntil(lambda: not service.events, timeout=10000)
    ui.current_id = mid
    ui.refresh()
    assert service.db.get_material(mid)["is_demo"]
    assert len(service.db.comments(mid)) == 3
    assert ui.queue.count() == 1
    assert ui.history.rowCount() == 3
    assert ui.card_context.toPlainText()
    assert ui.card.findChild(QTextEdit, f"commentEditor_{service.db.comments(mid)[0]['id']}") is not None
    ui.close()
    qtbot.waitUntil(lambda: not ui.isVisible(), timeout=5000)
    ui.close()  # repeated close and final shutdown are harmless
    service.shutdown()
    assert service.closing
    assert not service.events


def test_html_source_and_comments_are_literal_text(qtbot, tmp_path):
    from PySide6.QtCore import Qt
    from PySide6.QtWidgets import QLabel

    ui, service = window(qtbot, tmp_path)
    source = '<b>Описание ЕГЭ</b><img src="https://example.invalid/pixel.png">'
    comment_text = '<a href="file:///private">Комментарий</a> &amp; <b>фипи</b>'
    mid = service.add_text(source)
    quality = QualityReport(passed=True, relevance=8, naturalness=8, factuality=8)
    service.db.add_comment(mid, Candidate(text=comment_text), quality, Status.READY)
    ui.current_id = mid
    ui.refresh()
    comment = service.db.comments(mid)[0]
    editor = ui.card.findChild(QTextEdit, f"commentEditor_{comment['id']}")
    assert ui.card_context.toPlainText() == source
    assert ui.card_context.acceptRichText() is False
    assert editor.toPlainText() == comment_text
    assert editor.acceptRichText() is False
    assert ui.new_context.acceptRichText() is False
    assert ui.links.acceptRichText() is False
    source_labels = [widget for widget in ui.card.findChildren(QLabel) if widget.text() == source]
    assert source_labels
    assert all(widget.textFormat() == Qt.TextFormat.PlainText for widget in source_labels)


@pytest.mark.parametrize(
    "invalid",
    [
        "private clipboard content",
        "javascript:alert(1)",
        "https://www.instagram.com.evil.invalid/reel/Abcdef/",
        "https://www.instagram.com/reel/Abcdef/\nprivate content",
        "x" * 5000,
    ],
)
def test_invalid_clipboard_content_is_never_retained_or_imported(qtbot, tmp_path, invalid):
    ui, service = window(qtbot, tmp_path)
    service.settings.clipboard_watch = True
    QApplication.clipboard().setText(invalid)
    ui.check_clipboard()
    assert ui.last_clipboard == ""
    assert ui.queue.count() == 0
    assert service.db.list_materials() == []
    assert not ui.clipboard_bar.isVisible()
