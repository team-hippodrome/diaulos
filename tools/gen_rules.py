#!/usr/bin/env python3
"""Writes the tables of the battle rules from src/port/rules/rules.json:
  src/port/generated/rule_ids.h      the rules and their options, as enums (for the rule functions, C)
  src/port/generated/rule_table.inc  the same with their texts and rule sets (for rules.cpp)
  translation/rules.csv              a row for every text the launcher shows, with its translations. They are found by
                                     the English text, so a text changed in rules.json starts again with empty cells
                                     (the launcher shows the English for these; git has the old ones).

Usage: python3 tools/gen_rules.py            write them
       python3 tools/gen_rules.py --check    fail if they are not what rules.json gives

rules.json is made to be edited by hand (Stadion's design). "rule_sets" are the templates the launcher offers, in its
order; the first is this game itself. "rules" is every rule they disagree on, in the launcher's order, each with
  "id"        its name in the settings and in PORT_RULES: don't change it once it is released
  "category", "title", "question"  what the launcher shows: its group, its name and, below the name, what it decides
  "options"   the answers. "sets" lists the rule sets that have it: each rule set has exactly one option of every rule.
              To give a rule set another answer, move its id to that option's "sets" and run this tool.
A new option needs code too: a function in src/port/rules acts on it (port_rules.h says how; tools/check_rules.py finds
the options nothing acts on)."""
import csv
import io
import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/port/rules/rules.json"
IDS = ROOT / "src/port/generated/rule_ids.h"
TABLE = ROOT / "src/port/generated/rule_table.inc"
TEXTS = ROOT / "translation/rules.csv"
LANGUAGES = ["es", "jp", "pt", "de", "ko", "fr", "it"]
CONTEXT = "rule"  # the context column (launcher_text.h's TrC), so a rule's text never meets the launcher's own
OWN = "stadium2"  # this game: its options are what the code does by itself


def constant(text):
    return re.sub(r"[^A-Z0-9]+", "_", text.upper()).strip("_")


def string(text):
    return json.dumps(text, ensure_ascii=False)


def load():
    data = json.loads(SOURCE.read_text(encoding="utf-8"))
    sets = [s["id"] for s in data["rule_sets"]]
    errors, names = [], set()
    if sets[0] != OWN or len(sets) != len(set(sets)):
        errors.append(f"rule_sets: {OWN} comes first, and each is there once")
    for rule in data["rules"]:
        name = rule["id"]
        if constant(name) in names:
            errors.append(f"{name}: there twice")
        names.add(constant(name))
        for s in sets:
            count = sum(o["sets"].count(s) for o in rule["options"])
            if count != 1:
                errors.append(f"{name}: {s} is in {count} options, not in one")
        for s in {s for o in rule["options"] for s in o["sets"]} - set(sets):
            errors.append(f"{name}: there is no rule set {s}")
        keys = [o["id"] for o in rule["options"]]
        if len(keys) != len(set(keys)) or any(not re.fullmatch(r"[a-z0-9_]+", k) for k in keys):
            errors.append(f"{name}: option ids are unique, in lower case")
    if errors:
        sys.exit("rules.json:\n" + "\n".join(errors))
    return data


def ids(data):
    out = ["// Written by tools/gen_rules.py from src/port/rules/rules.json. Do not edit.",
           "#ifndef PORT_RULE_IDS_H", "#define PORT_RULE_IDS_H", "", "enum {"]
    out += [f"    RULE_{constant(r['id'])}," for r in data["rules"]]
    out += ["    RULE_COUNT", "};", ""]
    for rule in data["rules"]:
        keys = [f"RULE_{constant(rule['id'])}__{constant(o['id'])} = {i}" for i, o in enumerate(rule["options"])]
        out.append("enum { " + ", ".join(keys) + " };")
    return "\n".join(out + ["", "#endif", ""])


def table(data):
    sets = [s["id"] for s in data["rule_sets"]]
    out = ["// Written by tools/gen_rules.py from src/port/rules/rules.json. Do not edit.",
           "const RuleSet kRuleSets[] = {"]
    out += [f"    {{ {string(s['id'])}, {string(s['name'])}, {string(s['about'])} }}," for s in data["rule_sets"]]
    out += ["};", "const RuleOption kRuleOptions[] = { // id, rule sets (bits), label, detail"]
    for rule in data["rules"]:
        for o in rule["options"]:
            bits = sum(1 << sets.index(s) for s in o["sets"])
            out.append(f"    {{ {string(o['id'])}, 0x{bits:X}, {string(o['label'])}, {string(o['detail'])} }},")
    out += ["};", "const Rule kRules[] = { // id, category, title, question, options (first, count)"]
    first = 0
    for rule in data["rules"]:
        out.append(f"    {{ {string(rule['id'])}, {string(rule['category'])}, {string(rule['title'])}, {string(rule['question'])}, {first}, {len(rule['options'])} }},")
        first += len(rule["options"])
    return "\n".join(out + ["};", ""])


def texts(data):
    """rules.csv: the texts the launcher shows, each once, with the translations the file has"""
    where = {}  # text -> what it is, for the translator
    for s in data["rule_sets"]:
        where.setdefault(s["name"], "A rule set (a button)")
        where.setdefault(s["about"], "What that rule set is")
    for rule in data["rules"]:
        where.setdefault(rule["category"], "A group of rules")
        where.setdefault(rule["title"], f"Title of {rule['id']}")
        where.setdefault(rule["question"], "Below that title: what the answers are to")
        for option in rule["options"]:
            where.setdefault(option["label"], f"Answer to: {rule['question']}")
            where.setdefault(option["detail"], "What that answer means")
    known = {}
    if TEXTS.exists():
        with open(TEXTS, encoding="utf-8", newline="") as f:
            known = {row["en"]: row for row in csv.DictReader(f)}
    out = io.StringIO()
    rows = csv.writer(out, lineterminator="\n")
    rows.writerow(["context", "en", *LANGUAGES, "note"])
    for text, note in where.items():
        rows.writerow([CONTEXT, text, *(known.get(text, {}).get(language, "") for language in LANGUAGES), note])
    return out.getvalue()


def main():
    data = load()
    stale = []
    for path, text in ((IDS, ids(data)), (TABLE, table(data)), (TEXTS, texts(data))):
        if "--check" not in sys.argv[1:]:
            path.write_text(text, encoding="utf-8")
        elif not path.exists() or path.read_text(encoding="utf-8") != text:
            stale.append(str(path.relative_to(ROOT)))
    if stale:
        sys.exit("out of date, run tools/gen_rules.py: " + ", ".join(stale))
    print(f"OK: {len(data['rules'])} rules")


if __name__ == "__main__":
    main()
