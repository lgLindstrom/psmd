# Project instructions – PSMD documentation

This repository contains the user manual for **PSMD (Power Switch and
Measurement Device)**, a Matter-enabled smart plug that switches and measures
connected equipment, and the firmware source for it: C/C++ for ESP32 built on
ESP-IDF 6.1 and ESP-Matter, at the repository root (`main/`, `components/`).

## Layout

The inventory of documents (what each one covers) is in `docs/README.md` § Topic
map and its table. It has a single owner there; do not repeat it here. What an
agent needs on top of it:

- `docs/manual.md` is the primary deliverable and the only Swedish document. It
  owns the behavior: it describes what the product does from the user's point of
  view. `docs/specification.md` and `docs/glossary.md` are derived from it – the
  specification adds implementation, requirements, architecture, data model and
  the Matter integration; the glossary adds the terms. Behavior the manual has
  and the specification lacks is a gap: record it in `docs/questions.md`, do not
  invent it in the specification.
- `docs/project.md` owns what is done when: phases, order, dependencies and exit
  criteria. `docs/questions.md` owns the IDs of open questions and gaps;
  `docs/decisions/` holds one record per decision that needs its reasoning, and
  [`docs/flow.md`](docs/flow.md) explains the flow end to end.
- `docs/hardware.md` owns what the firmware specification does not: connectors,
  electrical safety, environment and technical data. Those questions stay there
  and in `docs/questions.md`; they are not written into the specification.
- `docs/lookup/matter-1.6/` is read-only. Do not edit the PDFs, `text/`, or
  `extract_text.py`; search `text/*.txt` with grep rather than reading whole
  files (they are large). The `matter-lookup` subagent does this for you.
- `docs/lookup/esp-idf.md`: where the installed ESP-IDF 6.1 and ESP-Matter
  documentation lives. It is never copied into this repository. Builds and
  flashing go through the `esp-idf` MCP, which activates the EIM installation
  that `eim select` points at; do not source `activate_idf_v*.sh` or wrap
  commands in `eim run` (both print to stdout).
- `.opencode/agents/` holds the subagents. `matter-lookup` is read-only and
  answers Matter questions with file and line references.

## Reading budget

Load only what the task needs. The internal docs total ~60 kB and are in
English; the Matter text extracts total ~5 MB (≈1.3 M tokens); the PDFs (33 MB)
are binary and are never worth reading. Reading the wrong file costs orders of
magnitude more than reading too few.

| Task | Always read | Read on demand | Do not read |
| --- | --- | --- | --- |
| Manual text | `docs/manual.md` | `specification.md` §3–9, `questions.md` (unknown values), `grep` on the term in `glossary.md` | Matter extracts |
| Specification (all) | `docs/specification.md` | `questions.md`, `decisions/` | `manual.md`, Matter extracts |
| Architecture / Matter | `specification.md` §2, §11–15, `docs/lookup/matter-1.6/INDEX.md` | targeted `grep` in `text/*.txt` | whole `text/*.txt`, PDFs, `manual.md` |
| ESP-IDF / ESP-Matter API | `docs/lookup/esp-idf.md` | targeted `grep` in `$IDF_PATH/docs/en/` or in `managed_components/espressif__esp_matter/` | whole doc trees, `$IDF_PATH` in a codegraph index (734 MB) |
| Firmware / C code | the `main/`, `components/` and `test/` files the task touches | `specification.md` §3–9 and §14 (behavior, build), the ESP-IDF project standard in `README.md`, the `esp-idf` skill | `manual.md`, Matter extracts |
| Requirements | `specification.md` §10 | `questions.md` | Matter extracts, `manual.md` |
| Decision / open question | `questions.md` (open), `decisions/` (decided); grep on the ID or topic | the document the question concerns | everything else |
| Gap (what is missing) | `questions.md` (gaps) | `specification.md` §2, §11–15 (where the gap gets filled in) | `manual.md`, Matter extracts |
| Plan, order, next phase | `docs/project.md` | `questions.md` for the ID of a work item | `manual.md`, Matter extracts |
| Connector, electrical safety, environment, technical data | `docs/hardware.md` | `questions.md` for the IDs, `manual.md` §3, §8, §12 | `specification.md`, Matter extracts |
| Index / structure | `docs/README.md` | – | everything else |
| How the work flows, where a fact belongs, how tests are layered | `docs/flow.md` | – | everything else |
| Terminology | only the matching `grep` hits in `glossary.md` | – | `glossary.md` in full |
| Branch / commit | `docs/README.md` §Workflow | – | everything else |
| Unfamiliar task | `docs/README.md` §Topic map, then the document it points to | – | Matter extracts, PDFs |

Rules:

- Never read `docs/lookup/matter-1.6/text/*.txt` in full. Start at
  `INDEX.md`, then `grep -n` with `-A`/`-B` context and `read` only those line
  ranges (`offset`/`limit`).
- Never read the Matter PDFs; the text extracts exist and the binaries are not
  readable anyway.
- Read sections, not files: `grep -n '^##' file.md` first, then `read` with
  `offset`/`limit`.
- Grep `questions.md` and `glossary.md` for the specific ID or term instead of
  loading the whole file.
- Every document has an **Owner** / **Read when needed** block (around lines
  9–17), except `docs/README.md`, `matter-1.6/INDEX.md` and the records in
  `docs/decisions/`; the directory index carries it for its records. That block
  is enough to decide whether the file is needed.
- `docs/README.md` §Topic map is the human view (keyword → document); where it
  disagrees with the table above, the table above wins.

## Writing conventions

- Write documentation in **English**, except `docs/manual.md`, which is written
  in Swedish. The Swedish column in `docs/glossary.md` is the wording the manual
  is written from; it is the one place where Swedish belongs outside the manual.
- Software terms are always English, so that a term can be used unchanged as an
  identifier in C, in the specification and in the manual.
  `docs/glossary.md` is the source of truth: use the approved names
  `Operation Mode LED` and `Output State LED`, not `LED1`/`LED2`.
- Use **Conventional Commits** and the simple GitHub Flow described in
  `docs/README.md` §Workflow: short-lived branches from `main`, a pull request
  when someone else is involved, otherwise a direct merge into `main`, then
  delete the branch.
- Firmware code logs with the ESP-IDF macros and sets a per-module `TAG` that
  always starts with `psmd_` (`README.md` §Logging), and documents its API in
  the headers rather than in the `.c` files (`README.md` §Code documentation).
- Keep the manual's numbered section structure (`## 1.`, `### 4.4`, …) intact
  when editing; do not renumber sections without updating cross-references.
- Placeholders look like `[text]`. Do **not** invent values to fill them. If a
  fact is unknown or undecided, leave the placeholder and add or update an entry
  in `docs/questions.md` with a source ID.
- `docs/manual.md` is a user manual for the intended end product and contains
  **no references to the project**: no links or pointers to `questions.md`,
  `decisions/`, `glossary.md`, `specification.md`, `docs/…`,
  `TBD-*`/`GAP-*`/`K*` IDs, and no
  cross-references to other manual sections. The placeholder stays in
  `docs/manual.md`; the unknown is still recorded separately in
  `docs/questions.md` with a source ID (not linked from the manual).
  `docs/glossary.md` stays the source of truth for term names and
  `docs/specification.md` stays derived from `docs/manual.md`.
## Working method

Why and how, end to end: `docs/flow.md`. The rules it points to are normative.

Changing behavior:

1. `docs/manual.md` first. Unknown values stay as `[text]`; add or update the
   `TBD` entry in `docs/questions.md` in the same change.
2. Then `docs/specification.md` §3–10 (the `Manual` column), §10 (requirement
   and acceptance criterion), and `docs/glossary.md` if a term changes.
3. If the manual states something the specification cannot hold yet, add or
   update a `GAP`. Do not invent.
4. Add or update the test at the lowest layer that can see the behavior: pure
   logic → a host test in `components/<module>/test/host/`; driver or pin →
   Unity under `test/`; Matter, Home Assistant, BLE, power loss or timing by eye
   → a case in `test/manual/`. Name the plan or host test in the requirement's
   `Test` cell.
5. Set the increment row in `docs/project.md` §4 to `implemented` until its
   cases have run, then `verified` with the run date and pass/not-run.

Deciding a question:

- An own record only under the threshold in `docs/decisions/README.md`;
  otherwise the value goes into the owning document with the ID as a reference.
- An own record keeps the ID and carries Question, Decision, Why, Source and
  Date; remove it from `docs/questions.md`, add the index row and apply the
  decision to the affected documents in the same change.
- A changed decision is a new ID with `Supersedes:` / `Superseded by:` on both.
  Never edit or delete a decided record.

When code or a test contradicts a decision:

- The record does not silently win, and the code is not changed to match a stale
  record. Add the contradiction to `docs/questions.md` with the record's ID, then
  decide: clarification → edit the record; changed decision → new ID + supersede.

Before you finish:

- Update the increment row or the `GAP` row. Status is derived from
  `docs/questions.md`, `docs/decisions/`, the increment rows and the
  requirements table in `docs/specification.md` §10 – never a separate snapshot.
- Run `python3 scripts/check_docs.py`.

## Verification

- Firmware: build via the `esp-idf` MCP (`build_project`) before claiming
  completion; flash only when asked.
- Documentation: `python3 scripts/check_docs.py` must pass. It checks relative
  links, section references, IDs, the decision index, supersession, the manual's
  purity, the language rule and that every requirement names a test.
- Host tests: `for t in components/*/test/host/run.sh; do sh "$t"; done` must
  pass. There is no CI, so these two checks are the only automatic ones and they
  are run locally before a change is merged.
- Keep diffs focused; this is prose, so avoid unrelated rewording.
