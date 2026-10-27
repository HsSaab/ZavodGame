"""SQLite storage. Every operation owns a connection; no connection crosses threads."""

import csv
import json
import sqlite3
from contextlib import contextmanager
from datetime import UTC, datetime
from pathlib import Path

from .models import ImportedMaterial, Settings, Status, Subject


def now():
    return datetime.now(UTC).isoformat()


class Database:
    def __init__(self, path: Path):
        self.path = Path(path)
        self.path.parent.mkdir(parents=True, exist_ok=True)
        self.migrate()

    @contextmanager
    def connection(self):
        con = sqlite3.connect(self.path, timeout=20)
        con.row_factory = sqlite3.Row
        con.execute("PRAGMA foreign_keys=ON")
        try:
            with con:
                yield con
        finally:
            con.close()

    def migrate(self):
        with self.connection() as c:
            c.execute("PRAGMA journal_mode=WAL")
            version = c.execute("PRAGMA user_version").fetchone()[0]
            if version > 1:
                raise RuntimeError("База создана более новой версией CommentFlow AI. Обновите приложение.")
            if version == 0:
                c.executescript("""
                BEGIN;
                CREATE TABLE materials (
                  id INTEGER PRIMARY KEY, source_key TEXT NOT NULL UNIQUE, platform TEXT NOT NULL,
                  url TEXT NOT NULL DEFAULT '',title TEXT NOT NULL DEFAULT '',context TEXT NOT NULL DEFAULT '',
                  file_path TEXT NOT NULL DEFAULT '',is_demo INTEGER NOT NULL DEFAULT 0,
                  status TEXT NOT NULL,subject TEXT NOT NULL DEFAULT '',subject_override TEXT NOT NULL DEFAULT '',
                  analysis TEXT,error TEXT NOT NULL DEFAULT '',created_at TEXT NOT NULL,updated_at TEXT NOT NULL);
                CREATE TABLE analyses (id INTEGER PRIMARY KEY,material_id INTEGER NOT NULL REFERENCES materials(id) ON DELETE CASCADE,
                  payload TEXT NOT NULL,created_at TEXT NOT NULL);
                CREATE TABLE comments (id INTEGER PRIMARY KEY,material_id INTEGER NOT NULL REFERENCES materials(id) ON DELETE CASCADE,
                  text TEXT NOT NULL,resource TEXT NOT NULL DEFAULT '',quality TEXT NOT NULL,status TEXT NOT NULL,
                  created_at TEXT NOT NULL,copied_at TEXT,published_at TEXT);
                CREATE TABLE processing_history (id INTEGER PRIMARY KEY,material_id INTEGER NOT NULL REFERENCES materials(id) ON DELETE CASCADE,
                  status TEXT NOT NULL,detail TEXT NOT NULL DEFAULT '',created_at TEXT NOT NULL);
                CREATE TABLE tasks (material_id INTEGER PRIMARY KEY REFERENCES materials(id) ON DELETE CASCADE,
                  state TEXT NOT NULL,updated_at TEXT NOT NULL);
                CREATE TABLE settings (key TEXT PRIMARY KEY,value TEXT NOT NULL);
                CREATE TABLE rules (name TEXT PRIMARY KEY,value TEXT NOT NULL);
                CREATE TABLE resources (id INTEGER PRIMARY KEY,name TEXT NOT NULL,subject TEXT NOT NULL,
                  kind TEXT NOT NULL DEFAULT 'resource',verified INTEGER NOT NULL DEFAULT 0,description TEXT NOT NULL DEFAULT '');
                CREATE TABLE facts (id INTEGER PRIMARY KEY,subject TEXT NOT NULL,entity TEXT NOT NULL,
                  fact TEXT NOT NULL,verified INTEGER NOT NULL DEFAULT 0);
                CREATE TABLE usage (id INTEGER PRIMARY KEY,payload TEXT NOT NULL,created_at TEXT NOT NULL);
                PRAGMA user_version=1;
                COMMIT;
                """)
                defaults = [
                    (
                        "фипи",
                        Subject.RUSSIAN,
                        "resource",
                        1,
                        "Официальные материалы ЕГЭ. Проверяйте актуальный год.",
                    ),
                    ("решуегэ", Subject.RUSSIAN, "resource", 1, "Банк тренировочных заданий."),
                    ("Дощинский", Subject.RUSSIAN, "resource", 0, ""),
                    ("Дима Даль", Subject.RUSSIAN, "teacher", 0, ""),
                    (
                        "фипи",
                        Subject.SOCIAL,
                        "resource",
                        1,
                        "Официальные материалы ЕГЭ. Проверяйте актуальный год.",
                    ),
                    ("решуегэ", Subject.SOCIAL, "resource", 1, "Банк тренировочных заданий."),
                    ("Котова и Лискова", Subject.SOCIAL, "resource", 0, ""),
                    ("Лиза Греф", Subject.SOCIAL, "teacher", 0, ""),
                    ("егэхаб", Subject.GENERAL, "platform", 0, ""),
                ]
                c.executemany(
                    "INSERT INTO resources(name,subject,kind,verified,description) VALUES(?,?,?,?,?)",
                    defaults,
                )

    def load_settings(self):
        with self.connection() as c:
            row = c.execute("SELECT value FROM settings WHERE key='app'").fetchone()
        return Settings.model_validate_json(row[0]) if row else Settings()

    def save_settings(self, settings):
        with self.connection() as c:
            c.execute("INSERT OR REPLACE INTO settings VALUES('app',?)", (settings.model_dump_json(),))
            c.execute("INSERT OR REPLACE INTO rules VALUES('instructions',?)", (settings.instructions,))
            c.execute(
                "INSERT OR REPLACE INTO rules VALUES('banned',?)",
                (json.dumps(settings.banned, ensure_ascii=False),),
            )
            c.execute(
                "INSERT OR REPLACE INTO rules VALUES('subjects',?)",
                (json.dumps(settings.subject_rules, ensure_ascii=False),),
            )

    def add_material(self, item: ImportedMaterial):
        stamp = now()
        with self.connection() as c:
            c.execute(
                """INSERT OR IGNORE INTO materials
              (source_key,platform,url,title,context,file_path,is_demo,status,created_at,updated_at)
              VALUES(?,?,?,?,?,?,?,?,?,?)""",
                (
                    item.source_key,
                    item.platform,
                    item.url,
                    item.title,
                    item.context,
                    item.file_path,
                    int(item.is_demo),
                    Status.WAITING,
                    stamp,
                    stamp,
                ),
            )
            return c.execute("SELECT id FROM materials WHERE source_key=?", (item.source_key,)).fetchone()[0]

    def get_material(self, material_id):
        with self.connection() as c:
            row = c.execute("SELECT * FROM materials WHERE id=?", (material_id,)).fetchone()
            return dict(row) if row else None

    def list_materials(self, search="", status=""):
        with self.connection() as c:
            return [
                dict(r)
                for r in c.execute(
                    """SELECT * FROM materials
              WHERE (title LIKE ? OR context LIKE ? OR url LIKE ? OR EXISTS
                (SELECT 1 FROM comments c WHERE c.material_id=materials.id AND c.text LIKE ?))
                AND (?='' OR status=? OR EXISTS (SELECT 1 FROM comments c WHERE c.material_id=materials.id AND c.status=?))
                ORDER BY id DESC""",
                    ("%" + search + "%",) * 4 + (status, status, status),
                )
            ]

    def update_material(self, material_id, **fields):
        allowed = {"status", "subject", "subject_override", "analysis", "context", "error", "title"}
        if not fields.keys() <= allowed:
            raise ValueError("Недопустимые поля материала")
        fields["updated_at"] = now()
        with self.connection() as c:
            c.execute(
                "UPDATE materials SET " + ",".join(f"{k}=?" for k in fields) + " WHERE id=?",
                (*fields.values(), material_id),
            )
            if "status" in fields:
                c.execute(
                    "INSERT INTO processing_history(material_id,status,detail,created_at) SELECT id,?,?,? FROM materials WHERE id=?",
                    (fields["status"], fields.get("error", ""), now(), material_id),
                )

    def save_analysis(self, material_id, analysis):
        payload = analysis.model_dump_json()
        with self.connection() as c:
            c.execute(
                "INSERT INTO analyses(material_id,payload,created_at) VALUES(?,?,?)",
                (material_id, payload, now()),
            )
            c.execute(
                "UPDATE materials SET analysis=?,subject=?,title=CASE WHEN title='' THEN ? ELSE title END WHERE id=?",
                (payload, analysis.subject, analysis.topic, material_id),
            )

    def comments(self, material_id):
        with self.connection() as c:
            return [
                dict(r)
                for r in c.execute("SELECT * FROM comments WHERE material_id=? ORDER BY id", (material_id,))
            ]

    def add_comment(self, material_id, candidate, quality, status):
        with self.connection() as c:
            c.execute(
                "INSERT INTO comments(material_id,text,resource,quality,status,created_at) VALUES(?,?,?,?,?,?)",
                (material_id, candidate.text, candidate.resource, quality.model_dump_json(), status, now()),
            )

    def recent_comments(self, limit=-1):
        with self.connection() as c:
            return [
                dict(r)
                for r in c.execute(
                    """SELECT comments.* FROM comments JOIN materials ON materials.id=comments.material_id
                WHERE materials.is_demo=0 ORDER BY comments.id DESC LIMIT ?""",
                    (limit,),
                )
            ]

    def edit_comment(self, comment_id, text):
        if not text.strip():
            raise ValueError("Комментарий не может быть пустым")
        report = json.dumps(
            {
                "passed": False,
                "relevance": 0,
                "naturalness": 0,
                "factuality": 0,
                "reasons": ["Изменён вручную. Проверка качества не выполнялась."],
            },
            ensure_ascii=False,
        )
        with self.connection() as c:
            c.execute(
                "UPDATE comments SET text=?,quality=?,status=? WHERE id=?",
                (text, report, Status.REVIEW, comment_id),
            )

    def mark_comment(self, comment_id, action):
        with self.connection() as c:
            if action == "copied":
                c.execute("UPDATE comments SET copied_at=? WHERE id=?", (now(), comment_id))
            elif action == "published":
                c.execute(
                    "UPDATE comments SET published_at=?,status='Опубликовано' WHERE id=?", (now(), comment_id)
                )
            elif action == "approved":
                c.execute("UPDATE comments SET status='Одобрен' WHERE id=?", (comment_id,))
            else:
                raise ValueError("Неизвестное действие")

    def skip_material(self, material_id):
        self.update_material(material_id, status=Status.SKIPPED)

    def delete_material(self, material_id):
        with self.connection() as c:
            c.execute("DELETE FROM materials WHERE id=?", (material_id,))

    def clear_history(self):
        with self.connection() as c:
            c.execute("DELETE FROM materials")

    def set_task(self, material_id, state):
        with self.connection() as c:
            c.execute("INSERT OR REPLACE INTO tasks VALUES(?,?,?)", (material_id, state, now()))

    def pending_tasks(self):
        with self.connection() as c:
            return [
                r[0] for r in c.execute("SELECT material_id FROM tasks WHERE state IN ('queued','running')")
            ]

    def _rows(self, table):
        with self.connection() as c:
            return [dict(r) for r in c.execute(f"SELECT * FROM {table} ORDER BY id")]

    def resources(self):
        return self._rows("resources")

    def facts(self):
        return self._rows("facts")

    def _replace_rows(self, table, fields, rows):
        if len(rows) > 500:
            raise ValueError("Не более 500 записей")
        with self.connection() as c:
            c.execute(f"DELETE FROM {table}")
            for row in rows:
                values = [row.get(field, 0 if field == "verified" else "") for field in fields]
                c.execute(
                    f"INSERT INTO {table} ({','.join(fields)}) VALUES ({','.join('?' for _ in fields)})",
                    values,
                )

    def save_resources(self, rows):
        for row in rows:
            if not str(row.get("name", "")).strip():
                raise ValueError("Каждому ресурсу нужно название")
            if row.get("kind") not in {"resource", "teacher", "platform"}:
                raise ValueError("Тип ресурса должен быть resource, teacher или platform")
            if row.get("subject") not in {*list(Subject), "Все", ""}:
                raise ValueError("Укажите предмет из списка категорий или Все")
            if row.get("verified", False) not in (False, True, 0, 1):
                raise ValueError("Подтверждение ресурса должно быть логическим значением")
        self._replace_rows("resources", ["name", "subject", "kind", "verified", "description"], rows)

    def save_facts(self, rows):
        for row in rows:
            if not str(row.get("entity", "")).strip() or not str(row.get("fact", "")).strip():
                raise ValueError("Укажите объект и формулировку факта")
            if row.get("subject") not in {*list(Subject), "Все", ""}:
                raise ValueError("Укажите предмет из списка категорий или Все")
            if row.get("verified", False) not in (False, True, 0, 1):
                raise ValueError("Подтверждение факта должно быть логическим значением")
        self._replace_rows("facts", ["subject", "entity", "fact", "verified"], rows)

    def record_usage(self, payload):
        # Only usage counters; never persist request bodies or credentials here.
        permitted = {
            "requests",
            "input_tokens",
            "output_tokens",
            "total_tokens",
            "model",
            "uncertain",
            "estimated_tokens",
        }
        safe = {k: v for k, v in payload.items() if k in permitted}
        with self.connection() as c:
            c.execute("INSERT INTO usage(payload,created_at) VALUES(?,?)", (json.dumps(safe), now()))

    def usage(self):
        totals = {
            "requests": 0,
            "input_tokens": 0,
            "output_tokens": 0,
            "total_tokens": 0,
            "estimated_tokens": 0,
        }
        with self.connection() as c:
            for row in c.execute("SELECT payload FROM usage"):
                data = json.loads(row[0])
                for key in totals:
                    totals[key] += int(data.get(key, 0) or 0)
        totals["cost"] = "Расчёт стоимости недоступен. Лимиты задаются в запросах и токенах."
        return totals

    def export_history(self, path, format):
        with self.connection() as c:
            rows = [
                dict(r)
                for r in c.execute("""SELECT m.created_at,m.platform,m.url,m.title,m.subject,m.is_demo,
              c.text,c.status,c.quality,c.copied_at,c.published_at FROM materials m
              LEFT JOIN comments c ON c.material_id=m.id ORDER BY m.id,c.id""")
            ]
        if format.lower() == "json":
            Path(path).write_text(json.dumps(rows, ensure_ascii=False, indent=2), encoding="utf-8")
        elif format.lower() == "csv":
            keys = (
                list(rows[0])
                if rows
                else [
                    "created_at",
                    "platform",
                    "url",
                    "title",
                    "subject",
                    "is_demo",
                    "text",
                    "status",
                    "quality",
                    "copied_at",
                    "published_at",
                ]
            )
            with open(path, "w", encoding="utf-8-sig", newline="") as f:
                writer = csv.DictWriter(f, fieldnames=keys)
                writer.writeheader()
                for row in rows:
                    writer.writerow(
                        {
                            k: (
                                "'" + v
                                if isinstance(v, str) and v.lstrip().startswith(("=", "+", "-", "@"))
                                else v
                            )
                            for k, v in row.items()
                        }
                    )
        else:
            raise ValueError("Формат экспорта должен быть CSV или JSON")
