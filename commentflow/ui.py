"""Qt presentation layer. All processing and persistence are delegated to services."""

from __future__ import annotations

import json
import threading
from pathlib import Path

from PySide6.QtCore import Qt, QTimer, QUrl
from PySide6.QtGui import QDesktopServices, QKeySequence, QShortcut
from PySide6.QtWidgets import (
    QApplication,
    QCheckBox,
    QComboBox,
    QFileDialog,
    QFormLayout,
    QFrame,
    QHBoxLayout,
    QHeaderView,
    QLabel,
    QLineEdit,
    QListWidget,
    QListWidgetItem,
    QMainWindow,
    QMessageBox,
    QPushButton,
    QScrollArea,
    QSpinBox,
    QSplitter,
    QStackedWidget,
    QTableWidget,
    QTableWidgetItem,
    QTabWidget,
    QTextEdit,
    QVBoxLayout,
    QWidget,
)

from .models import Settings, Status, Subject


def parsed_json(value, fallback):
    if isinstance(value, (dict, list)):
        return value
    try:
        return json.loads(value or "null") or fallback
    except (ValueError, TypeError):
        return fallback


def button(text, callback, *, primary=False):
    result = QPushButton(text)
    if primary:
        result.setProperty("primary", True)
    result.clicked.connect(callback)
    result.setCursor(Qt.CursorShape.PointingHandCursor)
    return result


def label(text, kind=None):
    result = QLabel(text)
    result.setWordWrap(True)
    result.setTextFormat(Qt.TextFormat.PlainText)
    if kind:
        result.setProperty("kind", kind)
    return result


def clear_layout(layout):
    while layout.count():
        item = layout.takeAt(0)
        widget = item.widget()
        if widget:
            widget.setParent(None)
            widget.deleteLater()
        if item.layout():
            clear_layout(item.layout())


class KnowledgeTable(QWidget):
    """Editable knowledge rows; a fact is never silently marked verified."""

    def __init__(self, columns, parent=None):
        super().__init__(parent)
        self.columns = columns
        layout = QVBoxLayout(self)
        self.table = QTableWidget(0, len(columns))
        self.table.setHorizontalHeaderLabels([title for _, title in columns])
        self.table.horizontalHeader().setSectionResizeMode(QHeaderView.ResizeMode.Stretch)
        self.table.verticalHeader().hide()
        self.table.setAlternatingRowColors(True)
        layout.addWidget(self.table)
        controls = QHBoxLayout()
        controls.addWidget(button("Добавить строку", lambda: self.add_row({})))
        controls.addWidget(button("Удалить выбранную", self.remove_row))
        controls.addStretch()
        layout.addLayout(controls)

    def add_row(self, row):
        index = self.table.rowCount()
        self.table.insertRow(index)
        for col, (name, _) in enumerate(self.columns):
            item = QTableWidgetItem(str(row.get(name, "")))
            if name == "verified":
                item.setFlags(Qt.ItemFlag.ItemIsEnabled | Qt.ItemFlag.ItemIsUserCheckable)
                item.setCheckState(Qt.CheckState.Checked if row.get(name) else Qt.CheckState.Unchecked)
                item.setText("")
            self.table.setItem(index, col, item)

    def load(self, rows):
        self.table.setRowCount(0)
        for row in rows:
            self.add_row(row)

    def remove_row(self):
        if self.table.currentRow() >= 0:
            self.table.removeRow(self.table.currentRow())

    def values(self):
        rows = []
        for row in range(self.table.rowCount()):
            result = {}
            for col, (name, _) in enumerate(self.columns):
                item = self.table.item(row, col)
                result[name] = (
                    bool(item and item.checkState() == Qt.CheckState.Checked)
                    if name == "verified"
                    else (item.text().strip() if item else "")
                )
            if any(value for key, value in result.items() if key != "verified"):
                rows.append(result)
        return rows


class MainWindow(QMainWindow):
    def __init__(self, service):
        super().__init__()
        self.service = service
        self.current_id = None
        self.last_clipboard = ""
        self.history_rows = []
        self.context_drafts = {}
        self.subject_drafts = {}
        self.comment_drafts = {}
        self.comment_editing = set()
        self.feedback_drafts = {}
        self._closing_thread = None
        self._shutdown_done = False
        self._rendered_id = None
        self.setWindowTitle("CommentFlow AI")
        self.resize(1380, 900)
        self.setMinimumSize(1000, 700)
        self.setAcceptDrops(True)
        root = QWidget()
        self.setCentralWidget(root)
        outer = QHBoxLayout(root)
        outer.setContentsMargins(0, 0, 0, 0)
        outer.setSpacing(0)
        sidebar = QFrame()
        sidebar.setObjectName("sidebar")
        sidebar.setFixedWidth(218)
        nav = QVBoxLayout(sidebar)
        nav.setContentsMargins(20, 30, 20, 22)
        nav.addWidget(label("CommentFlow", "brand"))
        nav.addWidget(label("AI · помощник автора", "muted"))
        nav.addSpacing(28)
        self.navigation = QListWidget()
        self.navigation.setObjectName("navigation")
        self.navigation.addItems(["Главная", "История", "Правила", "Настройки", "Диагностика"])
        self.navigation.setSpacing(5)
        nav.addWidget(self.navigation)
        nav.addWidget(
            label(
                "Вы контролируете публикацию.\nПриложение готовит варианты и ничего не отправляет в соцсети.",
                "muted",
            )
        )
        outer.addWidget(sidebar)
        main = QVBoxLayout()
        main.setContentsMargins(28, 22, 28, 16)
        self.mode_label = label("", "badge")
        main.addWidget(self.mode_label)
        self.notice = label(
            "Добавьте ссылку, видео или текст. Для ссылок может потребоваться контекст.", "notice"
        )
        self.notice.setMinimumHeight(45)
        main.addWidget(self.notice)
        self.clipboard_bar = QWidget()
        clip_layout = QHBoxLayout(self.clipboard_bar)
        clip_layout.setContentsMargins(0, 0, 0, 0)
        self.clipboard_label = label("")
        clip_layout.addWidget(self.clipboard_label, 1)
        clip_layout.addWidget(button("Добавить ссылку", self.import_clipboard))
        clip_layout.addWidget(button("Скрыть", self.clipboard_bar.hide))
        self.clipboard_bar.hide()
        main.addWidget(self.clipboard_bar)
        self.pages = QStackedWidget()
        main.addWidget(self.pages, 1)
        outer.addLayout(main, 1)
        self._build_home()
        self._build_history()
        self._build_rules()
        self._build_settings()
        self._build_diagnostics()
        self.navigation.currentRowChanged.connect(self.pages.setCurrentIndex)
        self.navigation.setCurrentRow(0)
        self.service.changed.connect(self.refresh)
        self.service.message.connect(self.show_message)
        self.service.progress.connect(self.show_progress)
        if hasattr(self.service, "models_available"):
            self.service.models_available.connect(self.update_available_models)
        self._shortcuts = []
        for key, callback in [
            ("Ctrl+O", self.import_files),
            ("Ctrl+Return", self.add_links),
            ("Ctrl+L", self.focus_links),
            ("Esc", lambda: self.call(self.service.cancel)),
            ("Ctrl+F", self.focus_search),
        ]:
            shortcut = QShortcut(QKeySequence(key), self)
            shortcut.activated.connect(callback)
            self._shortcuts.append(shortcut)
        QApplication.clipboard().dataChanged.connect(self.check_clipboard)
        self.refresh()
        self._load_rules()
        self.apply_theme()

    def call(self, fn, *args):
        try:
            result = fn(*args)
            self.refresh()
            return result
        except Exception as exc:
            self.show_message(str(exc) or "Операция не выполнена. Подробности в диагностике.")
            return None

    def show_message(self, text):
        self.notice.setText(text)

    def show_progress(self, material_id, text):
        self.notice.setText(f"Материал #{material_id} · {text}")

    def _build_home(self):
        page = QWidget()
        layout = QVBoxLayout(page)
        layout.setContentsMargins(0, 10, 0, 0)
        layout.addWidget(label("От контекста к комментарию", "heading"))
        layout.addWidget(
            label("Импортируйте материалы. Анализ, варианты и проверка появятся в карточке.", "muted")
        )
        inputs = QHBoxLayout()
        self.links = QTextEdit()
        self.links.setAcceptRichText(False)
        self.links.setPlaceholderText(
            "Ссылка TikTok или Instagram Reels\nДля пакета — каждая ссылка с новой строки"
        )
        self.links.setMaximumHeight(94)
        self.links.setObjectName("sourceLinks")
        self.new_context = QTextEdit()
        self.new_context.setAcceptRichText(False)
        self.new_context.setPlaceholderText(
            "Описание, субтитры или контекст ролика\nМожно добавить как самостоятельный текст"
        )
        self.new_context.setMaximumHeight(94)
        inputs.addWidget(self.links, 1)
        inputs.addWidget(self.new_context, 1)
        layout.addLayout(inputs)
        actions = QHBoxLayout()
        actions.addWidget(button("Добавить ссылки", self.add_links, primary=True))
        actions.addWidget(button("Добавить текст", self.add_text))
        actions.addWidget(button("Импорт видео", self.import_files))
        actions.addWidget(button("CSV / пакет", self.import_csv))
        actions.addWidget(button("Демо-пример", lambda: self.call(self.service.seed_demo)))
        actions.addStretch()
        actions.addWidget(button("Отменить очередь", lambda: self.call(self.service.cancel)))
        layout.addLayout(actions)
        splitter = QSplitter(Qt.Orientation.Horizontal)
        queue = QWidget()
        queue_layout = QVBoxLayout(queue)
        queue_layout.setContentsMargins(0, 12, 10, 0)
        queue_layout.addWidget(label("Очередь материалов", "subheading"))
        self.queue = QListWidget()
        self.queue.setObjectName("materialQueue")
        self.queue.setWordWrap(True)
        self.queue.currentItemChanged.connect(self.select_material)
        queue_layout.addWidget(self.queue)
        splitter.addWidget(queue)
        self.card_scroll = QScrollArea()
        self.card_scroll.setWidgetResizable(True)
        self.card_scroll.setFrameShape(QFrame.Shape.NoFrame)
        self.card = QWidget()
        self.card_layout = QVBoxLayout(self.card)
        self.card_scroll.setWidget(self.card)
        splitter.addWidget(self.card_scroll)
        splitter.setSizes([320, 760])
        layout.addWidget(splitter, 1)
        self.pages.addWidget(page)

    def _build_history(self):
        page = QWidget()
        layout = QVBoxLayout(page)
        layout.addWidget(label("История", "heading"))
        row = QHBoxLayout()
        self.history_search = QLineEdit()
        self.history_search.setPlaceholderText("Поиск по теме, контексту и комментариям")
        self.history_search.textChanged.connect(self.refresh_history)
        row.addWidget(self.history_search, 1)
        self.history_filter = QComboBox()
        self.history_filter.addItem("Все состояния", "")
        for status in Status:
            self.history_filter.addItem(status.value, status.value)
        for status in ["Одобрен", "Опубликовано", "Скопирован"]:
            self.history_filter.addItem(status, status)
        self.history_filter.currentIndexChanged.connect(self.refresh_history)
        row.addWidget(self.history_filter)
        layout.addLayout(row)
        self.history = QTableWidget(0, 5)
        self.history.setHorizontalHeaderLabels(["Дата", "Источник", "Тема", "Комментарий", "Статус"])
        self.history.setSelectionBehavior(QTableWidget.SelectionBehavior.SelectRows)
        self.history.setEditTriggers(QTableWidget.EditTrigger.NoEditTriggers)
        self.history.setAlternatingRowColors(True)
        self.history.horizontalHeader().setSectionResizeMode(QHeaderView.ResizeMode.Stretch)
        self.history.verticalHeader().hide()
        self.history.cellDoubleClicked.connect(self.open_history_material)
        layout.addWidget(self.history)
        controls = QHBoxLayout()
        controls.addWidget(button("Открыть материал", self.open_history_material))
        controls.addWidget(button("Экспорт CSV", lambda: self.export_history("csv")))
        controls.addWidget(button("Экспорт JSON", lambda: self.export_history("json")))
        controls.addStretch()
        controls.addWidget(button("Удалить материал", self.delete_selected))
        layout.addLayout(controls)
        self.pages.addWidget(page)

    def _build_rules(self):
        page = QWidget()
        layout = QVBoxLayout(page)
        layout.addWidget(label("Ваши правила", "heading"))
        layout.addWidget(
            label(
                "База знаний содержит только подтверждённые сведения. Имя преподавателя само по себе не подтверждает преимущества курса.",
                "muted",
            )
        )
        tabs = QTabWidget()
        self.instructions = QTextEdit()
        self.instructions.setAcceptRichText(False)
        tabs.addTab(self.instructions, "Общий стиль")
        self.subject_rules = {}
        for subject, name in [
            (Subject.RUSSIAN, "Русский"),
            (Subject.SOCIAL, "Обществознание"),
            (Subject.GENERAL, "Общая подготовка"),
        ]:
            editor = QTextEdit()
            editor.setAcceptRichText(False)
            editor.setPlaceholderText("Дополнительные инструкции по предмету")
            self.subject_rules[subject.value] = editor
            tabs.addTab(editor, name)
        self.banned = QTextEdit()
        self.banned.setAcceptRichText(False)
        self.banned.setPlaceholderText("По одному слову или выражению в строке")
        tabs.addTab(self.banned, "Запрещённые фразы")
        self.resources_table = KnowledgeTable(
            [
                ("name", "Название"),
                ("subject", "Предмет"),
                ("kind", "Тип: resource / teacher / platform"),
                ("description", "Описание"),
                ("verified", "Подтверждено"),
            ]
        )
        tabs.addTab(self.resources_table, "Ресурсы")
        self.facts_table = KnowledgeTable(
            [
                ("entity", "Преподаватель / продукт"),
                ("subject", "Предмет"),
                ("fact", "Проверенный факт"),
                ("verified", "Подтверждено"),
            ]
        )
        tabs.addTab(self.facts_table, "База знаний")
        layout.addWidget(tabs)
        layout.addWidget(button("Сохранить правила", self.save_rules, primary=True))
        self.pages.addWidget(page)

    def _build_settings(self):
        page = QWidget()
        outer = QVBoxLayout(page)
        outer.addWidget(label("Настройки", "heading"))
        scroll = QScrollArea()
        scroll.setWidgetResizable(True)
        content = QWidget()
        form = QFormLayout(content)
        form.setSpacing(13)
        self.setting_fields = {}
        self.api_key = QLineEdit()
        self.api_key.setEchoMode(QLineEdit.EchoMode.Password)
        self.api_key.setPlaceholderText("Новый ключ — хранится в системном хранилище, не в SQLite")
        key_row = QWidget()
        key_layout = QHBoxLayout(key_row)
        key_layout.setContentsMargins(0, 0, 0, 0)
        key_layout.addWidget(self.api_key, 1)
        key_layout.addWidget(button("Сохранить ключ", self.save_key))
        key_layout.addWidget(button("Удалить ключ", lambda: self.call(self.service.store_key, "")))
        form.addRow("OpenAI API", key_row)
        self.model = QComboBox()
        self.model.setEditable(True)
        self.model.addItems(["gpt-4.1-mini", "gpt-4.1", "gpt-4o-mini"])
        self.model.setCurrentText(self.service.settings.model)
        self.setting_fields["model"] = self.model
        model_row = QWidget()
        model_layout = QHBoxLayout(model_row)
        model_layout.setContentsMargins(0, 0, 0, 0)
        model_layout.addWidget(self.model, 1)
        model_layout.addWidget(button("Проверить подключение", self.test_connection))
        form.addRow("Модель (с поддержкой Structured Outputs)", model_row)
        booleans = [
            ("demo_mode", "Демонстрационный режим — без запросов ИИ"),
            ("auto_process", "Обрабатывать сразу после импорта"),
            ("allow_cloud_text", "Разрешаю передачу контекста, правил и истории в OpenAI"),
            ("cloud_vision", "Разрешаю отправлять ключевые кадры в OpenAI"),
            ("allow_model_download", "Разрешаю загрузку локальной модели Whisper"),
            ("clipboard_watch", "Предлагать ссылки TikTok / Instagram из буфера обмена"),
        ]
        for name, title in booleans:
            widget = QCheckBox(title)
            widget.setChecked(getattr(self.service.settings, name))
            self.setting_fields[name] = widget
            form.addRow(widget)
        for name, title, values in [
            ("style", "Стиль", ["Нейтральный", "Дружелюбный", "Разговорный", "Лаконичный"]),
            ("theme", "Оформление", ["Тёмная", "Светлая"]),
            ("whisper_model", "Модель распознавания", ["tiny", "base", "small", "medium", "large-v3"]),
            ("whisper_device", "Устройство Whisper", ["cpu", "cuda", "auto"]),
            ("media_quality", "Качество обработки", ["Быстрое", "Стандартное", "Высокое"]),
        ]:
            widget = QComboBox()
            widget.addItems(values)
            if name == "whisper_model":
                widget.setEditable(True)
            widget.setCurrentText(getattr(self.service.settings, name))
            self.setting_fields[name] = widget
            form.addRow(title, widget)
        for name, title, minimum, maximum in [
            ("variants", "Вариантов комментария", 1, 5),
            ("retries", "Повторных исправлений", 0, 4),
            ("min_chars", "Минимум символов", 10, 1000),
            ("max_chars", "Максимум символов", 30, 2000),
            ("min_lines", "Минимум строк", 1, 8),
            ("max_lines", "Максимум строк", 1, 10),
            ("max_file_mb", "Лимит видео, МБ", 1, 4000),
            ("max_duration_seconds", "Лимит длительности, секунд", 5, 7200),
            ("max_requests_per_run", "Лимит запросов на сеанс", 1, 10000),
            ("token_budget", "Лимит токенов на сеанс", 100, 10000000),
        ]:
            widget = QSpinBox()
            widget.setRange(minimum, maximum)
            widget.setValue(getattr(self.service.settings, name))
            self.setting_fields[name] = widget
            form.addRow(title, widget)
        self.ffmpeg = QLineEdit(self.service.settings.ffmpeg)
        self.setting_fields["ffmpeg"] = self.ffmpeg
        ffmpeg_row = QWidget()
        ffmpeg_layout = QHBoxLayout(ffmpeg_row)
        ffmpeg_layout.setContentsMargins(0, 0, 0, 0)
        ffmpeg_layout.addWidget(self.ffmpeg, 1)
        ffmpeg_layout.addWidget(button("Выбрать…", self.choose_ffmpeg))
        form.addRow("FFmpeg (рядом нужен ffprobe)", ffmpeg_row)
        widget = QLineEdit(self.service.settings.advertising_disclosure)
        widget.setPlaceholderText("Прозрачное раскрытие связи, если оно требуется для вашей рекомендации")
        self.setting_fields["advertising_disclosure"] = widget
        form.addRow("Рекламная связь", widget)
        form.addRow("Локальные данные", label(str(self.service.data_dir)))
        form.addRow(
            button(
                "Открыть папку данных",
                lambda: QDesktopServices.openUrl(QUrl.fromLocalFile(str(self.service.data_dir))),
            )
        )
        form.addRow(
            label(
                "Каталог задаётся COMMENTFLOW_DATA_DIR до запуска. По умолчанию — LocalAppData. Переносите базу только при закрытом приложении.",
                "muted",
            )
        )
        self.usage_label = label("")
        form.addRow("Использование API", self.usage_label)
        form.addRow(
            label(
                "Денежная стоимость не рассчитывается: тарифы зависят от модели. Лимиты токенов и запросов останавливают новые вызовы, но не являются денежным бюджетом.",
                "muted",
            )
        )
        cleanup = QHBoxLayout()
        cleanup.addWidget(button("Очистить временные файлы", lambda: self.call(self.service.clear_temp)))
        cleanup.addWidget(button("Очистить историю…", self.clear_history))
        form.addRow(cleanup)
        scroll.setWidget(content)
        outer.addWidget(scroll)
        outer.addWidget(button("Сохранить настройки", self.save_settings, primary=True))
        self.pages.addWidget(page)

    def _build_diagnostics(self):
        page = QWidget()
        layout = QVBoxLayout(page)
        layout.addWidget(label("Диагностика", "heading"))
        layout.addWidget(
            label(
                "Ошибки отдельных материалов видны в их карточках. Журнал не должен содержать ключи API и тексты контекста.",
                "muted",
            )
        )
        self.diagnostics = QTextEdit()
        self.diagnostics.setAcceptRichText(False)
        self.diagnostics.setReadOnly(True)
        layout.addWidget(self.diagnostics)
        layout.addWidget(button("Обновить журнал", self.refresh_diagnostics))
        layout.addWidget(
            button(
                "Открыть папку журналов",
                lambda: QDesktopServices.openUrl(QUrl.fromLocalFile(str(self.service.data_dir / "logs"))),
            )
        )
        self.pages.addWidget(page)

    def refresh(self):
        settings = self.service.settings
        self.mode_label.setText(
            "ДЕМОНСТРАЦИЯ · заранее подготовленные примеры, без запросов ИИ"
            if settings.demo_mode
            else "РЕАЛЬНЫЙ РЕЖИМ · публикация только вручную"
        )
        selected_id = self.current_id
        self.queue.blockSignals(True)
        self.queue.clear()
        selected_item = None
        for material in self.service.db.list_materials():
            demo = " · ДЕМО" if material.get("is_demo") else ""
            title = material.get("title") or material.get("url") or f"Материал #{material['id']}"
            item = QListWidgetItem(
                f"{material.get('status', '')}{demo}\n{title[:100]}\n{material.get('platform', '')}"
            )
            item.setData(Qt.ItemDataRole.UserRole, material["id"])
            self.queue.addItem(item)
            if material["id"] == selected_id:
                selected_item = item
        if selected_item:
            self.queue.setCurrentItem(selected_item)
        elif self.queue.count():
            self.queue.setCurrentRow(0)
            self.current_id = self.queue.item(0).data(Qt.ItemDataRole.UserRole)
        else:
            self.current_id = None
        self.queue.blockSignals(False)
        self.render_card()
        self.refresh_history()
        self.refresh_diagnostics()
        usage = self.service.db.usage()
        self.usage_label.setText(json.dumps(usage, ensure_ascii=False))

    def select_material(self, current, previous=None):
        self.current_id = current.data(Qt.ItemDataRole.UserRole) if current else None
        self.render_card()

    def render_card(self):
        # Preserve edits and the insertion point across background queue updates.
        focus = QApplication.focusWidget()
        restore_focus = None
        if (
            self.current_id == self._rendered_id
            and isinstance(focus, (QTextEdit, QLineEdit))
            and self.card.isAncestorOf(focus)
        ):
            if isinstance(focus, QTextEdit):
                restore_focus = (focus.objectName(), focus.textCursor().position())
            else:
                restore_focus = (focus.objectName(), focus.cursorPosition())
        scroll_position = self.card_scroll.verticalScrollBar().value()
        clear_layout(self.card_layout)
        self._rendered_id = self.current_id
        material = self.service.db.get_material(self.current_id) if self.current_id else None
        if not material:
            self.card_layout.addWidget(label("Ваш рабочий стол готов", "heading"))
            self.card_layout.addWidget(
                label(
                    "Добавьте первый материал или откройте демонстрационный пример.\nВидео можно перетащить прямо в окно.",
                    "muted",
                )
            )
            self.card_layout.addStretch()
            return
        mid = material["id"]
        self.card_layout.addWidget(label(material.get("title") or f"Материал #{mid}", "subheading"))
        self.card_layout.addWidget(
            label(
                f"{material.get('platform', '')} · {material.get('status', '')}"
                + (" · ДЕМОНСТРАЦИОННЫЕ ДАННЫЕ" if material.get("is_demo") else ""),
                "badge",
            )
        )
        source = material.get("url") or material.get("file_path")
        if source:
            self.card_layout.addWidget(label(source, "muted"))
        if material.get("error"):
            self.card_layout.addWidget(label(material["error"], "warning"))
        analysis = parsed_json(material.get("analysis"), {})
        if analysis:
            self.card_layout.addWidget(label(analysis.get("summary", "")))
            confidence = analysis.get("confidence", 0)
            self.card_layout.addWidget(
                label(
                    f"{analysis.get('subject', '')} · {analysis.get('content_type', '')} · уверенность {confidence:.0%}",
                    "muted",
                )
            )
            for warning in analysis.get("warnings", []):
                self.card_layout.addWidget(label(warning, "warning"))
            if analysis.get("main_points"):
                self.card_layout.addWidget(
                    label("\n".join("• " + point for point in analysis["main_points"]))
                )
        self.card_layout.addWidget(label("Контекст и предмет", "subheading"))
        self.card_context = QTextEdit()
        self.card_context.setAcceptRichText(False)
        self.card_context.setPlainText(self.context_drafts.get(mid, material.get("context", "")))
        self.card_context.setObjectName("contextEditor")
        self.card_context.textChanged.connect(
            lambda mid=mid, editor=self.card_context: self.context_drafts.__setitem__(
                mid, editor.toPlainText()
            )
        )
        self.card_context.setMaximumHeight(110)
        self.card_context.setPlaceholderText(
            "Добавьте описание или субтитры. Одна ссылка не раскрывает содержание ролика."
        )
        self.card_layout.addWidget(self.card_context)
        subject_row = QHBoxLayout()
        self.card_subject = QComboBox()
        self.card_subject.addItem("Определять автоматически", "")
        for subject in Subject:
            self.card_subject.addItem(subject.value, subject.value)
        override = self.subject_drafts.get(mid, material.get("subject_override", ""))
        if override:
            self.card_subject.setCurrentIndex(max(0, self.card_subject.findData(override)))
        self.card_subject.currentIndexChanged.connect(
            lambda index, mid=mid, combo=self.card_subject: self.subject_drafts.__setitem__(
                mid, combo.currentData()
            )
        )
        subject_row.addWidget(self.card_subject, 1)
        subject_row.addWidget(button("Сохранить контекст", lambda: self.save_context(mid)))
        subject_row.addWidget(
            button("Обработать", lambda: self.call(self.service.process, mid), primary=True)
        )
        self.card_layout.addLayout(subject_row)
        self.feedback = QLineEdit(self.feedback_drafts.get(mid, ""))
        self.feedback.setObjectName("feedbackEditor")
        self.feedback.textChanged.connect(lambda text, mid=mid: self.feedback_drafts.__setitem__(mid, text))
        self.feedback.setPlaceholderText("Что изменить при повторной генерации?")
        self.card_layout.addWidget(self.feedback)
        actions = QHBoxLayout()
        actions.addWidget(
            button("Переделать", lambda: self.call(self.service.regenerate, mid, self.feedback.text()))
        )
        actions.addWidget(button("Пропустить", lambda: self.skip_material(mid)))
        actions.addWidget(button("Отменить", lambda: self.call(self.service.cancel, mid)))
        self.card_layout.addLayout(actions)
        comments = self.service.db.comments(mid)
        for index, comment in enumerate(comments, 1):
            self._render_comment(comment, material, index)
        if not comments:
            self.card_layout.addWidget(
                label(
                    "Здесь появятся варианты после анализа и проверки. Данные карточки сохраняются при закрытии приложения.",
                    "muted",
                )
            )
        self.card_layout.addWidget(
            label(
                "Оценки ИИ — вспомогательная проверка. Перед публикацией прочитайте комментарий и убедитесь, что он соответствует ролику.",
                "muted",
            )
        )
        self.card_layout.addStretch()
        if restore_focus and restore_focus[0]:
            restored = self.card.findChild(QWidget, restore_focus[0])
            if restored:
                restored.setFocus()
                if isinstance(restored, QTextEdit):
                    cursor = restored.textCursor()
                    cursor.setPosition(min(restore_focus[1], len(restored.toPlainText())))
                    restored.setTextCursor(cursor)
                elif isinstance(restored, QLineEdit):
                    restored.setCursorPosition(restore_focus[1])
        self.card_scroll.verticalScrollBar().setValue(scroll_position)

    def skip_material(self, mid):
        if mid in getattr(self.service, "events", {}):
            self.show_message("Сначала отмените задачу и дождитесь завершения обработки.")
            return
        self.call(self.service.db.skip_material, mid)

    def save_context(self, mid):
        try:
            context, subject = self.card_context.toPlainText(), self.card_subject.currentData()
            self.service.update_context(mid, context, subject)
            self.context_drafts.pop(mid, None)
            self.subject_drafts.pop(mid, None)
            self.refresh()
            self.show_message("Контекст сохранён. Нажмите «Обработать» для анализа.")
        except Exception as exc:
            self.show_message(str(exc))

    def _render_comment(self, comment, material, index):
        frame = QFrame()
        frame.setObjectName("commentCard")
        box = QVBoxLayout(frame)
        box.addWidget(label(f"Вариант {index} · {comment.get('status', '')}", "subheading"))
        cid = comment["id"]
        editor = QTextEdit()
        editor.setAcceptRichText(False)
        editor.setPlainText(self.comment_drafts.get(cid, comment["text"]))
        editor.setObjectName(f"commentEditor_{cid}")
        editor.setReadOnly(cid not in self.comment_editing)
        editor.textChanged.connect(
            lambda cid=cid, editor=editor: (
                self.comment_drafts.__setitem__(cid, editor.toPlainText())
                if not editor.isReadOnly()
                else None
            )
        )
        editor.setMinimumHeight(115)
        editor.setMaximumHeight(180)
        box.addWidget(editor)
        quality = parsed_json(comment.get("quality"), {})
        if quality:
            scores = [
                f"{title} {quality[key]}/10"
                for key, title in [
                    ("relevance", "Уместность"),
                    ("naturalness", "Естественность"),
                    ("factuality", "Достоверность"),
                ]
                if key in quality
            ]
            box.addWidget(label(" · ".join(scores), "muted"))
            for reason in quality.get("reasons", []):
                box.addWidget(label("• " + reason, "warning"))
        actions = QHBoxLayout()
        actions.addWidget(
            button("Скопировать и открыть ролик", lambda: self.copy_open(comment, material), primary=True)
        )
        edit = button(
            "Сохранить" if cid in self.comment_editing else "Редактировать",
            lambda: self.toggle_edit(editor, comment, edit),
        )
        actions.addWidget(edit)
        actions.addWidget(button("Одобрить", lambda: self.mark_comment(comment["id"], "approved")))
        actions.addWidget(button("Опубликовано", lambda: self.mark_comment(comment["id"], "published")))
        if material["id"] in getattr(self.service, "events", {}):
            for index in range(actions.count()):
                widget = actions.itemAt(index).widget()
                if widget:
                    widget.setEnabled(False)
                    widget.setToolTip("Дождитесь завершения обработки или отмените задачу")
        box.addLayout(actions)
        if comment.get("copied_at"):
            box.addWidget(
                label("Скопирован " + comment["copied_at"] + ". Публикация отмечается отдельно.", "muted")
            )
        self.card_layout.addWidget(frame)

    def toggle_edit(self, editor, comment, edit_button):
        if editor.isReadOnly():
            self.comment_editing.add(comment["id"])
            editor.setReadOnly(False)
            editor.setFocus()
            edit_button.setText("Сохранить")
        else:
            try:
                self.service.db.edit_comment(comment["id"], editor.toPlainText())
                self.comment_drafts.pop(comment["id"], None)
                self.comment_editing.discard(comment["id"])
                self.refresh()
                self.show_message(
                    "Текст сохранён. Ручное изменение требует повторной проверки перед публикацией."
                )
            except Exception as exc:
                self.show_message(str(exc))

    def mark_comment(self, comment_id, action):
        if comment_id in self.comment_editing:
            self.show_message("Сначала сохраните редактируемый комментарий.")
            return
        self.call(self.service.db.mark_comment, comment_id, action)

    def copy_open(self, comment, material):
        if comment["id"] in self.comment_editing:
            self.show_message(
                "Сначала сохраните редактируемый комментарий, чтобы скопировать актуальный текст."
            )
            return
        QApplication.clipboard().setText(comment["text"])
        self.call(self.service.db.mark_comment, comment["id"], "copied")
        url = material.get("url", "")
        if url:
            try:
                from .importer import normalize_url

                normal, _, _ = normalize_url(url)
                if not QDesktopServices.openUrl(QUrl(normal)):
                    self.show_message(
                        "Комментарий скопирован. Не удалось открыть браузер — откройте исходную ссылку вручную."
                    )
                    return
            except ValueError:
                self.show_message(
                    "Комментарий скопирован. Адрес источника не прошёл проверку, открытие отменено."
                )
                return
        elif material.get("file_path"):
            QDesktopServices.openUrl(QUrl.fromLocalFile(material["file_path"]))
        self.show_message("Комментарий скопирован. Отметка «Опубликовано» устанавливается вручную.")

    def add_links(self):
        links = [line.strip() for line in self.links.toPlainText().splitlines() if line.strip()]
        if not links:
            self.show_message("Вставьте ссылку или несколько ссылок с новой строки.")
            return
        if len(links) > 500:
            self.show_message("За один импорт можно добавить не более 500 ссылок.")
            return
        successes, errors = 0, []
        for url in links:
            try:
                mid = self.service.add_url(url, self.new_context.toPlainText())
                self.current_id = mid
                successes += 1
            except Exception as exc:
                errors.append(str(exc))
        self.refresh()
        if not errors:
            self.links.clear()
            self.new_context.clear()
        self.show_message(
            f"Обработано ссылок: {successes}." + (" Замечания: " + "; ".join(errors[:3]) if errors else "")
        )

    def add_text(self):
        context = self.new_context.toPlainText().strip()
        if not context:
            self.show_message("Вставьте текст описания, субтитры или дополнительный контекст.")
            return
        mid = self.call(self.service.add_text, context)
        if mid:
            self.current_id = mid
            self.new_context.clear()
            self.refresh()

    def import_files(self):
        paths, _ = QFileDialog.getOpenFileNames(
            self, "Выберите видео", "", "Видео (*.mp4 *.mov *.webm *.mkv)"
        )
        if paths:
            self.call(self.service.add_files, paths)

    def import_csv(self):
        path, _ = QFileDialog.getOpenFileName(
            self, "Пакетный импорт: CSV с колонками url, context", "", "CSV (*.csv)"
        )
        if path:
            self.call(self.service.add_csv, path)

    def refresh_history(self):
        if not hasattr(self, "history"):
            return
        materials = self.service.db.list_materials(self.history_search.text())
        selected_status = self.history_filter.currentData() or ""
        rows = []
        for material in materials:
            comments = self.service.db.comments(material["id"])
            for comment in comments or [{}]:
                if (
                    not selected_status
                    or material.get("status") == selected_status
                    or comment.get("status") == selected_status
                    or (selected_status == "Скопирован" and comment.get("copied_at"))
                ):
                    rows.append((material, comment))
        self.history_rows = rows
        self.history.setRowCount(len(rows))
        for row, (material, comment) in enumerate(rows):
            analysis = parsed_json(material.get("analysis"), {})
            values = [
                material.get("created_at", ""),
                material.get("platform", "") + (" · ДЕМО" if material.get("is_demo") else ""),
                analysis.get("topic") or material.get("title", ""),
                comment.get("text", ""),
                comment.get("status") or material.get("status", ""),
            ]
            for col, value in enumerate(values):
                item = QTableWidgetItem(str(value))
                item.setToolTip(str(value))
                self.history.setItem(row, col, item)
        self.history.resizeRowsToContents()

    def open_history_material(self, *args):
        row = self.history.currentRow()
        if 0 <= row < len(self.history_rows):
            self.current_id = self.history_rows[row][0]["id"]
            self.navigation.setCurrentRow(0)
            self.refresh()

    def delete_selected(self):
        row = self.history.currentRow()
        if 0 <= row < len(self.history_rows):
            mid = self.history_rows[row][0]["id"]
            if mid in getattr(self.service, "events", {}):
                self.show_message("Сначала отмените задачу и дождитесь завершения, затем удалите материал.")
                return
            if (
                QMessageBox.question(
                    self, "Удаление", "Удалить материал и его комментарии? Это действие нельзя отменить."
                )
                == QMessageBox.StandardButton.Yes
            ):
                self.call(self.service.cancel, mid)
                self.call(self.service.db.delete_material, mid)

    def export_history(self, fmt):
        path, _ = QFileDialog.getSaveFileName(
            self, "Экспорт истории", f"commentflow-history.{fmt}", f"{fmt.upper()} (*.{fmt})"
        )
        if path:
            self.call(self.service.db.export_history, path, fmt)
            self.show_message(
                "История экспортирована. Файл содержит контекст и комментарии — учитывайте это при передаче другим людям."
            )

    def _load_rules(self):
        settings = self.service.settings
        self.instructions.setPlainText(settings.instructions)
        self.banned.setPlainText("\n".join(settings.banned))
        for subject, editor in self.subject_rules.items():
            editor.setPlainText(settings.subject_rules.get(subject, ""))
        self.resources_table.load(self.service.db.resources())
        self.facts_table.load(self.service.db.facts())

    def save_rules(self):
        try:
            values = self.service.settings.model_dump()
            values.update(
                instructions=self.instructions.toPlainText(),
                banned=[line.strip() for line in self.banned.toPlainText().splitlines() if line.strip()],
                subject_rules={
                    subject: editor.toPlainText() for subject, editor in self.subject_rules.items()
                },
            )
            resources = self.resources_table.values()
            facts = self.facts_table.values()
            for row in resources:
                if not row["name"] or row["kind"] not in {"resource", "teacher", "platform"}:
                    raise ValueError(
                        "Укажите название и тип каждого ресурса: resource, teacher или platform."
                    )
                if row["subject"] not in {subject.value for subject in Subject}:
                    raise ValueError(
                        "Предмет ресурса должен совпадать с названием категории, например «ЕГЭ по русскому языку»."
                    )
            for row in facts:
                if not row["entity"] or not row["fact"]:
                    raise ValueError("Укажите сущность и текст каждого факта.")
            self.service.save_settings(Settings.model_validate(values))
            self.service.db.save_resources(resources)
            self.service.db.save_facts(facts)
            self.show_message("Правила и база знаний сохранены.")
        except Exception as exc:
            self.show_message(str(exc))

    def save_settings(self):
        try:
            values = self.service.settings.model_dump()
            for name, widget in self.setting_fields.items():
                if isinstance(widget, QCheckBox):
                    values[name] = widget.isChecked()
                elif isinstance(widget, QSpinBox):
                    values[name] = widget.value()
                elif isinstance(widget, QComboBox):
                    values[name] = widget.currentText().strip()
                else:
                    values[name] = widget.text().strip()
            if values["min_chars"] > values["max_chars"] or values["min_lines"] > values["max_lines"]:
                raise ValueError("Минимальная длина и число строк не должны превышать максимальные.")
            self.service.save_settings(Settings.model_validate(values))
            self.apply_theme()
            self.refresh()
            self.show_message("Настройки сохранены. Изменения применяются к следующим задачам.")
            return True
        except Exception as exc:
            self.show_message(str(exc))
            return False

    def save_key(self):
        if not self.api_key.text().strip():
            self.show_message("Введите ключ. Для удаления используйте отдельную кнопку.")
            return
        try:
            self.service.store_key(self.api_key.text().strip())
            self.api_key.clear()
            self.show_message(
                "API-ключ сохранён в системном хранилище. Переключите режим и разрешите передачу контекста для работы с API."
            )
        except Exception as exc:
            self.api_key.clear()
            self.show_message(str(exc))

    def test_connection(self):
        if self.save_settings():
            self.call(self.service.connection_test)

    def update_available_models(self, models):
        selected = self.model.currentText()
        self.model.clear()
        self.model.addItems(sorted(set(models)))
        self.model.setCurrentText(selected)

    def choose_ffmpeg(self):
        path, _ = QFileDialog.getOpenFileName(
            self, "Выберите ffmpeg.exe", "", "FFmpeg (ffmpeg.exe ffmpeg);;Все файлы (*)"
        )
        if path:
            self.ffmpeg.setText(path)

    def clear_history(self):
        if (
            QMessageBox.question(
                self, "Очистка истории", "Удалить все материалы и комментарии? Это действие нельзя отменить."
            )
            == QMessageBox.StandardButton.Yes
        ):
            self.call(self.service.clear_history)

    def refresh_diagnostics(self):
        if not hasattr(self, "diagnostics"):
            return
        path = self.service.data_dir / "logs" / "commentflow.log"
        try:
            if path.exists():
                with path.open("rb") as log:
                    log.seek(max(0, path.stat().st_size - 100000))
                    text = log.read().decode("utf-8", errors="replace")
                self.diagnostics.setPlainText(text)
            else:
                self.diagnostics.setPlainText("Диагностических записей пока нет.")
        except OSError:
            self.diagnostics.setPlainText("Не удалось прочитать журнал. Проверьте доступ к каталогу данных.")

    def focus_links(self):
        self.navigation.setCurrentRow(0)
        self.links.setFocus()

    def focus_search(self):
        self.navigation.setCurrentRow(1)
        self.history_search.setFocus()

    def check_clipboard(self):
        if not self.service.settings.clipboard_watch:
            return
        text = QApplication.clipboard().text().strip()
        if len(text) > 2048 or not text or text == self.last_clipboard:
            return
        # Only valid social source URLs are retained, never arbitrary clipboard text.
        try:
            from .importer import normalize_url

            normalized, platform, _ = normalize_url(text)
        except (ValueError, ImportError):
            return
        self.last_clipboard = normalized
        self.clipboard_label.setText(f"В буфере ссылка {platform}. Добавить в очередь?")
        self.clipboard_bar.show()

    def import_clipboard(self):
        if self.last_clipboard:
            self.call(self.service.add_url, self.last_clipboard)
            self.clipboard_bar.hide()

    def dragEnterEvent(self, event):
        if event.mimeData().hasUrls():
            files = [url.toLocalFile() for url in event.mimeData().urls() if url.isLocalFile()]
            if files and all(
                Path(path).suffix.lower() in {".mp4", ".mov", ".mkv", ".webm", ".csv"} for path in files
            ):
                event.acceptProposedAction()

    def dropEvent(self, event):
        files = [url.toLocalFile() for url in event.mimeData().urls() if url.isLocalFile()]
        media = [path for path in files if Path(path).suffix.lower() in {".mp4", ".mov", ".mkv", ".webm"}]
        if media:
            self.call(self.service.add_files, media)
        for path in files:
            if Path(path).suffix.lower() == ".csv":
                self.call(self.service.add_csv, path)
        event.acceptProposedAction()

    def closeEvent(self, event):
        if self._shutdown_done:
            event.accept()
            return
        event.ignore()
        if self._closing_thread is not None:
            return
        self.show_message("Завершение работы… Дожидаемся остановки текущей операции и сохраняем очередь.")
        self.pages.setEnabled(False)
        self.navigation.setEnabled(False)
        self._closing_thread = threading.Thread(
            target=self._shutdown_service, name="commentflow-ui-shutdown", daemon=True
        )
        self._closing_thread.start()
        QTimer.singleShot(100, self._poll_shutdown)

    def _shutdown_service(self):
        self.service.shutdown()

    def _poll_shutdown(self):
        if self._closing_thread.is_alive():
            QTimer.singleShot(100, self._poll_shutdown)
            return
        self._shutdown_done = True
        self.close()

    def apply_theme(self):
        dark = self.service.settings.theme == "Тёмная"
        bg, panel, sidebar = ("#10151f", "#192131", "#121927") if dark else ("#f4f6fb", "#ffffff", "#eaf0f8")
        text, muted, border = ("#edf2fc", "#9eacc2", "#2b374b") if dark else ("#17243a", "#5e6f86", "#d8e0ed")
        self.setStyleSheet(f"""
            QWidget {{ font-family: 'Segoe UI', 'Inter', sans-serif; font-size: 13px; color: {text}; }}
            QMainWindow, QStackedWidget, QScrollArea, QScrollArea > QWidget > QWidget {{ background: {bg}; }}
            #sidebar {{ background: {sidebar}; border-right: 1px solid {border}; }}
            QLabel[kind='brand'] {{ font-size: 25px; font-weight: 750; letter-spacing: -0.7px; }}
            QLabel[kind='heading'] {{ font-size: 26px; font-weight: 700; padding-top: 4px; padding-bottom: 5px; }}
            QLabel[kind='subheading'] {{ font-size: 15px; font-weight: 650; padding: 5px 0; }}
            QLabel[kind='muted'] {{ color: {muted}; line-height: 1.4; }}
            QLabel[kind='badge'] {{ color: {"#b1bbff" if dark else "#4e4eaa"}; font-size: 11px; font-weight: 650; padding: 7px 0; }}
            QLabel[kind='notice'] {{ background: {panel}; border: 1px solid {border}; border-radius: 9px; padding: 10px 13px; }}
            QLabel[kind='warning'] {{ color: {"#f1bf7c" if dark else "#895314"}; padding: 3px 0; }}
            QPushButton {{ background: {panel}; border: 1px solid {border}; border-radius: 7px; padding: 9px 12px; font-weight: 550; }}
            QPushButton:hover {{ border-color: #8390ed; }}
            QPushButton:pressed {{ background: {"#283550" if dark else "#dde5f4"}; }}
            QPushButton[primary='true'] {{ background: #7467e9; color: white; border-color: #8275f5; }}
            QPushButton[primary='true']:hover {{ background: #8376f3; }}
            QLineEdit, QTextEdit, QSpinBox, QComboBox {{ background: {panel}; border: 1px solid {border}; border-radius: 7px; padding: 8px; selection-background-color: #7165d8; }}
            QLineEdit:focus, QTextEdit:focus, QComboBox:focus {{ border-color: #8d80f5; }}
            QListWidget, QTableWidget {{ background: {panel}; alternate-background-color: {sidebar}; border: 1px solid {border}; border-radius: 9px; outline: none; }}
            QListWidget::item {{ padding: 12px 10px; border-bottom: 1px solid {border}; }}
            QListWidget::item:selected {{ background: {"#303251" if dark else "#e0dcfb"}; border-left: 3px solid #998afa; }}
            #navigation {{ background: transparent; border: none; }}
            #navigation::item {{ padding: 13px 10px; border: none; border-radius: 7px; }}
            #navigation::item:selected {{ background: {"#292c48" if dark else "#dcd8f7"}; }}
            #commentCard {{ background: {panel}; border: 1px solid {border}; border-radius: 11px; padding: 8px; }}
            QHeaderView::section {{ background: {sidebar}; color: {muted}; padding: 10px; border: none; border-bottom: 1px solid {border}; }}
            QTabWidget::pane {{ border: 1px solid {border}; border-radius: 7px; }}
            QTabBar::tab {{ background: {panel}; padding: 10px; border-bottom: 2px solid transparent; }}
            QTabBar::tab:selected {{ border-bottom-color: #9588f5; }}
            QCheckBox {{ padding: 5px 0; }}
            QCheckBox::indicator {{ width: 18px; height: 18px; }}
            QSplitter::handle {{ background: {bg}; width: 7px; }}
            QScrollBar:vertical {{ background: {bg}; width: 9px; }}
            QScrollBar::handle:vertical {{ background: {border}; border-radius: 4px; min-height: 22px; }}
            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {{ height: 0; }}
            QToolTip {{ background: {panel}; color: {text}; border: 1px solid {border}; padding: 6px; }}
        """)
