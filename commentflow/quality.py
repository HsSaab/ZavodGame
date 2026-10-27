"""Deterministic quality checks complement, rather than replace, semantic review."""

from __future__ import annotations

import re
import unicodedata

from rapidfuzz.fuzz import ratio, token_set_ratio

from .models import Analysis, Candidate, Settings, Subject


def normalize(text: str) -> str:
    text = unicodedata.normalize("NFKC", text).casefold().replace("ё", "е")
    return " ".join(re.findall(r"[\w]+", text, re.UNICODE))


def _contains(text: str, phrase: str) -> bool:
    return bool(phrase and re.search(r"(?<!\w)" + re.escape(phrase) + r"(?!\w)", text))


def similarity(left: str, right: str) -> float:
    a, b = normalize(left), normalize(right)
    if not a or not b:
        return 0.0
    words_a, words_b = set(a.split()), set(b.split())
    jaccard = len(words_a & words_b) / max(1, len(words_a | words_b))
    return max(
        ratio(a, b) / 100,
        jaccard,
        token_set_ratio(a, b) / 100 if min(len(a), len(b)) / max(len(a), len(b)) > 0.8 else 0,
    )


def validate_local(
    candidate: Candidate,
    analysis: Analysis,
    settings: Settings,
    history: list[str],
    resources: list[dict],
    previous_resource: str = "",
) -> list[str]:
    reasons: list[str] = []
    text = candidate.text.strip()
    normalized = normalize(text)
    if not settings.min_chars <= len(text) <= settings.max_chars:
        reasons.append(f"Длина должна быть {settings.min_chars}–{settings.max_chars} символов.")
    lines = [line for line in text.splitlines() if line.strip()]
    if not settings.min_lines <= len(lines) <= settings.max_lines:
        reasons.append(f"Нужно {settings.min_lines}–{settings.max_lines} непустых строк.")
    for phrase in settings.banned:
        if _contains(normalized, normalize(phrase)):
            reasons.append(f"Запрещённое выражение «{phrase}».")
    if any(c in text for c in ("—", ":")):
        # Preserve simple emotional markers expressly permitted by the user's style.
        without_markers = re.sub(r":\(|:/|:\)", "", text)
        if "—" in without_markers or ":" in without_markers:
            reasons.append("Уберите длинное тире или двоеточие.")
    if any(unicodedata.category(c) == "Cc" and c not in "\n\r\t" for c in text):
        reasons.append("Текст содержит управляющие символы.")
    subject = str(analysis.subject)
    grouped: dict[str, list[dict]] = {}
    for resource in resources:
        name = normalize(resource.get("name", ""))
        if _contains(normalized, name):
            grouped.setdefault(name, []).append(resource)
    # A shared resource can have one database row per subject. Count its name only once,
    # choosing the relevant row instead of incorrectly treating the other row as off-topic.
    mentioned = []
    for group in grouped.values():
        relevant = [r for r in group if r.get("subject", "") in {subject, str(Subject.GENERAL), "Все", ""}]
        mentioned.append((relevant or group)[0])
    additional = [r for r in mentioned if r.get("kind", "resource") == "resource"]
    if len(additional) > 1:
        reasons.append("Упомянуто больше одного дополнительного ресурса.")
    if candidate.resource and not any(
        normalize(r["name"]) == normalize(candidate.resource) for r in additional
    ):
        reasons.append("Поле ресурса не соответствует ресурсу в тексте или базе знаний.")
    if additional and not candidate.resource:
        reasons.append("В тексте есть ресурс, но его имя не указано в структурированном результате.")
    for resource in mentioned:
        resource_subject = resource.get("subject", "")
        if resource_subject and resource_subject not in {subject, str(Subject.GENERAL), "Все"}:
            reasons.append(f"Ресурс «{resource['name']}» не соответствует выбранному предмету.")
    if any(r.get("kind") == "teacher" for r in mentioned) and any(
        r.get("kind") == "platform" for r in mentioned
    ):
        reasons.append("Нельзя одновременно упоминать преподавателя и образовательную платформу.")
    alternatives = [
        r
        for r in resources
        if r.get("kind", "resource") == "resource"
        and r.get("subject", "") in {"", subject, str(Subject.GENERAL), "Все"}
        and normalize(r["name"]) != normalize(previous_resource)
    ]
    if (
        candidate.resource
        and previous_resource
        and normalize(candidate.resource) == normalize(previous_resource)
        and alternatives
    ):
        reasons.append("Ресурс повторяет предыдущий комментарий; есть доступная альтернатива.")
    for previous in history:
        if similarity(text, previous) >= 0.88:
            reasons.append("Полное или близкое совпадение с предыдущим комментарием.")
            break
    if history:
        markers = ("))", ":(", ":/", "🥲")
        for marker in markers:
            if marker in text and marker in history[-1]:
                reasons.append("Эмоциональный маркер повторяется в соседних комментариях.")
                break
    if not analysis.sufficient_context:
        reasons.append("Для комментария недостаточно контекста.")
    if analysis.subject in {Subject.OTHER, Subject.UNKNOWN}:
        reasons.append("Материал не соответствует целевой тематике или предмет не определён.")
    if analysis.subject == Subject.RUSSIAN and re.search(r"\bобществознани\w*", normalized):
        reasons.append("В комментарии упомянут другой предмет.")
    if analysis.subject == Subject.SOCIAL and re.search(r"\bрусск\w*\s+язык\w*", normalized):
        reasons.append("В комментарии упомянут другой предмет.")
    return list(dict.fromkeys(reasons))
