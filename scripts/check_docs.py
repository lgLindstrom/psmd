#!/usr/bin/env python3
"""Checks the steering documents: links, section references, decision IDs, language.

Run from anywhere: python3 scripts/check_docs.py
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DECISIONS = "docs/decisions"
QUESTIONS = "docs/questions.md"
MANUAL = "docs/manual.md"
SPEC = "docs/specification.md"
# The manual is Swedish, and the glossary keeps the Swedish term column that the
# manual is written from. Every other document is English.
SWEDISH_OK = {"docs/manual.md", "docs/glossary.md"}
SWEDISH = re.compile(r"[åäöÅÄÖ]")

# "Core §9.2" and the like point into the Matter and Espressif documents.
EXTERNAL_HEADING = re.compile(
    r"(Core|Matter|ESP-IDF|ESP-Matter|Device Library|Application Cluster"
    r"|Standard Namespaces)\s*$"
)

# Generated and third-party trees are not steering documents: ESP-IDF build
# output and downloaded components bring their own READMEs.
SKIP_DIRS = {".codegraph", ".git", "build", "managed_components"}
MD_FILES = sorted(
    p for p in ROOT.rglob("*.md") if not SKIP_DIRS.intersection(p.relative_to(ROOT).parts)
)
ID = re.compile(r"\b(K[1-9]|GAP-\d{2}|TBD-(?:C)?\d{1,3})\b")
LINK = re.compile(r"\]\(([^)\s]+)\)")
CODE_PATH = re.compile(r"`([\w./-]+\.md)`")
NUM = re.compile(r"§\s*(\d+(?:\.\d+)*)(?:\s*[–—-]\s*(\d+(?:\.\d+)*))?")
REQ = re.compile(r"\bREQ-[A-Z]+-\d{3}\b")
ROW = re.compile(r"^\|\s*(TBD-(?:C)?\d+)\s*\|", re.M)
SUPERSEDED = re.compile(r"\*\*Superseded by:\*\*\s*(TBD-(?:C)?\d+)")
SUPERSEDES = re.compile(r"\*\*Supersedes:\*\*\s*(TBD-(?:C)?\d+)")

errors = []


def rel(path):
    return path.relative_to(ROOT).as_posix()


def lines(path):
    return path.read_text(encoding="utf-8").splitlines()


def headings(path):
    """Numbered and named headings in a Markdown file."""
    numbers, names = set(), set()
    for line in lines(path):
        match = re.match(r"#{2,4}\s+(.+)$", line)
        if not match:
            continue
        title = re.sub(r"[`*]", "", match.group(1)).strip()
        number = re.match(r"(\d+(?:\.\d+)*)\.?\s", title + " ")
        if number:
            numbers.add(number.group(1))
        names.add(title.lower())
    return numbers, names


def resolve(source, target):
    """A Markdown path, tried relative to the repo root and to the file itself."""
    for candidate in (ROOT / target, source.parent / target):
        if candidate.exists():
            return candidate
    by_name = [
        p
        for p in ROOT.rglob(Path(target).name)
        if not SKIP_DIRS.intersection(p.relative_to(ROOT).parts)
    ]
    return by_name[0] if len(by_name) == 1 else None


def check_links(path):
    for number, line in enumerate(lines(path), 1):
        for target in LINK.findall(line):
            if target.startswith(("http://", "https://", "mailto:", "#")):
                continue
            bare = target.split("#")[0]
            if bare and not (path.parent / bare).exists():
                errors.append(f"{rel(path)}:{number}: broken link {target}")
        for target in CODE_PATH.findall(line):
            if not resolve(path, target):
                errors.append(f"{rel(path)}:{number}: does not exist: {target}")


def check_sections(path):
    """Every "§N" is checked against the named document, or against this one."""
    text = path.read_text(encoding="utf-8")
    own_numbers, _ = headings(path)
    for match in re.finditer(r"(?<![\w.])§\s*([^§\n]{1,60})", text):
        # The document a section reference belongs to is the one named last
        # before it, e.g. "`specification.md` – behavior (§3–9)".
        before = " ".join(text[: match.start()].splitlines()[-2:])
        if EXTERNAL_HEADING.search(before):
            continue
        named = re.findall(r"[\w./-]+\.md", before)
        if named:
            target = resolve(path, named[-1])
            if target is None:
                continue  # an unresolvable path is reported by the link check
        elif own_numbers:
            target = path
        else:
            line = text.count("\n", 0, match.start()) + 1
            errors.append(
                f"{rel(path)}:{line}: §{match.group(1).strip()} names no document"
            )
            continue
        verify_sections(path, target, "§" + match.group(1), match.start(), text)


def verify_sections(source, target, fragment, offset, text):
    line = text.count("\n", 0, offset) + 1
    numbers, names = headings(target)
    for number, last in NUM.findall(fragment):
        for value in {number, last} - {""}:
            if value not in numbers:
                errors.append(
                    f"{rel(source)}:{line}: §{value} is not a heading"
                    f" in {rel(target)}"
                )
    for candidate in re.findall(r"§\s*([^\W\d_][\w&/ -]*)", NUM.sub("", fragment)):
        words = candidate.strip(" .,;:").split()
        # "§Topic map, then ..." – try the longest heading-like prefix.
        matched = False
        for length in range(len(words), 0, -1):
            phrase = " ".join(words[:length]).lower()
            if any(phrase in heading for heading in names):
                matched = True
                break
        if not matched:
            errors.append(
                f"{rel(source)}:{line}: §{candidate.strip()} is not a heading"
                f" in {rel(target)}"
            )


def defined_ids():
    """Every ID defined by the open questions or by a decision record."""
    paths = [ROOT / QUESTIONS, *(ROOT / DECISIONS).glob("*.md")]
    found = set()
    for path in paths:
        found |= set(ID.findall(path.read_text(encoding="utf-8")))
    return found


def check_ids(path):
    defined = defined_ids()
    for number, line in enumerate(lines(path), 1):
        for found in ID.findall(line):
            if found not in defined:
                errors.append(
                    f"{rel(path)}:{number}: {found} is not defined in"
                    f" {QUESTIONS} or {DECISIONS}/"
                )


def check_language(path):
    if rel(path) in SWEDISH_OK:
        return
    # shortcut: only Swedish letters are detected, not Swedish words spelled
    # without them; upgrade to a word list if that starts to matter.
    for number, line in enumerate(lines(path), 1):
        if SWEDISH.search(line):
            errors.append(f"{rel(path)}:{number}: Swedish text outside manual.md")


def decision_ids():
    """IDs of the records in docs/decisions/, one per file."""
    return {
        match.group(1)
        for path in (ROOT / DECISIONS).glob("TBD-*.md")
        if (match := re.match(r"(TBD-(?:C)?\d+)", path.name))
    }


def check_id_status():
    """An ID is open in questions.md or decided in decisions/, never both."""
    text = (ROOT / QUESTIONS).read_text(encoding="utf-8")
    opened = set(ROW.findall(text.split("## Decided questions")[0]))
    for found in sorted(opened & decision_ids()):
        errors.append(f"{QUESTIONS}: {found} is both open and decided")


def check_decisions_index():
    """Every record is in the index, and every index row has a record."""
    index = (ROOT / DECISIONS / "README.md").read_text(encoding="utf-8")
    rows = set(ROW.findall(index))
    records = decision_ids()
    for found in sorted(records - rows):
        errors.append(f"{DECISIONS}/README.md: {found} has no index row")
    for found in sorted(rows - records):
        errors.append(f"{DECISIONS}/README.md: {found} has no record")


def check_supersede():
    """Superseded by / Supersedes point at existing records, both ways."""
    records = {}
    for path in (ROOT / DECISIONS).glob("TBD-*.md"):
        match = re.match(r"(TBD-(?:C)?\d+)", path.name)
        if not match:
            continue
        text = path.read_text(encoding="utf-8")
        records[match.group(1)] = (
            SUPERSEDED.search(text),
            SUPERSEDES.search(text),
        )
    for found, (old, new) in records.items():
        if old and old.group(1) not in records:
            errors.append(f"{DECISIONS}/{found}: {old.group(1)} has no record")
        if old and old.group(1) in records:
            target = records[old.group(1)][1]
            if target is None or target.group(1) != found:
                errors.append(f"{DECISIONS}/{found}: {old.group(1)} does not supersede it")
        if new and new.group(1) not in records:
            errors.append(f"{DECISIONS}/{found}: {new.group(1)} has no record")
        if new and new.group(1) in records:
            target = records[new.group(1)][0]
            if target is None or target.group(1) != found:
                errors.append(f"{DECISIONS}/{found}: {new.group(1)} does not name it")


def check_manual():
    """manual.md is user-facing: no project IDs and no links into the documents."""
    path = ROOT / MANUAL
    for number, line in enumerate(lines(path), 1):
        for found in ID.findall(line):
            errors.append(f"{rel(path)}:{number}: {found} is a project ID in the manual")
        for target in LINK.findall(line):
            if target.endswith(".md") or target.startswith("docs/"):
                errors.append(f"{rel(path)}:{number}: link to {target} in the manual")


def requirements():
    """REQ IDs and their rows, from specification.md §10."""
    text = (ROOT / SPEC).read_text(encoding="utf-8")
    section = text.split("## 10. Requirements and acceptance criteria")[1]
    section = section.split("### Test strategy")[0]
    found = {}
    for line in section.splitlines():
        match = re.match(r"\|\s*(REQ-[A-Z]+-\d{3})\s*\|", line)
        if match:
            found[match.group(1)] = [
                cell.strip() for cell in line.strip().strip("|").split("|")
            ]
    return found


def check_requirements():
    """Every requirement names a test, and every REQ ID exists in §10."""
    found = requirements()
    for req, cells in found.items():
        test = cells[6] if len(cells) > 6 else ""
        if test in ("", "[ ]"):
            errors.append(f"{SPEC}: {req} names no test")
    for path in MD_FILES:
        for number, line in enumerate(lines(path), 1):
            for req in REQ.findall(line):
                if req not in found:
                    errors.append(f"{rel(path)}:{number}: {req} is not in §10")


def main():
    for document in MD_FILES:
        check_links(document)
        check_sections(document)
        check_ids(document)
        check_language(document)

    check_id_status()
    check_decisions_index()
    check_supersede()
    check_manual()
    check_requirements()

    if errors:
        print("\n".join(errors))
        print(f"\n{len(errors)} problem(s)")
        return 1

    print(f"{len(MD_FILES)} documents checked")
    return 0


if __name__ == "__main__":
    sys.exit(main())
