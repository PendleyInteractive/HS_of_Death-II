"""Convert the HS2 Ren'Py scenes into the story file the Unreal game plays.

Usage:  python -I Tools/rpy_to_story.py [LocalSources/game] [Unreal/Content/Story/story.json]

The output holds unpublished script text. It is git-ignored and must never be
committed or pushed. Only this converter (no story text) lives in the repo.

Supported Ren'Py subset: labels, character and narrator lines, centered text,
menus (nested, with "if" conditions on options), if/elif/else blocks, simple
assignments ($ name = "text" / number / True / False), $ collect("clue"),
jump/return, play/stop sound and music. The game evaluates the conditions
against the player's history. Everything else (scene, show, with, pause, other
$ python, image, define, default) is skipped.
Labels fall through to the next label in the same file, as in Ren'Py.
"""
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SRC = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "LocalSources", "game")
DST = sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, "Unreal", "Content", "Story", "story.json")

SAY = re.compile(r'^(?:(\w+)\s+)?"((?:[^"\\]|\\.)*)"\s*(?:with\s+\w+.*)?$')
OPTION = re.compile(r'^"((?:[^"\\]|\\.)*)"(?:\s+if\s+(.+?))?\s*:\s*$')
COND = re.compile(r'^(if|elif)\s+(.+?)\s*:\s*$')
ASSIGN = re.compile(r'^\$\s*(\w+)\s*=\s*("(?:[^"\\]|\\.)*"|-?\d+|True|False)\s*$')
COLLECT = re.compile(r'^\$\s*collect\(\s*"(\w+)"\s*\)\s*$')
PLAY = re.compile(r'^play\s+(sound|music|audio)\s+"([^"]+)"')
DEFINE = re.compile(r'^define\s+(\w+)\s*=\s*Character\(\s*"([^"]*)"')


def clean(text):
    text = text.replace('\\"', '"').replace("\\n", "\n")
    return re.sub(r"\{[^{}]*\}", "", text).strip()


def asset_name(path):
    base = os.path.splitext(os.path.basename(path))[0]
    return re.sub(r"[^A-Za-z0-9_]", "_", base)


def indent_of(line):
    return len(line) - len(line.lstrip(" "))


def parse_block(lines, i, base, speakers):
    """Parse statements indented at exactly `base` starting at lines[i]. Returns (ops, next index)."""
    ops = []
    while i < len(lines):
        raw = lines[i]
        if not raw.strip() or raw.lstrip().startswith("#"):
            i += 1
            continue
        ind = indent_of(raw)
        if ind < base:
            break
        if ind > base:  # stray deeper block (e.g. python:); skip it
            i += 1
            continue
        s = raw.strip()
        i += 1
        if s == "menu:" or s.startswith("menu "):
            options = []
            child = None
            while i < len(lines):
                if not lines[i].strip() or lines[i].lstrip().startswith("#"):
                    i += 1
                    continue
                ci = indent_of(lines[i])
                if ci <= base:
                    break
                child = ci if child is None else child
                m = OPTION.match(lines[i].strip())
                if ci == child and m:
                    i += 1
                    body, i = parse_block(lines, i, next_indent(lines, i, ci), speakers)
                    option = {"text": clean(m.group(1)), "ops": body}
                    if m.group(2):
                        option["if"] = m.group(2).strip()
                    options.append(option)
                else:  # menu caption or anything else at option level
                    i += 1
            # Drop development-only exits ("Back to the main menu" -> return).
            options = [o for o in options if not (o["ops"] and o["ops"][-1]["t"] == "return" and len(o["ops"]) == 1)]
            if len(options) == 1 and len(options[0]["ops"]) == 1 and options[0]["ops"][0]["t"] == "jump":
                ops.append(options[0]["ops"][0])
            elif options:
                ops.append({"t": "menu", "options": options})
            continue
        m = COND.match(s)
        if m and m.group(1) == "if":
            branches = []
            body, i = parse_block(lines, i, next_indent(lines, i, base), speakers)
            branches.append({"if": m.group(2), "ops": body})
            # elif / else at the same indent continue the chain.
            while i < len(lines):
                j = i
                while j < len(lines) and (not lines[j].strip() or lines[j].lstrip().startswith("#")):
                    j += 1
                if j >= len(lines) or indent_of(lines[j]) != base:
                    break
                t = lines[j].strip()
                e = COND.match(t)
                if e and e.group(1) == "elif":
                    body, i = parse_block(lines, j + 1, next_indent(lines, j + 1, base), speakers)
                    branches.append({"if": e.group(2), "ops": body})
                elif t == "else:":
                    body, i = parse_block(lines, j + 1, next_indent(lines, j + 1, base), speakers)
                    branches.append({"if": "", "ops": body})
                    break
                else:
                    break
            ops.append({"t": "if", "branches": branches})
            continue
        m = ASSIGN.match(s)
        if m:
            value = m.group(2)
            ops.append({"t": "set", "name": m.group(1), "value": value[1:-1] if value.startswith('"') else value})
            continue
        m = COLLECT.match(s)
        if m:
            ops.append({"t": "collect", "name": m.group(1)})
            continue
        if s.startswith(("label ", "scene", "show ", "hide ", "with ", "pause", "window", "$", "image ", "default ", "init", "python", "call ", "voice ")):
            if s.startswith("pause"):
                ops.append({"t": "pause"})
            continue
        if s.startswith("jump "):
            ops.append({"t": "jump", "to": s.split()[1]})
            continue
        if s == "return":
            ops.append({"t": "return"})
            continue
        if s.startswith("stop "):
            ops.append({"t": "stop", "channel": s.split()[1]})
            continue
        m = PLAY.match(s)
        if m:
            ops.append({"t": "music" if m.group(1) == "music" else "sound", "name": asset_name(m.group(2))})
            continue
        m = SAY.match(s)
        if m:
            who, text = m.group(1), clean(m.group(2))
            if text.startswith("END OF SCENE"):
                continue
            if who == "centered":
                ops.append({"t": "center", "text": text})
            elif who in (None, "narrator"):
                ops.append({"t": "say", "who": "", "text": text})
            elif who in speakers:
                ops.append({"t": "say", "who": speakers[who], "text": text})
            continue
    return ops, i


def next_indent(lines, i, parent):
    while i < len(lines) and (not lines[i].strip() or lines[i].lstrip().startswith("#")):
        i += 1
    return indent_of(lines[i]) if i < len(lines) and indent_of(lines[i]) > parent else parent + 4


def main():
    files = sorted(f for f in os.listdir(SRC) if f.endswith(".rpy"))
    speakers = {}
    for f in files:
        for line in open(os.path.join(SRC, f), encoding="utf-8"):
            m = DEFINE.match(line.strip())
            if m:
                speakers[m.group(1)] = m.group(2)
    scenes = {}
    for f in files:
        lines = open(os.path.join(SRC, f), encoding="utf-8").read().splitlines()
        order = []
        i = 0
        while i < len(lines):
            m = re.match(r"^label\s+(\w+)\s*:", lines[i])
            if m:
                name = m.group(1)
                body, i = parse_block(lines, i + 1, next_indent(lines, i + 1, 0), speakers)
                scenes[name] = body
                order.append(name)
            else:
                i += 1
        # Ren'Py falls through from one label into the next in the same file.
        for a, b in zip(order, order[1:]):
            if not scenes[a] or scenes[a][-1]["t"] not in ("jump", "return"):
                scenes[a].append({"t": "jump", "to": b})
    os.makedirs(os.path.dirname(DST), exist_ok=True)
    with open(DST, "w", encoding="utf-8") as out:
        json.dump({"speakers": speakers, "scenes": scenes}, out, ensure_ascii=False, indent=1)
    lines = sum(1 for s in scenes.values() for _ in walk(s))
    print("wrote %s: %d scenes, %d ops" % (DST, len(scenes), lines))


def walk(ops):
    for op in ops:
        yield op
        for o in op.get("options", []):
            yield from walk(o["ops"])


if __name__ == "__main__":
    main()
