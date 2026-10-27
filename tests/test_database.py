import json
import sqlite3
from concurrent.futures import ThreadPoolExecutor

import pytest

from commentflow.database import Database
from commentflow.importer import import_text, import_url
from commentflow.models import Candidate, QualityReport, Settings, Status, Subject


def report():
    return QualityReport(passed=True, relevance=9, naturalness=8, factuality=9)


def test_persistence_duplicates_and_schema(tmp_path):
    db = Database(tmp_path / "state.db")
    first = db.add_material(import_url("https://www.tiktok.com/@name/video/123456789?utm=1"))
    assert first == db.add_material(import_url("https://tiktok.com/@other/video/123456789"))
    db.save_settings(Settings(demo_mode=False))
    Database(db.path).migrate()
    assert db.get_material(first)["platform"] == "TikTok"
    assert not Database(db.path).load_settings().demo_mode
    with db.connection() as c:
        assert c.execute("PRAGMA user_version").fetchone()[0] == 1


def test_threaded_writes_cascade_and_rollback(tmp_path):
    db = Database(tmp_path / "state.db")
    with ThreadPoolExecutor(max_workers=4) as pool:
        ids = list(pool.map(lambda n: db.add_material(import_text(f"Контекст о ЕГЭ {n}")), range(15)))
    assert len(set(ids)) == 15
    db.add_comment(ids[0], Candidate(text="Первый вариант"), report(), Status.READY)
    db.set_task(ids[0], "queued")
    db.delete_material(ids[0])
    assert not db.comments(ids[0])
    with db.connection() as c:
        assert not c.execute("SELECT * FROM tasks WHERE material_id=?", (ids[0],)).fetchall()
    with pytest.raises(RuntimeError), db.connection() as c:
        c.execute("DELETE FROM materials")
        raise RuntimeError("rollback")
    assert len(db.list_materials()) == 14


def test_edit_copy_publish_search_export(tmp_path):
    db = Database(tmp_path / "state.db")
    ident = db.add_material(import_text("Паронимы ЕГЭ"))
    db.add_comment(ident, Candidate(text="=Формула\nУникальная мысль"), report(), Status.READY)
    comment = db.comments(ident)[0]
    db.mark_comment(comment["id"], "copied")
    current = db.comments(ident)[0]
    assert current["copied_at"] and not current["published_at"]
    assert db.list_materials("Уникальная")[0]["id"] == ident
    db.edit_comment(comment["id"], "Изменено вручную")
    assert db.comments(ident)[0]["status"] == Status.REVIEW
    assert not json.loads(db.comments(ident)[0]["quality"])["passed"]
    db.mark_comment(comment["id"], "approved")
    assert not db.comments(ident)[0]["published_at"]
    db.mark_comment(comment["id"], "published")
    assert db.comments(ident)[0]["published_at"]
    assert db.list_materials(status="Опубликовано")
    db.edit_comment(comment["id"], "=SUM(A1)")
    db.export_history(tmp_path / "out.csv", "csv")
    assert "'=SUM(A1)" in (tmp_path / "out.csv").read_text(encoding="utf-8-sig")
    db.export_history(tmp_path / "out.json", "json")
    assert json.loads((tmp_path / "out.json").read_text())[0]["text"] == "=SUM(A1)"


def test_knowledge_validation_is_atomic(tmp_path):
    db = Database(tmp_path / "state.db")
    original = db.resources()
    with pytest.raises(ValueError):
        db.save_resources([{"name": "Name", "kind": "typo", "subject": Subject.RUSSIAN}])
    assert db.resources() == original
    db.save_facts(
        [
            {
                "entity": "Продукт",
                "subject": Subject.GENERAL,
                "fact": "Проверяемая формулировка",
                "verified": False,
            }
        ]
    )
    assert not db.facts()[0]["verified"]


def test_usage_counts_deltas_and_future_schema_rejected(tmp_path):
    db = Database(tmp_path / "state.db")
    for _ in range(2):
        db.record_usage(
            {
                "requests": 1,
                "input_tokens": 10,
                "output_tokens": 5,
                "total_tokens": 15,
                "api_key": "MUST_NOT_PERSIST",
            }
        )
    assert db.usage()["requests"] == 2
    assert db.usage()["total_tokens"] == 30
    assert b"MUST_NOT_PERSIST" not in db.path.read_bytes()
    with sqlite3.connect(db.path) as c:
        c.execute("PRAGMA user_version=99")
    with pytest.raises(RuntimeError, match="новой"):
        Database(db.path)
