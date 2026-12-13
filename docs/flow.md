# How PSMD is documented and built

**Power Switch and Measurement Device (PSMD)**

> **Owner:** the explanation of the flow, end to end. It owns no rule: if this
> document and a linked one disagree, the linked one wins.
> **Read when needed:** when starting work, and when unsure where a fact, a
> decision or a test belongs.

## 1. The chain

The manual describes what the user experiences. The specification derives the
implementation from it. What cannot be derived becomes a question; a decided
question becomes a record and is applied back. The plan orders the work, and
tests prove it.

```
manual.md          what the user sees and does
    |
    v  derived
specification.md   implementation, requirements, architecture
    |
    +--> questions.md     unknown values, open questions, gaps
    |        |
    |        v  decided
    |    decisions/       why a question was answered this way
    |        |
    |        v  applied back
    +--- manual.md + specification.md
    |
project.md         phases and increments, with exit criteria
    |
    v
tests              host test, Unity on target, manual plan
```

Nothing is invented: an unknown value stays a placeholder in the manual and an
entry in [`questions.md`](questions.md). A behavior the manual states and the
specification cannot hold yet is a gap (`GAP-NN`), not a guess.

## 2. One owner per fact

| Fact | Owner |
|---|---|
| What the user experiences | [`manual.md`](manual.md) |
| Implementation, requirements, architecture, data model | [`specification.md`](specification.md) |
| Unknown values, open questions, gaps | [`questions.md`](questions.md) |
| Why a question was answered as it was | [`decisions/`](decisions/README.md) |
| Order, phases, increments, exit criteria | [`project.md`](project.md) |
| Terms and their approved names | [`glossary.md`](glossary.md) |
| Connectors, electrical safety, environment, technical data | [`hardware.md`](hardware.md) |
| Proof that a requirement holds | [`specification.md`](specification.md) §10 and [`../test/manual/`](../test/manual/README.md) |

## 3. Moving a fact through the chain

A worked example, the `Long Press` in `PAIRING`:

1. The manual states that the gesture exists and what the user expects
   ([`manual.md`](manual.md) §6.1).
2. The specification derives the transition and adds the implementation
   ([`specification.md`](specification.md) §4–5).
3. What the firmware or the Matter specification does not settle becomes a
   question: `TBD-C6` and `TBD-C21` in [`questions.md`](questions.md).
4. The answers become records in [`decisions/`](decisions/README.md); the
   records are applied to the manual and the specification in the same change.
5. The increment that implements it names the test that proves it
   ([`project.md`](project.md) §4), and the manual test plan records the run.

If the manual changes, the specification changes. If the implementation
contradicts a record, the contradiction is recorded in
[`questions.md`](questions.md), not resolved silently in the code.

## 4. Deciding a question

A question gets its own record when it is expensive or unsafe to reverse, was
chosen against a real alternative, or fixes user-visible behavior. Otherwise the
answer is a value in the document it governs, and the ID stays as a reference.
The full rule, the record fields and the `Supersedes` / `Superseded by`
convention are in [`decisions/README.md`](decisions/README.md).

A decided record is never edited or deleted. A changed decision is a new record
that supersedes it; both point at each other, so the old reasoning survives.

## 5. Proving a requirement

Tests are chosen by the lowest layer that can see the behavior:

| Layer | Covers | Runs |
|---|---|---|
| Host test | Policy and pure logic, IDF calls faked | Per commit, locally |
| Unity on target | Drivers, pins, API calls | Before the manual plans |
| Manual plan | Matter, Home Assistant, BLE, power loss, timing by eye | Per increment |

A requirement's `Test` cell names the plan that proves it; the plan's `REQ`
column names what each case proves. An increment moves from `planned` to
`implemented` when the code is in place, and to `verified` when every
requirement it covers has a passing case with a run date. A host test alone does
not verify behavior that needs Home Assistant. The rule and the current state
are in [`project.md`](project.md) §4; the layer rule is in
[`specification.md`](specification.md) §10.

## 6. What the machine checks

`python3 scripts/check_docs.py` checks links, section references, IDs, the
language rule, the decision index, supersession and that every requirement has a
test. The host tests are run locally per commit; there is no CI. What it cannot
check is whether a requirement is the right one, whether a manual case is
meaningful, or whether a decision still matches the product.

## 7. What we deliberately do not do

- No dates in the plan and no separate status document: status is derived.
- No CI: the document check and the host tests are run locally before a change
  is merged.
- No migration of old records and no coverage chase.
- No process document for its own sake; this is the only one.
- No unit test for what only Home Assistant can see, and no manual test for
  what a host test can prove.
