import pytest

from commentflow.models import Analysis, Candidate, Settings, Subject
from commentflow.quality import normalize, similarity, validate_local


@pytest.fixture
def analysis():
    return Analysis(
        topic="Сочинение",
        subject=Subject.RUSSIAN,
        summary="Связь аргумента и тезиса",
        main_points=["Связь аргумента и тезиса"],
        emotion="Спокойная",
        content_type="Совет",
        suitable_response="Совет",
        sufficient_context=True,
        confidence=0.9,
    )


@pytest.fixture
def resources():
    return [
        {"name": "фипи", "kind": "resource", "subject": str(Subject.RUSSIAN)},
        {"name": "решуегэ", "kind": "resource", "subject": str(Subject.RUSSIAN)},
        {"name": "Котова и Лискова", "kind": "resource", "subject": str(Subject.SOCIAL)},
        {"name": "Дима Даль", "kind": "teacher", "subject": str(Subject.RUSSIAN)},
        {"name": "егэхаб", "kind": "platform", "subject": str(Subject.GENERAL)},
    ]


def test_good_contextual_comment(analysis, resources):
    candidate = Candidate(
        text="Я бы начал с связи аргумента и тезиса.\nПотом сверил критерии в фипи.\nТак проще увидеть, где нужна конкретика.",
        resource="фипи",
    )
    assert validate_local(candidate, analysis, Settings(), [], resources) == []


def test_unicode_and_phrases():
    assert normalize("В СВОЁ  время!") == "в свое время"
    assert similarity("Проверяю аргумент по критериям ФИПИ.", "Проверяю аргумент по критериям фипи!") == 1
    assert similarity("Первая самостоятельная мысль", "Совсем иной взгляд на проблему") < 0.88


def test_forbidden_phrase_and_resource_repeat(analysis, resources):
    candidate = Candidate(
        text="В свое время проверка по фипи помогала.\nЛучше начать с тезиса.\nА после сверить аргументы и критерии.",
        resource="фипи",
    )
    issues = validate_local(candidate, analysis, Settings(), [], resources, "фипи")
    assert any("Запрещённое" in issue for issue in issues)
    assert any("повторяет предыдущий" in issue for issue in issues)


def test_resource_subject_and_multiple(analysis, resources):
    candidate = Candidate(
        text="Есть фипи и Котова и Лискова.\nКаждый дополнительный ресурс нужно сверить.\nСвязь аргумента и тезиса важна.",
        resource="фипи",
    )
    issues = validate_local(candidate, analysis, Settings(), [], resources)
    assert any("больше одного" in issue for issue in issues)
    assert any("предмету" in issue for issue in issues)


def test_near_duplicate(analysis, resources):
    text = "Я бы начал со связи аргумента и тезиса.\nПотом сверил критерии в фипи.\nТак проще увидеть, где нужна конкретика."
    issues = validate_local(
        Candidate(text=text, resource="фипи"),
        analysis,
        Settings(),
        [text.replace("Потом", "Затем")],
        resources,
    )
    assert any("совпадение" in issue for issue in issues)


def test_emotion_marker_allowed_but_punctuation_warned(analysis, resources):
    base = "Иногда сложно увидеть связь аргумента и тезиса.\nПомогает сверка с критериями.\nМожно начать с одного абзаца :("
    assert not any(
        "двоеточие" in x for x in validate_local(Candidate(text=base), analysis, Settings(), [], resources)
    )
    assert any(
        "двоеточие" in x
        for x in validate_local(Candidate(text=base + ":"), analysis, Settings(), [], resources)
    )


def test_teacher_school_and_fake_resource(analysis, resources):
    candidate = Candidate(
        text="Дима Даль и егэхаб.\nЗдесь нужен конкретный пример.\nДальше можно проверить формулировку по критериям.",
        resource="неизвестный",
    )
    issues = validate_local(candidate, analysis, Settings(), [], resources)
    assert any("одновременно" in issue for issue in issues)
    assert any("Поле ресурса" in issue for issue in issues)


def test_shared_resource_rows_do_not_create_false_subject_failure(analysis, resources):
    resources.append({"name": "фипи", "kind": "resource", "subject": str(Subject.SOCIAL)})
    candidate = Candidate(
        text="Я бы начал с связи аргумента и тезиса.\nПотом сверил критерии в фипи.\nТак проще увидеть, где нужна конкретика.",
        resource="фипи",
    )
    assert validate_local(candidate, analysis, Settings(), [], resources) == []
