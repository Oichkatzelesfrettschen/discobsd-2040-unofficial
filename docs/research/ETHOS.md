# The GizmoBSD ethos: how the port is written and how it is decided

## Purpose and scope

This guide states the working practice of the RP2040 port as the 50 pull
requests merged from #933 through #987 show it, read at main dacfcd157. A rule
appears when at least two of those pull requests show it or when AGENTS.md
states it. The numbers after a rule name examples, not every occurrence.

| Subject | Owner |
| --- | --- |
| Binding project rules | AGENTS.md |
| C formatting, types, memory, hardware and size rules | STYLE-GUIDE.md |
| Gate commands and claims | sys/arch/rp2040/doc/TESTING.md |
| Panic codes | sys/arch/rp2040/doc/PANICS.md |
| Decisions, review and evidence as practiced | this guide |

AGENTS.md prevails where this guide differs from it. STYLE-GUIDE.md is a
proposal, and its rule identifiers (F, C, T, M, H, V) are cited here instead of
being repeated.

## What the system optimizes

The machine has 264 KB of SRAM, a 128 KB kernel flash region and one 192 KB
process window. Kernel text and kernel RAM are both the tightest budgets, by
owner decision D21, so a saving in one does not pay freely for the other.
STYLE-GUIDE.md section 1 ranks correctness, security, ABI and durable storage
above every size account.

- Report the flash headroom of each affected kernel after a kernel change (#967,
  #970, #972).
- Compare a size with its baseline, and name the kernel configuration or the
  artifact that produced it (#940, #943, #970).
- Report data and bss beside text, because a text figure does not bound resident
  memory (#940, #943).
- Keep a diagnostic feature out of production configurations, and show that the
  static build is unchanged (#935, #938, #946).

POSIX conformance arrives through small backports with a measured cost. The
precedent is netbsd-11-micro-backports.md, which names each donor commit, the
mechanism adopted and the change in text and process window. The 50 pull
requests do not add a libc backport, so this paragraph records a direction
rather than a rule they demonstrate.

## How a change is decided

The order is observation, governing rule, hypothesis, falsifier, prediction,
measurement. AGENTS.md requires that record before an edit to a kernel or driver
change that rests on board behavior.

- Start from an observation that names the failing gate, run or input (#953,
  #957, #963).
- Name the specification, invariant or source symbol that governs the behavior
  (#942, #947, #969).
- State the mechanism that joins the cause to the symptom before the fix (#942,
  #948, #972).
- Record the falsifier, the deciding capture and the predicted gate movement
  before editing (AGENTS.md).
- Investigate a deviation from the prediction instead of rewriting the
  prediction (AGENTS.md).
- Locate a regression by bisection or by its introducing pull request, and name
  it (#942, #944, #945, #953).
- Keep a refuted alternative or report on record with the result that refuted it
  (#943, #961, #972, #974).
- Withdraw a mechanism whose assumption is refuted or unverified, and state what
  would bring it back (#967; #980 withdraws board execution and leaves the
  restoring condition unstated).
- Mark an unmeasured hardware fact as unmeasured wherever a design depends on it
  (#961, #967).
- Keep a hardware action closed without its exact opt-in (AGENTS.md; #965).
- Stop and report when a fix needs an architecture choice the tree leaves
  unsettled (AGENTS.md).
- Leave the related defect open under its own issue when the change does not fix
  it (#972, #973).

### Owner rulings

An owner ruling settles scope, licensing, naming and the choice between designs
that the evidence leaves open. It does not turn an unmeasured claim into a
measured one.

- Cite the decision number in the pull request that carries out the ruling
  (#940, #943, #945, #950).

## Code

### C

STYLE-GUIDE.md sections 5 and 7 through 9 own the general rules. The pull
requests add these.

- Validate an input completely before the first output byte or irreversible
  state change (#936, #946, #974, #975).
- Refuse a malformed input with a message that names the missing or invalid
  field (#966, #974, #975).
- Create a private output with exclusive creation, so that a planted file or
  link fails the open (#943, #984, #986).
- Publish a complete file under its final name, and leave the earlier file as it
  was on failure (#943, #984).
- Assert layout and range constraints at compile time beside the code that uses
  them (#966, #967).
- Match the indentation of the surrounding code; the shared kernel sources use
  four spaces where F02 proposes tabs (#935, #946).
- Write a timer or address comparison so that unsigned wrap gives the right
  answer (#940, #942).

### Comments

- Describe current behavior and its constraint, and leave the investigation to
  the commit, issue or research note (AGENTS.md; #940, #970, #972).
- State the reason an unusual statement is needed beside that statement (#940,
  #972, #981).
- Name related symbols and files, not line numbers that drift (AGENTS.md; #977).
- Correct each comment and document that a change makes false (#937, #952,
  #969).
- Name the missing mechanism, the constraint and the tracking artifact in a TODO
  (AGENTS.md).
- Word an absence with plain verb negation instead of a negative determiner
  (tools/determiner_negation.py, check-changed-text; #943).

### Inherited headers

- Keep inherited notices, dated change notes, SCCS lines and author initials
  verbatim (AGENTS.md).
- Quote the upstream notice below the GizmoBSD header when port code follows
  upstream text (#950, #956).
- Give a new source file written for the port the GizmoBSD BSD 3-Clause header
  (AGENTS.md; #955, #958, #966).

### Python and shell

- Run external tools from Python with an argument list and check=True (#941,
  #960).
- Check changed Python with ruff, and put a formatting repair in its own commit
  (#952, #953, #960, #966, #967).
- Require a named Python interpreter, and reject an empty value (AGENTS.md;
  #958).
- Start POSIX shell with set -eu, and capture an expected failure in a status
  variable (AGENTS.md; #974, #975).
- Validate a value against an allow-list before a path, a command or generated
  source uses it (#966, #982).
- Write sed that both GNU and BSD sed accept: 1,/re/ addresses, ;} closings and
  a captured tab in place of \t (#949, #951).

## Tests and gates

- Calibrate a gate on a known-good and a known-bad input before its verdict
  counts (AGENTS.md; #945, #966, #978, #982).
- Show that a regression test fails on the old code and passes on the new code
  (#942, #948, #954, #975).
- Require each mutant to fail for the reason it was built to show, not merely to
  fail (#940, #949, #958, #966).
- Add a mutant when a test passes with its subject removed or defeated (#947,
  #970, #973).
- Compile the production function into a host fixture instead of a copy of it
  (#944, #958, #960).
- Report a check that could not run as not run, and name a check that ran over
  zero inputs (AGENTS.md; #961, #973).
- Update the TESTING.md row in the pull request that changes the gate
  (AGENTS.md; #957, #958, #963, #966).
- Refresh the C17 source ledger when the C sources change (AGENTS.md; #935,
  #955, #958).

Build, host, cross, qemu-user, Renode and physical-board results are separate
classes. AGENTS.md defines what each establishes.

- State the class of each result, and never promote one class to another
  (AGENTS.md; #943, #946, #967).
- Name the compiler version when a digest, size or cell count depends on it
  (#940, #963, #978).
- State what a measurement does not establish (#934, #958).

## Commits and pull requests

- Write the subject as component: mechanism (AGENTS.md; #942, #948, #972).
- Record the invariant, the evidence and the test outcome in the commit body
  (AGENTS.md; #952, #972).
- Make each commit build and bisect on its own (AGENTS.md).
- Separate formatting from logic (AGENTS.md; #952, #953, #960).
- Leave AI attribution trailers and lines out (AGENTS.md).
- Open the pull request with the finding, then give the change and the evidence
  (#953, #954, #957, #963).
- List what was not run, with the class of evidence that remains missing (#961,
  #966, #967, #980).
- State the residual scope that stays open after the merge (#946, #950, #958,
  #961).
- Use a closing keyword for an issue the change resolves, and Refs for one that
  stays open (#970, #972, #973).
- Give a changed claim or scope its own visible section in the body (#950,
  #967).
- Integrate a reviewed branch with a merge commit, never a squash (AGENTS.md).

## Review

- Review the revision that merges, and record its commit (#970, #972, #978).
- Read each removed line of the staged diff as a claim that its removal is right
  (AGENTS.md).
- Record each review finding with the change that answers it (#942, #943, #947).
- Search for the same defect elsewhere after finding one instance (#951, #956,
  #976).

Two records differ on the reviewer. Decision D227 of 2026-11-22 asks for
adversarial skill reviews without Codex before a merge. After that date 11 pull
requests merged with a Codex receipt (#961, #970, #972, #973, #978, #980 through
#984, #987), and tools/pr-request-reviews.sh requests Codex by default (#986).
The decision file ends at D228 without a later entry on the reviewer, so the
standing rule needs an owner ruling.

## Records

| Record | Holds |
| --- | --- |
| Pull request | Command results, environment, corrections and residuals |
| docs/research | Investigations, measurements and refuted designs |
| Decision file | The owner's question, answer and rejected options |
| Handoff ledger | One row per item: state, evidence, blocker, next action |

The decision file (.claude/local/orchestration/DECISIONS.md) and the handoff
ledger (AGENT_HANDOFF_LEDGER.tsv) are local and untracked. A decision entry is
numbered D followed by an integer and carries its date, session, question,
answer and rejected options. A later entry revises an earlier one by number, and
a dated NOTE corrects its stated basis.

- Copy a ruling into the tracked document it governs, because the decision file
  does not reach a clone (#950, #966).
- Add a research document to docs/INDEX.md in the same pull request (#967,
  #987).
- Name the source revision and environment beside a retained measurement
  (AGENTS.md; #934, #947).
- Keep a retained capture as recorded, and put corrections in a separate record
  (AGENTS.md).

## Deviations observed

Each entry names a practice and the pull request that departs from it.

- Run the gate that reads the changed file: seven pull requests repair gates
  that earlier merges broke (#942, #944, #945, #953, #959, #960, #963). #959 and
  #960 follow #940, whose body lists the full hosted tier run as "Not yet seen".
- Keep a budget until a decision moves it: #963 lowers the uLisp floor from
  14,000 to 13,900 cells after a reading of 13,915 and does not cite a ruling.
- Repair the cause of a slow gate: #957 raises the host tier limit to 5,400 s
  and calls the change a calibration, not a cure.
- Keep a check when its model drifts: #959 drops a source comparison and its
  mutant, and the model becomes an upper bound.
- Test the name the program uses: the link check in #943 uses a name the program
  does not write, and #947 repairs it.
- Review before the merge: the review of the landing changes in #967 follows its
  merge (D228), and #969 corrects two statements it found.
- Keep one mechanism per pull request: #984 changes 82 files across account
  tools, kernel, shell and host code, and #967 joins four drivers with a new
  gate.
- Keep evidence where a reader can open it: #961 leaves its gate output and
  candidate search in a local folder.
- Write a commit body: #933, #940, #960, #966 and #967 hold seven commits,
  merge commits excluded, with a subject alone.
- State counts that were checked: #950 corrects a header count, and #972
  corrects a mutant count in TESTING.md.
- Keep comment lines within 80 columns (F03): #943 adds a longer one in gfx.c.
- Give each decision one number: D197, D198, D205 through D208, D215, D216 and
  D219 each name two entries, so #966 names the layout and stage digit in words.
