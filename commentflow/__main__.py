import argparse
import logging
import os
import sys
import tempfile
import time
from logging.handlers import RotatingFileHandler
from pathlib import Path

from platformdirs import user_data_dir
from PySide6.QtCore import QLockFile, QTimer
from PySide6.QtWidgets import QApplication, QMessageBox


def main():
    parser = argparse.ArgumentParser(description="CommentFlow AI")
    parser.add_argument("--data-dir", type=Path, help="Каталог локальных данных (по умолчанию LocalAppData)")
    parser.add_argument("--demo", action="store_true", help="Открыть подготовленный демонстрационный пример")
    parser.add_argument(
        "--smoke-test", action="store_true", help="Проверить запуск на изолированных демоданных и завершиться"
    )
    args = parser.parse_args()
    scratch = tempfile.TemporaryDirectory(prefix="commentflow-check-") if args.smoke_test else None
    if args.smoke_test:
        os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
    app = QApplication(sys.argv[:1])
    app.setApplicationName("CommentFlow AI")
    app.setOrganizationName("CommentFlow")
    data_dir = args.data_dir or Path(
        os.environ.get("COMMENTFLOW_DATA_DIR")
        or user_data_dir("CommentFlow AI", appauthor=False, roaming=False)
    )
    if scratch:
        data_dir = Path(scratch.name)
    data_dir.mkdir(parents=True, exist_ok=True)
    instance_lock = QLockFile(str(data_dir / "instance.lock"))
    if not instance_lock.tryLock(100):
        QMessageBox.warning(None, "CommentFlow AI", "Приложение уже открыто с этим каталогом данных.")
        return 1
    logs = data_dir / "logs"
    logs.mkdir(exist_ok=True)
    handler = RotatingFileHandler(
        logs / "commentflow.log", maxBytes=2_000_000, backupCount=3, encoding="utf-8"
    )
    handler.setFormatter(logging.Formatter("%(asctime)s %(levelname)s %(name)s %(message)s"))
    logger = logging.getLogger("commentflow")
    logger.setLevel(logging.INFO)
    logger.addHandler(handler)
    # Do not enable HTTP body logging: it may contain private source text.
    from .service import AppService
    from .ui import MainWindow

    try:
        service = AppService(data_dir)
        window = MainWindow(service)
    except Exception:
        QMessageBox.critical(
            None,
            "Ошибка запуска",
            "Не удалось открыть локальные данные. Проверьте права доступа или укажите другой --data-dir. Не удаляйте базу без резервной копии.",
        )
        return 1
    window.show()
    if args.demo or (service.settings.demo_mode and not service.db.list_materials()):
        service.seed_demo()
    if args.smoke_test:
        started = time.monotonic()

        def verify():
            if service.events and time.monotonic() - started < 20:
                QTimer.singleShot(100, verify)
                return
            rows = service.db.list_materials()
            passed = (
                len(rows) == 1 and len(service.db.comments(rows[0]["id"])) == 3 and bool(rows[0]["analysis"])
            )
            app.exit(0 if passed else 2)

        QTimer.singleShot(200, verify)
    result = app.exec()
    service.shutdown()
    instance_lock.unlock()
    if scratch:
        handler.close()
        logger.removeHandler(handler)
        scratch.cleanup()
    return result


if __name__ == "__main__":
    raise SystemExit(main())
