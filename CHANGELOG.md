# Changelog

All notable changes to this project are documented here.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [1.20.0] — 2026-11-29 — GATE 4 car I6 CLOSED **AND GATE 4 ITSELF CLOSED** (the ordered train I0…I6 complete as ordered, no car I7) — THE DIFF LAYER CROSSES: `qmn::diff` becomes a REAL export (its two public headers install and an external `examples/consumer` TU links it and NOTHING ELSE), the IDE pairs RENAMED files and arms their gutter from the OLD path's HEAD blob (0.70 in integer PERMILLE, every refusal a `rename-` NAME), and raw `qmn.LineDiff` / `qmn.WordDiff` cross the wheel as EIGHT bound plain-Qt types — the shim's `Monaco` getting NOTHING, and `pydemo --diff-hunks` as the Python consumer that recomputes `D = Σ(originalCount + modifiedCount)` itself

### Added
- **`qmn::diff` is a REAL export set (machine J1 — the answer to LEDGER CATCH #3,
  opened at car I5's opening and answered AT THE GATE LEVEL, because promoting a
  layer out of "internal, link-only" is a gate decision and the gate made it).**
  `src/diff/CMakeLists.txt` carries `EXPORT_NAME diff`: the installed `qmnTargets`
  reads `qmn::diff` PRESENT with **ZERO `internal_diff` hits** (the archived 1.19.0
  prefix is the BEFORE witness, 5 hits). `LineDiff.hpp` + `WordDiff.hpp` INSTALL
  src-relative; `MyersCore.hpp` stays the uninstalled internal kernel with the
  reason written at the install site. M10's "static-package link rides the
  `qmn::internal_tree_sitter` mechanism" is RETIRED for this layer: a consumer that
  wants the diff layer links `qmn::diff` DIRECTLY (car I1's `qmn::search` precedent),
  while `qmn_view`'s own link stays PRIVATE in the build tree with ZERO diff types in
  its public headers — the promotion is a PACKAGING change, not a licence for the view
  to talk to VCS. The view's `$<INSTALL_INTERFACE:qmn::diff>` line names the target
  inside the exported package and nothing more: machine J1's control **C5 — retired as
  VACUOUS and NAMED** — deleted it and the installed package did not change, because
  CMake already exports a STATIC library's PRIVATE deps as `$<LINK_ONLY:…>`.
- **A THIRD external consumer smoke TU, `qmn-consumer-diff-smoke`
  (`examples/consumer/diff_smoke.cpp`), linking `qmn::diff` and NOTHING else** — the
  C++-package analogue of the wheel's link question, and now a leg CI runs in BOTH
  jobs. It pins the layer's own numbers from OUTSIDE this repository for the first
  time: one inserted line = ONE edit, one changed word = TWO token edits,
  `D = Σ(originalCount + modifiedCount)` over the hunks, the 2048 / 256 auto budgets
  read back, and the honest reading that an exhausted compute names itself. Over the
  1.20.0 install it printed
  `qmn diff consumer smoke OK (installed package: D=1 pure insert, D=1 reversed pair,
  4 coarse edits pinned honest, 2 token edits for one changed word, no kernel header)`.
- **The rename PAIRING (machine J2) — `src/app/RenameMap.{hpp,cpp}`, a NEW app TU and
  the ONLY TU in the repository that includes `diff/`** (control C13 gives that pin
  teeth: a second app TU including it fails the consumer-count leg by name). It is the
  app's consumer of the promoted layer and it owns the POLICY the layer must not own:
  the threshold, the caps, the refusal names. THE TWO FACES OF "RENAMED", read off a
  scratch repo BEFORE the design: a STAGED rename arrives from git as the pair ALREADY
  NAMED (`R  <new>` + NUL + the ORIGINAL path — a field car I5's parser deliberately
  skipped, now kept), and that pair is READ BACK with no threshold and no arithmetic;
  a rename made in the worktree and never staged arrives as two UNLINKED rows
  (` D x`, `?? x2`), and ONLY there does the similarity arithmetic run.
  `sim = 1000 × (denom − D) / denom` with `denom = max(lines(old), lines(new))` —
  **INTEGER PERMILLE** so a pin can NAME the number a threshold compares (a float near
  the edge is how a test goes quietly true). The threshold is the owner's answer at
  J2's opening: **`IdeWindow::kRenameMinSimilarityPermille = 700`**, chosen and written
  down before the code — git's 50 % is a borrowed default this project refuses. The
  caps are class constants a test can NAME (`kRenameCandidateMax` 20 PER SIDE +
  `kRenamePairMax` 100 pair computes), counted and shown in both directions, and the
  spend is measured where it is: the arithmetic is NOT the cost (one pair at 10 950
  lines = 14 ms), each old-side `git show` IS (2.7–4.3 ms), so old-side blobs are
  memoized per pass. The pairing runs ONLY at car I5's THREE triggers — project open,
  the manual door, after a task runs — NO watcher, NO polling, NO re-pair at the tab
  door (control C10's failure IS one spawn per file open, forever).
- **The arm door is PAIR-FIRST**: a moved file's base comes from the OLD path's blob —
  asking `headBlob` about the NEW path answers `no-blob`, which is true of the path and
  false of the file — and the marks stay the USER's edits: byte-pinned over a
  git-named pair as ONE modify block (lines 3–4) + ONE insert (line 12), with the
  worktree pair pinned as the CROSS-WITNESS that the app's Σ and the view's marks
  agree about the same pair. `GitFace` stays a client of NO qmn layer and only learns
  to KEEP the `R ` row's original path (`renameOrigin`/`renameNewPaths`/
  `renameOldPaths` + `statusPathsAbsolute()` + `blobMaxBytes()` read-back).
- **The pairing's vocabulary is its OWN, every refusal carrying the `rename-` prefix**
  so it never masquerades as I5's base vocabulary: `rename-ambiguous` (in BOTH
  directions — forward 1 refusal, reverse 2, the split case), `rename-dissimilar`,
  `rename-coarse` (where the layer's `budgetExhausted` is TRUE and the sentence names
  the layer's own 2048-edit budget, read BACK via `RenameMap::autoEditBudget()` — no
  second copy of the layer's number), `rename-cap`, `rename-binary`, `rename-too-large`,
  `rename-unreadable`, `rename-empty-pair`, `rename-no-candidate`, and **THE HONEST
  ABSENCE THE CAR FOUND IN ITSELF: `rename-unseen`** — `faceFor` used to answer `""`
  for a path the pass never considered, which is the SAME face a standing pair answers;
  a door that cannot tell "the app vouches for this pair" from "the app never looked"
  lies by silence.
- **THE WHEEL'S BIGGEST CROSSING (machine J3): EIGHT bound types in a NEW NAMESPACE** —
  `qmn.LineDiff` + `qmn.WordDiff` as value-types with STATIC-only doors (`compute`,
  `tokenize`) and their six nested records (`Hunk`/`Row`/`Result`,
  `Token`/`Span`/`Result`), plain-Qt, no QObjects, `QVector<record>` ↔ `list`. The
  implicit default ctors are NOT removed — the wheel does not hide what C++ hands out —
  and the smoke pins the trivial fact instead of inventing a refusal. The generated set
  moved **44 → 62 by EXACTLY the nine predicted `.cpp`/`.h` pairs with ZERO files
  lost**, the predictions confirmed against the generator's own file list BEFORE
  compiling, and **the rejected-FUNCTION set is BYTE-IDENTICAL to the archived 1.19.0
  (1825 lines, `comm` empty both ways) with ZERO `qmn::diff` lines in it** — every door
  the layer ships crossed. THE SHIM mirrors the two OWNER CLASSES only (`__all__` is
  now TEN names; the records ride INSIDE the classes, the I5 `BaseChange` shape) and
  **`qmn.Monaco` GETS NOTHING** — qtmonaco's audited face carries no diff arithmetic at
  all, so an invented `Monaco.diff_lines` would be a fake parity hook; the
  honest-absence PAIR in `parity_monaco.py` pins EIGHT invented snake_case names absent
  from the instance AND the class, SEVEN absent from the module root, and NINE raw
  names PRESENT on the two classes.
- **`pydemo` grew the hunk door (the owner's answer at J3's opening):
  `main.py --diff-hunks A B`**, handled BEFORE any `QApplication` because it touches no
  widget — the whole consumer-ask the crossing exists for. It walks `result.hunks` as
  records, **recomputes `D = Σ(originalCount + modifiedCount)` IN PYTHON** (the third
  independent witness: J1 from the installed C++ headers, the app's ratio math, and
  here a Python re-derivation from the returned records), counts the alignment rows and
  their `-1` blank cells, feeds the first modify-hunk's line pair to `WordDiff`
  (printing the honest absence when the pair has none) and shows `tokenize` tiling the
  first line. Exit codes ride car I4's task-runner law: **0 = the walk RAN** (a
  zero-hunk pair prints "изменений нет (истина, а не отказ)" — the TRUTH, not a
  failure), **1 = the ask was impossible**. Its ONE cap (20 hunk rows) is a named
  constant with the excess counted and shown, and every printed number was
  cross-checked against the same pair computed through the C++ library. Never a ctest
  entry.
- **`--git-report` GREW THE RENAME FACE** (the owner's answer at J2's opening): pair
  rows, refusal rows with the caps counted and shown (12 pair rows / 12 refusal rows),
  and over this repository the honest answer is ZERO candidates.

### Changed
- **The package version literals went 1.19.0 → 1.20.0 (the `project()` line,
  `pyproject.toml`, and pydemo's wheel path-dep) AT J3, not at the car's close — a
  deviation recorded at both sites.** The reason: a wheel crossing needs a wheel to
  probe, and a wheel whose version never ships is the 1.8.0/1.9.0 artifact ambiguity
  the drift records were made of; the law those audits pinned — the literals move
  TOGETHER — still held. `qmnGlueConfigVersion` STAYS 1.2.0: this car's surface is a
  LIBRARY crossing, not shelf surface, and the codegen log (not the intent) decides
  which class a change is.
- **The bound-type list's FOURTH drift shape, now pinned rather than remembered: a
  type in a NEW NAMESPACE makes all THREE copies grow** — the typesystem gained a
  `<namespace-type name="diff">`, `bindings/CMakeLists.txt` gained two `HEADERS`
  entries and nine `_generated` TU names, and `build_in_container.sh --codegen`'s
  header list gained the same two headers (the first edit of that third copy since
  G3). The car's law from I5 still holds: a type in an ALREADY-LISTED header needs no
  listing of its own.
- **`tst_diff` grew 25 → 27 slots** and the diff layer gained value equality (below);
  ctest STAYS TEN entries — the crossing adds no binary, since `tst_diff` was already
  an entry.
- **Six nested records came to carry `bool operator==(…) const = default`
  (`LineDiff::Hunk`/`Row`/`Result`, `WordDiff::Token`/`Span`/`Result`) BECAUSE THE
  WHEEL CAUGHT THAT THEY DID NOT.** Every other bound record has one and Shiboken
  turns it into `__eq__`; without it a Python comparison of NON-EMPTY record lists
  falls back to identity, and the first wheel run FAILED on exactly such a pin — the
  layer's gap, not the pin. The operators are additive (consumer-asked under the
  car's clause, no arithmetic touched) and pinned at the LIBRARY face by
  `tst_diff::boundRecordFacesCarryValueEquality` (five single-field flips per kind,
  `Row`'s `-1` blank cells as ordinary members, record-of-records equality) plus
  control **C19** — remove one operator and the test stops compiling with
  `no match for 'operator=='` named at the lines.

### Fixed
- **A real one-line app defect the LIVE report caught before any test:** a
  backslash-`%%` in the dissimilar sentence — GCC swallowed it as an unknown escape,
  so the face printed "70%%". The sentence names the constant now ("ниже 700‰").
- **`faceFor`'s `""` became the name `rename-unseen`** — the same class of lie-by-
  silence car I5's "lying `""` probe face" fix was, found here by the arm door needing
  to tell a standing pair from an unasked path.
- **The 4 MiB blob cap and the NUL-bytes binary test now apply on the WORKING side
  too.** Before this car only `headBlob` refused a binary — and an untracked file is
  read from disk, not from git — so the sentence was half-true. Controls C8 (both
  guards out) and **C8b (only the NUL test out)** make the half-true face visible as
  `rename-too-large` / `rename-binary` where a measured `rename-dissimilar` used to
  answer.
- **The pairing's table no longer outlives the project it describes** — control C11
  (project switch without the empty pairing rebuild) fails the leg that would
  otherwise answer paths from a tree the window no longer owns.

### Tests, witnesses and the ritual
- **TWENTY-EIGHT mutation controls across the car's three machines: TWENTY-SIX WITH
  TEETH, TWO RETIRED AS VACUOUS AND NAMED** (J1's C5 above; J2's C12, which injected
  `int renameHack() const;` into a view header and stayed GREEN because a
  word-BOUNDARY regex never sees a word fused into an identifier — the scan was
  REWRITTEN to IDENTIFIER PIECES, the only reading that catches `renameHack` and stays
  silent over the view's honest vocabulary, where `GutterDigits` is "dig-GIT-s" and
  `captureName` is "capt-REName": 9 false hits under a plain substring scan; the
  re-run plus C12b and C15 shout by name, and the same scan runs over `GitFace.hpp`
  as an INLINE CONTROL so a zero over the view headers cannot mean the scan sees
  nothing anywhere). Control letters are machine-local — the car has two C5s (J1's
  vacuous INSTALL_INTERFACE line, J2's reverse-ambiguity control) — and the machine
  names them.
- **The three-copies law got its own controls, and they REPRODUCE BOTH DRIFT SHAPES
  from the file list: C17** deletes the typesystem's `<value-type name="Row"/>` and the
  generated list loses EXACTLY `qmn_diff_linediff_row_wrapper.cpp` + `.h` (62 → 60)
  while `bindings/CMakeLists.txt` STILL lists that TU — the 1.7.0 shape, which
  configures CLEANLY and silently compiles nothing for the type; **C18** injects a door
  the generator cannot translate (`probeUnwrappable(std::function<void(int)>)`, include
  added so it really parses) and the rejected log grows by EXACTLY ONE line naming it
  (1825 → 1826) while the file list is UNCHANGED. C18 is what gives the reading "ZERO
  `qmn::diff` lines in the rejected log means everything crossed" its teeth — without
  it an empty log could just mean the log is blind. Both reverts are targeted patches
  with the injected text's hit count asserted, and the unmutated re-run restored 62
  files / 1825 rejected lines EXACTLY. **THE RESIDUE LESSON:** an earlier attempt's
  revert tripped on a unicode em-dash in my own comment text and the injected door
  STAYED in `src/diff/LineDiff.hpp` until it was removed by patch and verified absent
  by grep — a harness that mutates and does not revert is worse than no harness.
- **THREE WHEEL CONTROLS, ALL WITH TEETH (W1/W2/W3), on COPIES against the INSTALLED
  repaired wheel, cwd=/tmp, repo off `sys.path`:** W1 flips an expected hunk boundary
  (exit 1, the AssertionError PRINTED the real table); W2 INJECTS `Monaco.diff_lines`
  on the shim (the honest-absence loop shouted); W3 TYPOS a raw door (`tokenize` →
  `tokenizeX`, the presence loop shouted); each followed by the unmuted copy going
  green. **TWO CONTROL-HARNESS FAILURES ARE RECORDED BECAUSE THEY ARE THE CLASS OF
  NOTHING THIS CAR REFUSES:** the bash harness died on SHELL QUOTING and produced NO
  verdicts at all, and its python replacement's injector never matched (`anchor: 0`)
  yet the run CONTINUED with an UNMUTATED copy and REPORTED W2/W3 AS VACUOUS — a
  verdict about its own quoting, not about the pins — while its "clean baseline" died
  at exit 2 on a missing scratch dir, so that green witness never existed either. The
  third harness hands the whole driver to the container OVER STDIN (no `-c` nesting,
  no quote layers), mutates with plain heredoc python on COPIES, and makes the
  injector's anchor assertion FAIL THE LEG. THE LAW: **a mutation harness must fail
  its mutation, never report through it.**
- **THE FACE THE WHEEL FOUND ABOUT THE LAYER'S BUDGET FLAG — a REFINEMENT of J1's "an
  exhausted result does not lie about COST", which turns out to be HALF the face** —
  pinned at the library by the second new slot
  `tst_diff::exhaustedFlagIsAboutTheSearchNotTheShape`: **the flag is a claim about the
  SEARCH, not about the ANSWER** (`k1 m1 m2 k2` at budget 3 answers THE SAME hunks AND
  THE SAME rows and the same Σ=4, and only `budgetExhausted` moves), and **once the
  flag is set Σ IS AN UPPER BOUND AND IT CAN OVERSTATE** (a pair whose true script is
  TWO separate single-line edits answers ONE merged block with Σ=6 against the true 4;
  the budget boundaries read off a probe: that pair exhausted at 3 / clean at 4, an
  8-line disjoint pair exhausted at 15 / clean at 16). Which is exactly why the IDE's
  rename arithmetic refuses a coarse pair BY NAME (`rename-coarse`) instead of feeding
  Σ to the similarity ratio — a law J2 shipped before J3 knew why. THREE OF THE
  CAR'S OWN PINS FAILED AGAINST THE REAL LAYER and the record carries them (the
  budget-0 fallback does not change the shape of a one-hunk pair; a budget EQUAL to
  the distance is not always enough; a guard written `x != y or flag` was vacuous in
  the other direction), and the law that came out is **mirror every wheel pin at the
  LIBRARY face FIRST and only then spend the wheel run.**
- **`kAutoEditBudget` DOES NOT CROSS, and the ABSENCE is pinned BY NAME on both
  classes** (`dir()` of the installed classes shows only the doors and the nested
  types): a limit is C++'s cost policy, the Python caller commands the budget through
  the DOOR, and the budget legs pin the FACE and never the NUMBER — `kBaseDebounceMs`'s
  law in its wheel form, `RenameMap::autoEditBudget()` the C++ read-back.
- **THE CLOSE RITUAL, run and measured:** the wheel rebuilt through
  `./bindings/build_in_container.sh --wheel` to
  `dist/repaired/qmn_native-1.20.0-cp310-abi3-manylinux_2_34_x86_64.whl`; smoke and
  parity green against the REPAIRED wheel with the repo off `sys.path` and cwd=/tmp;
  `nm -DC` on the shipped extension reads **ZERO undefined `qmn::diff` symbols** and
  TEN defined `init_qmn_diff*` — LEDGER CATCH #5 CLOSED WITHOUT A LINK LINE, because
  the layer was absorbed into the one `.so` long before any wrapper existed (CMake
  propagates a STATIC library's PRIVATE deps as `$<LINK_ONLY:…>` transitively to an
  IN-PROJECT consumer, and the wheel builds in-project); the one-Qt reading extended to
  the DIFF LEGS (calling `compute`/`tokenize` from Python loads NOTHING new); the
  packaging smoke re-run against a fresh `cmake --install` of THIS tree with all THREE
  consumer legs green (diff, glue, core — each exit 0) and ZERO `internal_diff` hits in
  the installed `qmnTargets`; **ctest AT 100 % — TEN entries** (134.43 s at the
  code close, 135.15 s on the final doc-tree run; wall-clock is the run class, never a
  pinned budget); pydemo's headless GUI smoke green (exit 0) plus the `--diff-hunks`
  door's three faces; and the LIVE `--git-report` ritual re-run at the close's own
  tree (exit 0 — 28 status entries, 12 files armed with the report's OWN 12-file cap
  counted and shown, `переименования: пар 0 · сравнено пар 0 · кандидатов: удалённых 0,
  новых 1`, the one untracked scratch file refusing as `rename-no-candidate`, the
  tracked-modified files answering `rename-unseen`).
- **WHAT THIS CAR DID NOT DO, stated as data:** ZERO new view API (the I5
  `setBaseText` trio and catch #1's `setSelection` carried everything), ZERO new
  chord, ZERO ctest entry, ZERO shim `Monaco` name, ZERO tree-face change, ZERO glue
  surface and NO shelf bump, NO watcher and NO polling, and THE VIEW STAYS VCS-BLIND —
  zero `diff/` includes and zero VCS identifier pieces in its public headers, with
  `setBaseText`/`clearBaseText`/`refreshBaseChanges` still the whole view interface.
  BLAME stays OUT of the gate by owner exclusion; the record notes only that the
  exported diff layer is what a future blame train would stand on.
- **THE LEDGER HAS NO OPEN ENTRY at this close** — catch #1 (`setSelection`), #2
  (`SearchSession::startList` + `fileListed`), #4 (`baseMarksPending`) closed in their
  own cars, and #3 (the `qmn::diff` promotion) and #5 (the wheel's link home for the
  layer) closed here, #3 with the external consumer AND the Python wheel asking the
  layer and getting an answer, #5 carrying the `nm` and import witnesses instead of a
  fix. The ordered train I0…I6 is COMPLETE as ordered, and **THE GATE 4 QUESTION WAS ASKED
  AT THE CLOSE AND THE OWNER ANSWERED THE SAME DAY: GATE 4 CLOSES, NO CAR I7.** The
  annotated tag `v1.20.0` and the push are the owner's act, and **NO TRAIN IS OPEN** —
  the seeds a future opening record would read are already written down (symbol
  quick-open behind `LspHub::requestWorkspaceSymbol`, the per-producer diagnostics
  replace the LspHub/tasks coexistence limit needs, the grapheme train, a blame train
  standing on the exported `qmn::diff`, and GATE 3's still-deferred S2/Py).
- **THE GATE'S OWN RECORD** (PLAN's "GATE 4 CLOSED" block): seven cars in six
  versions, five ledger fares all paid (#1 `setSelection`, #2 `startList` +
  `fileListed`, #3 the `qmn::diff` promotion, #4 `baseMarksPending`, #5 the wheel's
  diff-link shape), three library seams earned by an app ask rather than promoted on a
  theory (`src/search/`, `src/fuzzy/`, the promoted `qmn::diff`); ctest grew by
  EXACTLY THREE entries across the gate — `ide` at I0, `search` at I1, `fuzzy` at I2,
  i.e. 7 → 10 — and stopped there (read off `tests/CMakeLists.txt` at `v1.14.0` against
  `HEAD`, not from memory: an earlier draft of this bullet said "exactly twice" and
  missed the `ide` entry). The gate's DECLINES are listed as data so no later train reads them as
  oversights: no terminal, no blame, no grapheme segmentation, no watcher or polling,
  no auto-run tasks, no dirty-buffer coordinate re-mapping, no per-producer replace
  door, no `requestWorkspaceSymbol`, and no ctest entry for any live ritual.

## [1.19.0] — 2026-11-29 — GATE 4 car I5 CLOSED — THE GIT CHANGE GUTTER: the BASE lives in the VIEW (`setBaseText` + one derived record + five status faces), the app owns THREE read-only git calls (11 refusal NAMES, never a guess), the project tree colors itself, and the change blocks navigate and revert through doors the IDE already had — the wheel crossing the car predicted was TAKEN (`BaseChange` + two nested enums + seven doors, pinned from Python)

### Added
- **The view's base-mark machine (Design A — the owner's decision at the car's
  opening: the VIEW computes the changes for its own gutter, the app feeds it
  text).** `CodeEditor::setBaseText(const QString&)` / `clearBaseText()` /
  `refreshBaseChanges()` — the base is a STRING, not a document and not a VCS
  concept, and the view diffs it against its own buffer with the diff layer it
  already PRIVATE-links. The gutter paints a stripe per changed line and the
  overview ruler bands it; a stripe that changes NOTHING is the pin that kept
  this inside the frozen surface: `gutterWidth()`, `contentLeft()`,
  `foldZoneLeft()` and the text's x are BYTE-IDENTICAL with a base armed,
  cleared, coarse, stale or refused (the stripe lives in the fold zone's OWN
  left strip, or in the widget's left margin with the gutter Off — no new zone,
  no new mapping/geometry primitive, no shift).
- **One new view record on an already-bound class + its two nested enums**:
  `CodeEditor::BaseChange{ line, span, baseLine, baseSpan, kind }` (the list
  element of `baseChanges()`; coordinates are 0-based line ranges
  `[start, start+count)`, buffer side and base side, the diff layer's `Hunk`
  projected VERBATIM — a pure DELETE carries `span 0` and anchors at the buffer
  line below the removal) and `enum class BaseChangeKind {Insert, Delete,
  Modify}` **read off the counts, never guessed**. The base-side pair is what
  makes a revert possible for a consumer: slice your own base text, apply the
  answer through the already-public `applyTextEdits` — the view NEVER mutates
  the document on its own behalf.
- **The freshness axis, `CodeEditor::baseMarksStatus()` → `enum class
  BaseMarksStatus {NoBase, Live, Stale, TooLarge, DiffMode}`**, orthogonal to
  `baseChangesCoarse()` (the budget face the diff layer hands out). Two caps, as
  class constants a test can NAME and chosen FROM A MEASUREMENT taken before the
  design (`kBaseLiveMaxLines` 20000 for the debounced per-burst recompute,
  `kBaseMaxLines` 200000 for the pair's absolute bound; `kBaseDebounceMs` = 250
  stays PRIVATE on purpose — an interval is a cost policy, not a number to pin):
  past the LIVE cap the marks STAY and the face says `Stale` (and every later
  burst refuses again — Stale is not a one-shot label; `refreshBaseChanges()` is
  the manual escape); past the absolute cap the pair refuses up front as
  `TooLarge`, whose precedence over `Stale` is pinned because a face naming the
  smaller number would lie about what the compute costs.
- **`CodeEditor::baseMarksPending()` — GATE 4 LEDGER CATCH #4, and it was found
  by a test's NEED, not by a feature ask.** The first draft of the debounce test
  slept past the 250 ms literal, i.e. it encoded a cost policy in wall-clock —
  the class of pin ctest refuses to hold. This door is the debounce's OWN FACE
  ("a recompute is in flight, so `baseChanges()` may still be the PREVIOUS
  table"), the moment it reads false IS the settled moment, and the same face
  became the app's revert guard. No magic milliseconds anywhere in the suite.
- **Three THEME ROUTES for the marks** (`CodeEditorTheme::Role::BaseChangeAdded`
  / `BaseChangeModified` / `BaseChangeDeleted`) — the colors are theme-routed,
  not painted by a literal (the old "Breakpoint is fixed red until M24 routed
  it" is the counter-example this car did not repeat).
- **The app's git face: `src/app/GitFace.{hpp,cpp}` (QtCore ONLY, one new app
  TU) — THREE read-only subprocess calls, and that is the whole dependency bar**
  (no libgit2): `rev-parse --show-toplevel`, `show HEAD:<relpath>`,
  `status --porcelain -z --ignored`. THE READ-ONLY LAW: it never runs
  `add`/`checkout`/`restore`/`stash` — nothing that could touch the user's
  repository — and it never auto-runs; every call lands at a moment the window
  chooses. `LC_ALL=C`/`LANG=C` + `GIT_OPTIONAL_LOCKS=0` are pinned at the site
  (the first because every classification below reads git's English wording, the
  second because a READ must never take an optional index lock in a tree the
  user works in). THE PARENT-PROCESS LAW, learned at the first live drill:
  `QProcess` inherits the parent's signal dispositions and an offscreen GUI
  process HAS `SIGCHLD` blocked at the spawn, so a plain `waitForFinished()`
  never reaps and burns a full core at 100 % (observed: 90 s of wall-clock for a
  4 ms command). `runGit` drives its own bounded loop, REAPS, and bounds BYTES
  and TIME — and both bounds are NAMES.
- **Eleven refusal NAMES, and Russian sentences built in exactly ONE place.**
  `no-project` / `no-git` / `no-repo` / `no-blob` / `untracked` / `ignored` /
  `binary` / `too-large` / `outside-repo` / `timeout` / `failed`. The machine
  currency the tests pin is the NAME; the user reads the sentence; neither drifts
  with the other's wording. Three rules written into the code and pinned as
  DATA: git's `"exists on disk, but not in 'HEAD'"` is `no-blob` and NEVER
  `untracked` (the same wording also covers a STAGED-NEW file, which git counts
  as tracked — only the status map's `??` may produce `untracked`); **the
  collapsed-directory rule** (with `-z` and default `-u normal` git lists a new
  directory ONCE as `newdir/`, so a file under it inherits that entry's XY by a
  prefix walk — that is exactly what git said, never a code invented for a
  file); and **THE IMPOSTOR FACE** — an exit-0 `rev-parse` whose answer is EMPTY
  is `failed`, not `no-repo`: real git prints a PATH for a repository and WORDS
  (exit 128) for a tree that is not one, so calling an empty answer a repository
  verdict would be a statement about the user's tree bought with nothing.
- **The app's caps are class constants too** (car I4's law):
  `IdeWindow::kGitBlobMaxBytes` (4 MiB) / `kGitStatusMaxEntries` (20000) /
  `kGitWaitTimeoutMs` (5000) / `kGitRearmMaxTabs` (16), handed INTO the face by
  `setLimits` (the face keeps NO second set of numbers — the WHEN and the
  HOW-MUCH belong with the moments the window chooses), and re-handed small by
  the public `setGitCapsForTest` door so a cap can be MADE to fire. Both skip
  faces are COUNTED AND SHOWN: `" (пропущено N)"` on the status map,
  `" · вкладок без перечитывания базы: N"` on the re-arm cap. THE CAP DIVISION OF
  LABOR is pinned by its own leg: the app's cap is BYTES, the view's is LINES.
- **Three refresh triggers and NO fourth**: a project open, the manual door
  (`refreshGit()` + its palette row), and AFTER A TASK RUNS (car I4's runner is
  the reason — a task can commit). NO file watcher, NO polling: a commit made in
  another terminal is invisible until someone asks, CARRIED BY NAME. Typing
  costs NO spawn: the marks move on the buffer's own mutation from the CACHED
  base string. THE GUTTER SPEAKS ABOUT THE BUFFER while I4's problems speak
  about the FILE — a deliberate opposite pair, recorded as two faces of the same
  honesty.
- **The project tree colors itself — a DELEGATE, not a theme role.** A
  file-local `GitStatusDelegate` (deliberately no `Q_OBJECT`) over Qt's OWN
  `QFileSystemModel`: the tree stays Qt's, app code paints, ZERO view API. The
  wired-up face is `projectTreeDelegateName()` (a `dynamic_cast` answering
  `"qmn.git.status"` or `"qt.default"`). It is APP CHROME and deliberately NOT a
  `CodeEditorTheme` role — a view role would promise Python users an editor
  color for a tree row. Table (pinned as data): modified `#d7a55a`,
  staged/untracked `#8fbf6e`, deleted `#c97070`, conflicted `#e05c5c`, ignored
  `#8a8f98`; clean/unknown = an INVALID `QColor` (paint nothing) — the leg that
  stops the tree claiming things about clean files.
- **Change navigation and revert, with ZERO new view doors.** Chords **Alt+J /
  Alt+K** (the view's frozen keymap binds NO `Key_J`/`Key_K` EVER — and the
  slot's NEGATIVE CONTROL IS A LEG, not a comment: an unmodified `j` MUST type,
  or "the view typed nothing" is vacuous). The palette GREW FOUR rows (16/17
  navigation, 18 revert, 19 the manual git refresh) and `commandRowCount()` is
  now **20**; **THE REVERT HAS NO CHORD, pinned as DATA** —
  `commandShortcutAt(18/19)` are empty strings, because a destructive act in v1
  is a door + a palette row, said out loud rather than discovered by a mistype.
  The walk is app-side over `baseChanges()` + `setSelection` + `revealAt
  (…, Minimal)` (catch #1's `setSelection` widening carrying another reveal);
  the cycle both ways and the no-change refusal are pinned (never an
  oscillation).
- **`--git-report <dir>` on `qmn-ide-demo` — the live ritual's face, NEVER a
  ctest entry.** Its exit code is the door's truth: 0 = the report RAN (a
  reported face — "this is not a repository", "this blob is over the cap" — is
  the truth, not a failure), 1 = the ask was impossible. The report's OWN caps
  (50 status rows / 12 files opened for the mark table / 8 mark rows per file)
  print their excess: "`записей статуса: 36 — капка репорта 12`" plus
  "`строк разметки пропущено: 4`" / "`… : 1`" at the doc-final tree (mid-car the
  same faces read "30" and "9" / "3").

### Changed
- **Base marks are mutually exclusive with diff mode, and the exclusion is a
  face rather than a race**: entering diff mode with a base armed SUPPRESSES the
  marks and KEEPS the base (`hasBaseText()` stays true), `setBaseText` inside
  diff mode REFUSES and touches NOTHING (`DiffMode` IS the refusal's face), and
  `clearDiffDocuments()` restores the marks SYNCHRONOUSLY — the base door never
  has a "when do they come back" question and the caller never re-arms.
- **`gitBaseFaceForPath` answers the PROJECT-level face first.** A stale or
  absent per-path entry used to OUTRANK the repository's own answer, so a stuck
  or impostor `git` produced the absent reading `no-blob` — a claim about a HEAD
  the app never reached. When the repository QUESTION itself has a face, nothing
  per-path can be truer than it.
- **The git chrome never posts to the shared status bar** (car I3's outline law,
  extended): the project dock's own label is the git face's home, and the label
  and the `gitSummary()` door are ONE source.

### Fixed
- `gitProbeFace()` answered `""` for an UNOPENED project — and `""` means "a
  repository is live", so the door was lying before any spawn had been asked
  (now: `no-project`).
- `headBlob` classified only ONE of git's two no-blob wordings, so a new or
  staged-new file came back `failed` (now both strings, pinned by a leg).
- The project-dock label was seeded with a LITERAL while the `gitSummary()` door
  stayed empty — two sources for one truth (the ctor now calls
  `rebuildGitSummary(); refreshGitChrome();`).
- The impostor probe: an empty exit-0 `rev-parse` answer is `failed`, not
  `no-repo` (see Added).
- The `runGit` read loop and the collapsed-directory key were fixed earlier in
  the car (the first live drill caught both: the busy-wait on a child that
  exited after publishing everything, and a tracked path whose map key kept
  git's trailing-slash directory form).

### Tests, witnesses and the ritual
- `tst_codeeditor` +12 legs → **305 passed, 0 failed, 2 skipped** (the 2 skips
  are the pre-existing X11-primary-selection pair); eleven of the twelve new legs
  (the EOF-delete hairline misses the name filter) plus three pre-existing
  base/font/theme legs run as a 14-leg group in 1.578 s standalone at the
  doc-final tree — an earlier group run read 3.5 s). `tst_ide` +15 `i5*` slots
  (44 → 59) → **61 passed, 0 failed, 0 skipped**; **ctest 10/10 green at the final
  tree — six runs of one final binary read 138.47 s, 136.98 s, 133.76 s, 134.13 s,
  133.59 s and 133.61 s (`ninja: no work to do` between them)**
  (`lsp` 74–75, `dap` 19–23, `ide` 21.0–21.6,
  `codeeditor` 9.7–12.4, `demo` 8.4–8.8, the four guiless entries under 0.4 s
  each; the mid-close run at an earlier tree read 134.3 s). The seconds are the
  wall-clock class car I4 recorded — the COUNT and the pass face are what is
  pinned, never the timing. STILL TEN ctest entries — the car added no test
  binary.
- **THE GIT SPAWN LAW, pinned**: ctest spawns git ONLY over a scratch repo the
  slot builds itself (`git init` + `-c user.name/-c user.email` + a commit, in a
  `QTemporaryDir`), never at this repository and never at a user tree; where git
  is absent the expectation ADAPTS HONESTLY (`no-repo` becomes `no-git`, both
  NAMES — never a fake pass), and the pathological faces (`timeout`, `failed`)
  come from fake tools on PATH, never from a real repository's slowness. A PATH
  COMPILER is still NEVER spawned by ctest. Two fixture laws the drills wrote
  down: a cap leg's fixture must be COMMITTED before the ask (an unknown path
  answers `no-blob` before the view ever sees the pair), and a PATH-swapped
  fixture's own PATH is its own enemy — the stuck-`git` script must call
  `/usr/bin/sleep` ABSOLUTELY, or the script exits at once with an empty answer
  and the leg silently pins the impostor face instead of the timeout it claims
  (the leg now pins BOTH ends of the wait: it never hangs AND it actually waited).
- **Seventeen C++ mutation controls with teeth, two RETIRED AS VACUOUS** and named
  (the failures are listed at the pins, in a comment block at the end of each test
  file), **plus three wheel-side controls that all failed where they had to** (see
  the wheel bullet). The retired ones: dropping the project switch's
  base-face MAP clear alone (the re-arm re-answers those tabs anyway — which is
  what forced the sharper past-cap pin), and remapping ONLY the `Insert` kind's
  role (the ink pin rides a MODIFY hunk, so nothing moved). One procedural
  blemish is recorded too: the first attempt at the impostor control patched away
  a closing brace, the compile failed, and the "passing" slot ran a STALE binary;
  the control was re-run after a clean build and only the re-run is cited.
- **The zero-delta audit, read BOTH ways**: the `--codegen` rejected-function set
  is IDENTICAL to the archived 1.18.0 set (1825 lines each, `comm` empty both
  ways) — and what the log does NOT show is the point: none of the SEVEN new view
  doors nor the new record appears there, because they CROSSED. The generated-file
  list grows by EXACTLY TWO names (`qmn_view_codeeditor_basechange_wrapper.cpp` +
  `.h`, 47 → 49 under the script's own listing), and the two nested enums produce
  no file of their own (Shiboken emits smart enums inside the owning class's TU).
  THE THREE COPIES: the typesystem GREW, the `_generated` TU list GREW by one,
  and the THIRD copy (the header list in `build_in_container.sh --codegen`) needed
  **NO EDIT** because `BaseChange` lives in the already-listed `CodeEditor.hpp` —
  the 1.6.1 drift shape IN REVERSE, and the log read both ways is what PROVES
  which case you are in. ZERO lines mention `src/app/`, `IdeWindow` or `GitFace`,
  and **the shelf literal STAYS 1.2.0** (`qmnConfigVersion` 1.19.0 vs
  `qmnGlueConfigVersion` 1.2.0 in the installed package): the codegen log, not
  the intent, decides the class, and this car's surface is a view-nested record,
  not glue.
- **The package half**: `cmake --install` to a fresh prefix + `examples/consumer`
  configured and built against it — "qmn consumer smoke OK (installed package,
  41 units, 9 spans)", "qmn glue consumer smoke OK (installed shelf, no server
  and no adapter spawned)".
- **The wheel half**: both package literals at 1.19.0, the wheel REBUILT —
  `qmn_native-1.19.0-cp310-abi3-manylinux_2_34_x86_64.whl`, smoke OK, qtmonaco
  parity OK (28 `text_changed` announcements), the whole `/libQt6*` delta EMPTY,
  one QtCore, one QtNetwork; the FOURTH literal (the `pydemo/pyproject.toml`
  wheel path-dep) bumped and the headless pydemo run green (exit 0, re-run at the
  doc-final tree against a `dist/repaired/` holding ONLY the 1.19.0 wheel). THE NEW
  PYTHON PINS (in `bindings/tests/_smoke_checks.py`, run against the repaired
  wheel with the repo off `sys.path`; THREE controls prove they have teeth —
  flipping the expected `kind` `Delete`→`Modify` dies at that assert and PRINTS the
  real table `[(2, 0, 2, 1, <BaseChangeKind.Delete: 1>)]`; injecting a
  `set_base_text` attribute on the shim makes the honest-absence loop shout; a
  typo'd door name in the raw-presence loop makes THAT loop shout — and the
  unmutated parity copy goes green again right afterwards, so the failures are the
  mutations and not the environment. The witness is archived
  (`wheel-smoke-parity-i5-1.19.0.log`) together with one honest blemish: the first
  re-run invoked `_smoke_checks.py` AS A SCRIPT, which only DEFINES `run_checks()`
  and therefore ran NOTHING and exited 0 — a green that meant nothing.
  `smoke_wheel.py` is the runner, and a control failing INSIDE `run_checks` is what
  proves the legs execute): `baseChanges()` crosses as a Python list of
  `qmn.CodeEditor.BaseChange` with four int fields and a nested-enum `kind`; the
  exact record for a hand-picked pair `[(2, 0, 2, 1, Delete)]`; both nested enums
  with their five and three members; `refreshBaseChanges()` FALSE with no base
  armed and TRUE as the manual escape; `baseMarksPending()` TRUE after an edit
  with the marks still the PREVIOUS table; the record's DEFAULT (`BaseChange()`
  is `Modify` — a defaulted record is not a zeroed one) and `operator==` as
  `__eq__`; and the whole diff-mode suppression-and-return block (suppressed-not-
  dropped, the in-diff-mode ask touches nothing, the return synchronous, `NoBase`
  after a clear). THE PARITY TEST got the
  honest-absence PAIR: `qmn.Monaco` has NO `set_base_text` / `base_changes` /
  `next_change` / `revert_change`-style name (qtmonaco's audited face has no
  change-gutter API at all, so an invented snake_case name would be a fake parity
  hook) while the raw `qmn.CodeEditor` DOES carry the record, both enums and all
  seven doors — pinned both ways so neither a fake hook nor an accidental
  crossing can hide.
- **The live ritual over this repository** — two archived witnesses, a mid-car one
  and a doc-final one, differing because the car's own diff grew the tree: **30
  status entries** mid-car (15 modified / 3 untracked / 12 ignored) and **36** at
  the final tree (21 / 3 / 12), the untracked set including `GitFace.cpp` /
  `GitFace.hpp` themselves and the ignored set arriving in git's
  collapsed-directory form. The report's own caps print their excess
  ("`записей статуса: 36 — капка репорта 12`", "`строк разметки пропущено: 4`",
  "`… : 1`" at the final tree; "`пропущено: 9`" / "`… : 3`" mid-car), twelve files
  armed either way (mid-car: `IdeWindow.cpp` 17 blocks, `CodeEditor.cpp` 11,
  `IdeWindow.hpp` 6, `ide_main.cpp` 3, `CodeEditorTheme.cpp` 3; final tree:
  `AGENTS.md` 12, `README.md` 9, `PLAN.md` 3, the rest 1 each). The same walk
  (probe + status read + twelve blob reads + twelve `openFile`s) read 1.40 s
  mid-car and 213 ms at the final tree — neither number pinned, the wall-clock
  class again. The faces print as NAMES next to their colors
  (`лицо='ignored' ink=#8a8f98`). THE EXIT-CODE LAW RE-RAN AT THE FINAL TREE, BOTH
  ENDS: a real directory that is not a repository printed
  `git: это не git-репозиторий` and exited **0** (the report ran — the refusal is the
  truth the door was asked for), while a path that is not a directory at all exited
  **1** with the "must be a DIRECTORY … run --help" refusal.

### Carried honestly (PLAN's I5 record)
- **BLAME stays OUT** (the owner's exclusion; its own future train if ever).
  Rename detection stays OUT: a moved path has no blob at the old path, so it is
  a `no-blob` face — recorded, not smoothed. No watcher/polling: the manual door
  and the task trigger are the only refreshes.
- A file created AFTER the last status read answers `no-blob` rather than
  `untracked`, and its tree color arrives at the next refresh — pinned AS the
  divergence. A tab past the re-arm cap keeps its base and its marks, and its
  face door answers the absent reading `no-blob` rather than the sharper
  `outside-repo` a re-armed tab gets. A file the resolved repository does not
  contain answers `outside-repo` (lexical test first, then the canonical one
  through `QFileInfo` — the app NEVER calls `QFile::exists`, because a symlink
  pointing out of the repository still exists and the repository must not be
  silently redefined).
- **LEDGER CATCH #3 stays OPEN and NAMED**: `qmn::diff` is an internal,
  link-only target and `LineDiff.hpp` is not installed, so an IDE that lives
  only on the exported surface cannot ask it anything. This car's third user of
  that layer is the VIEW's gutter path; promoting the layer to a real export is
  a GATE-level decision with its own record, not a car's side effect.
- `qmn::search` and `qmn::fuzzy` still cross NO wheel (no Python consumer
  asked); `requestWorkspaceSymbol`, the per-producer diagnostics replace and
  other toolchain matchers ride the cars that ask. **GATE 4's ordered train
  (I0…I5) is now COMPLETE as ordered — whether the gate closes or grows a car
  I6 is the owner's decision, and PLAN's I6 stub records the question, not an
  answer.**

## [1.18.0] — 2026-11-28 — GATE 4 car I4 CLOSED — TASKS + THE PROBLEM MATCHER in the IDE (`.qmn/tasks.json`, a `QProcess` runner that is NOT a terminal, the output pane as a REAL read-only `CodeEditor`, `gcc`/`msvc` matchers that refuse each other by regex arithmetic, problems as the results panel's THIRD producer + the tagged gutter feed), the `tests/faketask` far side joins the CI-built spawn family, and ZERO new glue surface / ZERO new library / ZERO new view API

### Added
- **`.qmn/tasks.json`, read by APP code at the ONE config door** (the tree
  root + the workspace root + `lsp.json` + `tasks.json` — the shelf is not
  asked to read an app's config file). Schema: `label`, `command`, `args?`,
  `cwd?` (default = the project root), `problemMatcher?` (default `gcc`, the
  `${WORKSPACE_ROOT}` token expands in `args` and `cwd`). The refusals are
  LOUD and whole-config, never partial: a task missing `label`/`command`, a
  duplicate label, TWO `"default": true` rows, an unknown matcher name — all
  refuse the whole read, and the refusal text rides `taskConfigSummary()` and
  the run face VERBATIM (an ask never paraphrases another door's answer).
  Unknown KEYS are ignored; a missing file is zero tasks in silence.
- **The runner — `QProcess` in the app, deliberately NOT a terminal** (the
  owner's NO-TERMINAL decision made concrete): one-shot and
  run-to-completion, NO shell (no `sh -c`), no PTY, no stdin (a task that
  wants input hangs and STOP is its answer, said out loud), stdout+stderr
  MERGED in true arrival order (`QProcess::MergedChannels` — the opening
  record's "per-line stream mark" clause DIED at code: a mark needs the
  channels separate and separate channels carry no cross-stream order), ONE
  run at a time (a second ask is a refusal, never a queue), NEVER auto-run
  (chord, picker row, palette command or the CLI ask), terminate → kill with
  a grace, dies at a project switch and at window close. Two honest faces
  where the opening sketch was wrong: a SIGKILL'd child has NO voice, so the
  child's witness is only on the `terminate()` leg (faketask catches SIGTERM
  and prints `TERM-CAUGHT` into the pane) while an escalated kill's witness
  is the app's own face (`kTaskExitCrashed` + "остановлена (пришлось убить)"),
  pinned AS the app's verdict; and the run's truths ride TWO doors —
  `taskConfigSummary()` (the config read) and `taskRunSummary()` (the run).
- **THE OUTPUT PANE IS A REAL `CodeEditor` UNDER THE M19 READ-ONLY LOCK** —
  the car's dogfood bet, PAID. `options()->setReadOnly(true)` (readOnly is an
  OPTIONS knob; `CodeEditor::setReadOnly` stays PRIVATE — ZERO view API added
  to get here), soft wrap on. `tst_ide` pins the lock on that real editor:
  typing, undo and redo are refused; selection, copy and the programmatic
  replace stay free.
- **A paced WHOLE-TEXT REPLACE with a 2000-line tail cap and a VISIBLE
  hidden count** — the APPEND door NOT taken, and the measurement (below) is
  why. One replace per 60 ms burst plus a final one at the run's end; the
  newest 2000 lines are kept and the hidden count is a face
  (`taskOutputHiddenLines()`), the skip-honesty law I2 froze. The tail follow
  rides the I1 public `setSelection` + the view's own `revealAt(…, Minimal)`.
- **TWO matchers, `gcc` and `msvc` (+ `none`)**, and the cross-refusal is
  REGEX ARITHMETIC, not a name table — the gcc pattern cannot match an msvc
  row and the msvc pattern cannot match a gcc row, so each family refuses the
  other by construction and both directions are pinned. The noise a real
  build prints stays TEXT (header/`In file included from`, the caret lines,
  `collect2:`, `In function`/`At global scope`, an option-noise line with no
  path shape). THE PHANTOM ROW (a compiler naming a file that is gone) stays
  VISIBLE with `problemFileExistsAt(row)` false, and its reveal walks into
  `openFile`'s own loud refusal — the app never invents a buffer to make a
  row clickable.
- **Problems are the results panel's THIRD producer** (find-in-files I1,
  references I3, problems I4) over the engine's own `FileMatch` currency;
  `resultsProducer()` gained "problems"; severity / message / file-exists live
  app-side in a parallel table (`problemSeverityAt`, `problemFileExistsAt`,
  the message through the panel's own `searchResultTextAt`) — the search
  records stay UNTOUCHED. In the editor they ride the M5 diagnostics feed
  tagged `source = "qmn-tasks"`, the DapHub merge/restore posture applied
  app-side (a new run replaces its own tag's rows and never a foreign
  producer's; a clear restores the foreign rows exactly), and a document
  opened AFTER a run CATCHES UP on the standing feed (the join analogue).
- **THE THREE CAPS ARE CLASS CONSTANTS A TEST CAN NAME**: `kOutputMaxLines`
  = 2000 (pane tail), `kProblemMaxRows` = 500 (PANEL rows), `kProblemFeedMax`
  = 2000 (the decoration feed). The panel cap deliberately does NOT cap the
  feed — the gutter truth stays whole — and both excesses are COUNTED AND
  SHOWN ("ещё N не показаны" on the panel, "(матчер пропустил N)" on the run).
- **THE TASK PICKER (`Ctrl+Shift+R`) is `qmn::fuzzy`'S THIRD USER** and the
  THIRD popup on the I2 overlay law (one overlay, one Esc owner); run-default
  is `Ctrl+Shift+B`; SIX palette commands APPEND after I2's four and I3's six
  (10 → 16 — the palette's tie law rides registry order, so the frozen rows
  are undisturbed). Both chords are mask-FREE against the view's frozen table,
  which binds NO `Key_B` and NO `Key_R` ever.
- **`tests/faketask/` joins the CI-built spawn family** (fakeserver/dapfake's
  class): `$<TARGET_FILE:faketask>` is handed to the fixture through the
  `QMN_TEST_FAKE_TASK` define, `add_dependencies(tst_ide fakeserver faketask)`.
  Modes: `gcc` / `msvc` (each prints its own family + the OTHER family's line
  it must refuse + the real noise + a `gone.cpp` phantom, and WRITES the
  subject file `fake_src.cpp` so the reveal leg has a real buffer), `stderr`
  (OUT-1/ERR-1/OUT-2 — the arrival-order pin), `big N` (the pane's tail cap),
  `many N` (the two problem caps), `cwd` (prints `CWD=<abs>` +
  `ARGS=<argv[2..]>` so `${WORKSPACE_ROOT}` expansion is the CHILD's
  testimony), `slow MS`, `hang` / `hang stubborn` (terminate/kill), `exit C`.
  The EXIT CODE is the oracle in every mode. **A PATH COMPILER IS NEVER
  SPAWNED BY CTEST** — a toolchain is no more a CI guarantee than clangd.
- **The CLI face `--task LABEL` / `--task-default`**, loud refusals on stderr
  + exit 1, the run's `taskRunSummary()` printed when the run ENDS, and **the
  CLI's exit code IS the task's**: 0 → 0, 1…255 → the child's code VERBATIM
  (the far-side oracle law), anything else (signal death, failed spawn, a
  code over 255) → 1, because the shell's exit slot cannot hold the truth —
  the printed summary carries WHICH kind. A wrapper that reports success for
  a failing build is a lie.

### Fixed / changed behavior
- **ONE Esc QAction per popup** (three new drills, one shared mechanism): the
  task picker's second Esc action made the shortcut map AMBIGUOUS — Qt
  matched NEITHER action and the QLineEdit ate the keypress, so the popup
  never closed. The pin was re-run as a control: with the second action
  re-added the leg FAILS, with it removed it passes.
- **THE PROJECT-SWITCH RESET ORDER**: retire the finished run's faces FIRST,
  then kill. The killed live run's own testimony (`kTaskExitCrashed` + "задача
  «X» прервана") was being erased by the switch it triggered;
  `killRunningTask()` now reports whether something live was running, so
  `taskRunLabel_` clears only when nothing live needed the face.
- **THE CAPS RAISE THEIR FACES, AND THE PANEL CAP NEVER TOUCHES THE GUTTER**:
  1200 rows in a log ⇒ 1200 in the feed AND in `diagnostics()`, 500 panel
  rows, "ещё 700 не показаны"; 2500 rows ⇒ feed capped at 2000 with "(матчер
  пропустил 500)" and the panel's "ещё 1500 не показаны"; 12 rows ⇒ every
  row shown and NEITHER face present (a cap never invents a skip).
  NEGATIVE CONTROL: raising `kProblemMaxRows` to 1200 makes the pin FAIL.
- **A run NEVER saves a document and NEVER reverts one, and the dirty-buffer
  divergence is pinned as the divergence**: on a buffer the user edited, the
  user's edit survives a re-run that rewrites the file underneath, and the
  reveal lands on the buffer's line of the same NUMBER — the compiler's
  coordinates are a statement about the FILE, and a task never went through
  the syncer, so no mirror face exists to re-map. The pane says NOTHING about
  saving: the law is a refusal to touch, not a warning to read.
- **THE COEXISTENCE LIMIT, RECORDED AND NOT PINNED AS A PASS**:
  `LspHub`'s `published` paint is a WHOLE-LIST replace, so on a hub-served
  document a later `publishDiagnostics` EVICTS the task rows (the next run or
  a re-open puts them back). The comment at `mergeTaskDiagnostics` carries
  it; the view has no per-producer replace door and none was asked (the hub
  owns its own list) — the door belongs to the car that needs both feeds live
  at once.
- **The paced replace resets the pane's selection** — recorded as v1's cost:
  the tail follow re-establishes the position the user cares about and the
  app never fights the view over the caret.

### Tests
- `tst_ide` grew **28 → 44 slots** (16 new `i4*` drills): the config read +
  every refusal face, the picker's rank/activation/refusal-stays-open faces,
  cwd + `${WORKSPACE_ROOT}` expansion proven by the CHILD's own printout, the
  one-at-a-time refusal, the terminate/kill pair (TERM-CAUGHT in the pane in
  arrival order vs the app's own "пришлось убить" face), survival across a
  tab close, death at a project switch and at window close, the pane's lock
  faces on the real editor, the paced flush + tail cap + hidden count, the
  arrival-order pin, both matchers' cross-refusal + noise-stays-text + the
  phantom reveal refusal, the problems panel as third producer + the
  diagnostics merge/restore pair, the two caps with their skip faces, and the
  dirty-buffer law. The older palette pins moved COUNT 10 → 16, not content.
- `tests/CMakeLists.txt`: the `faketask` target + the `QMN_TEST_FAKE_TASK`
  define + `add_dependencies(tst_ide fakeserver faketask)`.

### The close ritual (measured, not assumed)
- **The measurement gate the opening record promised** (asked BEFORE any
  append door): a throwaway offscreen bench, 200 paced replaces, ONE build,
  all sizes back to back — `setPlainText` of the kept tail: 200 lines 21 µs,
  500 47 µs, 1000 94 µs, **2000 (the cap) 183 µs**, 4000 382 µs, 20 000
  2039 µs, 60 000 6379 µs; the tail follow (`setSelection` + `revealAt
  Minimal`): 23 / 26 / 32 / **42** / 67 / 332 / 1172 µs. At the cap one burst
  ≈225 µs against a 60 ms pace ≈ **0.4 % of one core**, the replace is LINEAR
  (~0.09 µs/line) and the FOLLOW is the superlinear half — which is the real
  argument for the tail cap. The repaint leg (≈1 µs) is recorded as a FLOOR:
  under `offscreen` nothing paints, so it measures the call, not a paint.
  No LEDGER entry, no append door.
- **ctest stays TEN entries, 10/10 green TWICE at the bumped literals**
  (129.0 s mid-close, then 127.8 s at the final tree — `lsp` ≈74 s, `dap`
  ≈19.5 s, `ide` 17.5–17.7 s, `codeeditor` ~8 s, `demo` ~8.3 s; nothing but
  docs changed between the two runs), and
  `tst_ide` ran FIVE standalone repeats (46 lines incl. init/cleanup,
  17.4–17.7 s, exit 0 every time) — the I4 drills pump real event loops
  against real spawned children. One blemish recorded honestly: the first
  ctest invocation of the close started against a MUTANT binary (the caps
  control had just raised `kProblemMaxRows`), was killed unfinished, the tree
  was rebuilt and the suite re-ran clean; that killed run's numbers are not
  in this record.
- **The `--codegen` audit reads the LOG both ways**: at the I4 tree the
  rejected-function sets are BYTE-IDENTICAL when sorted against the archived
  1.17.0 set (1825 lines each, empty `diff`), the generated-file sets are
  IDENTICAL at 47 files (no new bound type, the THREE copies untouched), ZERO
  lines mention `src/app/` or `IdeWindow`, 45 `qmn::glue::` drop lines, and
  the SHELF LITERAL STAYS 1.2.0 — confirmed in the installed pack
  (`qmnConfigVersion` 1.18.0 vs `qmnGlueConfigVersion` 1.2.0).
  `git diff --name-only HEAD` touches no file under `src/view/`, `src/glue/`
  or `bindings/`. (An UNNORMALIZED compare of the two generated lists differs
  only by the `/tmp/gen/_qmn/` prefix the newer run prints — recorded so a
  future close does not read that cosmetic delta as a change.)
- **The package + wheel half, run whole**: `cmake --install` to a fresh
  prefix + `examples/consumer` configured and built against it, both smokes
  green ("qmn consumer smoke OK (installed package, 41 units, 9 spans)", "qmn
  glue consumer smoke OK (installed shelf, no server and no adapter
  spawned)"); the wheel REBUILT —
  `qmn_native-1.18.0-cp310-abi3-manylinux_2_34_x86_64.whl`, smoke OK, qtmonaco
  parity OK (28 `text_changed` announcements), the whole `/libQt6*` delta
  EMPTY; the FOURTH literal (the `pydemo/pyproject.toml` wheel path-dep)
  bumped and the headless pydemo run green; the wheel-surface presence/absence
  pair re-read: `LspHub`/`DapHub`/`ProjectSession` present, `SearchSession`/
  `FuzzyMatch` ABSENT (no Python consumer asked), `setSelection` still
  wrapped, and ZERO task/problem names on the module (the app layer never
  enters codegen at all).
- **The LIVE ritual (never a ctest entry):** REAL g++ over a seeded error —
  8 output lines, 2 problems, 6 lines refused as noise (the never-invent law
  holds against a real compiler). THE MATCHER CROSS-CHECK over the same
  real-toolchain text, run sequentially (an earlier attempt raced two scripts
  over the same build dirs and produced garbage — recorded, not rerolled):
  a plain pipe, 220 lines, 9 gcc-shaped rows by a naive pass over the
  matcher's OWN pattern, vs the IDE's own runner+matcher over an identical
  fresh build dir, 196 lines / 9 problems — the COUNTS AGREE; the witness is
  count-level plus side A's printed rows (the CLI prints no per-row dump), and
  byte-exact row identity stays ctest's job (faketask). A fresh full repo
  build through the IDE's own task: 196 lines / 9 problems / 191 s, and the 9
  are the repo's REAL pre-existing warnings; the two-file incremental leg
  reads 54 lines / 9 problems / 41.6 s. NO live leg ever met the pane's cap
  (196 ≪ 2000), so the tail-cap faces stay CTEST's (`big N`); an earlier
  mid-car repo-wide run printed past the cap ("строк вывода: 2000 (скрыто
  4958)") and its log was never archived, so it stands as an OBSERVATION, not
  a citable number. The CLI exit legs: `exit 7` → 7, `exit 200` → 200, a
  clean run → 0, a missing binary → 1 with the execve truth, `gcc` mode (child
  code 1) → 1, an unknown label → 1 listing the configured labels.

### Carried honestly (PLAN's I4 record)
- The `LspHub`-vs-tasks feed eviction is the RECORDED coexistence limit; a
  per-producer replace door in the view rides the car that needs both feeds
  standing at once. A task's coordinates never re-map onto a dirty buffer —
  the mirror face belongs to the syncer and no car has asked for it there.
- Tool families beyond `gcc`/`msvc` (a real clang/cl or MSBuild shape) ride
  the car that asks; the CLI exit-code law is live-ritual-pinned, and
  ctest-pinning it would need a test binary that links the thin main, which
  no car has asked for.
- NO TERMINAL stands: the runner is the whole interface. The append door
  stays unasked because a measurement answered it; a streaming pane would
  re-ask with a number, not the same question cold.

## [1.17.0] — 2026-11-28 — GATE 4 car I3 CLOSED — LSP depth in the IDE (definition, references, rename, code actions, formatting, the OUTLINE dock), the shelf's ONE new door for the car (the TENTH feature sibling `requestDocumentSymbol`), and the owner-granted fakeserver spawn inside `tst_ide` (the dapfake class)

### Added
- **`LspHub::requestDocumentSymbol` — the TENTH feature sibling** (the
  gate's first shelf widening taken INSIDE car I3, and the car's only new
  shelf surface): no position (the whole document is the subject), the
  STATIC `documentSymbolProvider` gate, `featureGate`'s LOCAL refusal route
  (the handler fires with the machine reason, the door returns 0 like every
  sibling), flush-before-ask, car-D resolution through ANY live view. The
  hub's `initialize` now declares
  `textDocument.documentSymbol {hierarchicalDocumentSymbolSupport:true}`.
  Its SHAPE deviates from the opening stub's sketch wording ("a plain-Qt
  record list") on purpose: the `FeatureHandler`/raw-`Reply` idiom is kept —
  it is the idiom that carries the refusal truth and leaves the DECODE
  (hierarchical vs the sloppy flat answer) to whoever owns the outline rows.
  Wheel face: the door drops BY TYPE ABSENCE (`std::function`) — the shelf's
  TENTH honest C++-only absence, counted from the rejected log, never from
  this file; the three codegen copies are untouched; the SHELF literal
  STAYS 1.2.0 (a shelf bump is a break or Python-VISIBLE growth — this is
  neither).
- **`tests/fakeserver` grew the documentSymbol legs** (the
  `documentsymbol` / `symflat` flags): a MARKER PROTOCOL the test controls
  line for line (`SYM <kind> <name>[ | <detail>]` opens, `END` closes the
  innermost, EOF closes the rest; a fixed kind table; a malformed marker is
  exit 2), an advertise block that reads the CLIENT's claim back (no claim
  → exit 2; tree mode requires `hierarchicalDocumentSymbolSupport==true` →
  otherwise exit 2; `documentSymbolProvider` advertised as the OBJECT `{}`
  truthy form), and a FLAT sloppy-server mode (SymbolInformation[] +
  `containerName` + a non-spec junk member the decoder must ignore) with
  the same exit-2 tripwires an OFF-provider ask would trip.
- **The IDE's six LSP features** — all SIX ride the already-shipped shelf
  (nine existing request doors + this car's tenth, the four `apply*`
  appliers, and the I1 public `setSelection` reveal channel): ZERO new glue
  surface beyond the ledger's own entry. Definition F12 (the jump reveals
  with the CARET at the token START); references Shift+F12 (the Find-in-
  Files panel's SECOND producer — rows are the engine's own FileMatch/
  LineMatch currency, `activateSearchResult` unchanged, and
  `resultsProducer()` says who owns the panel); rename F2 (prefill = the
  selection or the word AT the caret, the app's own math over model doors;
  `applyReplyEdit` so the rename is ONE undo group per document; a refusal
  keeps the overlay OPEN, a blank name never reaches the wire); code
  actions Ctrl+. (`applyCodeAction`: the item's own `edit` or the
  WorkspaceEdit a real server hides in `command.arguments[0]` — the
  hidden-in-command shape is what the IDE drill RUNS, the item-`edit` shape
  is the applier's, already pinned at the shelf in `tst_lsp`; a
  purely-command or create-file item is honest VISIBLE and refuses THROUGH
  the applier — v1 never executes a server's arbitrary command); formatting Shift+Alt+F (`applyTextEditList`
  for the bare TextEdit[] shape); and the outline dock, the tenth door's
  consumer. The five new chords (F12 / Shift+F12 / F2 / Shift+Alt+F /
  Ctrl+.) are mask-FREE against the view's frozen keymap — the chord
  tripwire grew five legs.
- **The outline dock and its OWN refresh law** (the policy lives in the
  outline, the door has NO auto-feed by design): file open / tab switch
  (`currentChanged`) / a 600 ms edit debounce on an app-side timer / the
  dock's button / the manual door / a palette command. BOTH wire shapes
  decode — the hierarchical tree, and a flat answer REBUILT from
  `containerName` with the rule "the LAST earlier row of that name adopts"
  (a flat SymbolInformation[] is preorder, so the parent precedes its
  children); the read doors speak PREORDER rows
  (`outlineRowCount` / `outlineTextAt` / `outlineParentAt` /
  `outlineActivate` — the nesting face is how the rebuild gets pinned);
  a refusal clears the rows LOUD (a stale tree never poses as current) and
  an in-flight generation counter retires superseded pulls. The OUTLINE
  also waits, out loud and BOUNDED (10 tries), for a claimed document whose
  server is still finishing its handshake — at the hub's door a slow server
  and a dead spawn wear the same -32002 refusal, so the bounded wait plus
  the plain refusal face after the cap is the honest pair.
- **`tst_ide`'s SPAWN GRANT** (owner decision 2026-11-28, PLAN's I3 opening
  record): the LSP-depth drills DO spawn — the CI-built deterministic
  fakeserver, `$<TARGET_FILE:fakeserver>`, the dapfake class tst_demo's
  `--dap` slot already rides. The window's own `armLspServer` door arms it
  under the built-in's NAME ("clangd" replaced whole — the deterministic
  arm, and PATH clangd stays unspawned, exactly the I0 law). The REAL user
  path (a `.qmn/lsp.json` fold overriding the built-in program) is pinned
  end-to-end once. Every non-spawn slot keeps the old law whole.
  **The drills carry their own Readiness gate**: an outline ask cycle that
  FINISHED is the window's own proof that the server ANSWERED, and that is
  what the depth legs wait on (the first drafts polled a dozen feature
  summaries for "not sent yet" and read the wire as RED when it was merely
  young). **A negative control ran at the close and BITE**: with the fake's
  `documentsymbol` advertise flag removed, the hub's tenth door refused
  LOCALLY (`-32601 capability "documentSymbolProvider" is not offered`) and
  the outline drill failed — the legs are load-bearing, not decorative.
- **The app's OWN read surface for its docks** (all on `IdeWindow`, plain Qt
  types, no protocol/lsp type in an app header): `renamePrefill`, the outline
  read doors `outlineRowCount`/`outlineTextAt`/`outlineParentAt`/
  `outlineActivate`, and the five summary doors. The nesting face
  `outlineParentAt` (parent indices into the PREORDER row list) is what pins
  the flat-answer rebuild — including the NAMESAKE tie-break: the fake's
  `containerName` is the parent's NAME, so two nested `Widget`s make a
  child's "Widget" ambiguous, and the LAST earlier namesake (the inner one,
  the flat list being preorder) is exactly the innermost containing symbol;
  a first-match rule would nest the child one level too high and the pinned
  leg fails there.
- **`tst_lsp` grew three documentSymbol machines** — the marker-tree witness
  pinned as BYTES (both shapes; the flat one arriving WHOLE with
  `containerName` and the junk member, because the door CARRIES, it does
  not filter), the flush-before-ask proof for this door (markers MOVED by an
  edit come back MOVED — a stale mirror could not name the new lines), and
  the LOCAL refusal pair with the `reqCount` far-side witness that the
  OFF-provider wire stayed silent. **The live clangd probe grew three legs**
  (definition / references / documentSymbol — presence-shaped where clangd
  versions drift; the hierarchical shape WE claimed is the pin): PROBE-OK,
  14 steps, clangd 23.1.5.

### Fixed / changed behavior
- **The IDE's `addEditorTab` order law**: the session open now lands BEFORE
  `tabs_->addTab()`. `addTab` emits `currentChanged`, and the outline's
  first ask used to reach the hub BEFORE the document was registered — a
  "not registered" refusal the outline's retry law cannot tell apart from a
  real one (no syncer to wait on). Discovered by the drill, not by theory.
- **The outline never posts to the SHARED status bar**: its truth is the
  dock's own label face (`outlineSummary()` + the label). The I0 slot's
  project-message pin caught the steal at the car.
- `tst_lsp`'s byte-witness failure MODE: a JSON witness now fails with the
  WHOLE text (`pinWitnessJson`) — a truncated `QCOMPARE` diff hid ONE
  missing brace inside an 850-character witness and cost a hunt.

### The close ritual (measured, not assumed)
- **ctest: TEN entries green** — `textbuffer`/`diff`/`search`/`fuzzy`
  guiless, `lsp`/`glue`/`dap`/`codeeditor`/`demo`/`ide` offscreen, twice
  at the bumped literals (125.0 s then 128.4 s real time; `lsp` ≈74 s,
  `dap` ≈19 s, `ide` ≈13.8 s). No new entry this car. `tst_ide` also ran
  FIVE standalone repeats (28 test slots + init/cleanup, exit 0 every
  time) and `tst_lsp` THREE, because the new slots pump real event loops against real spawned
  servers — the flakiness class the I1 close record named.
- **The `--codegen` audit ran BOTH WAYS against the archived 1.16.0
  rejected-function set: 1824 → 1825 lines, and the ONE added line IS
  this car's door** — `qint64 qmn::glue::LspHub::requestDocumentSymbol
  (qmn::view::CodeEditor*, const qmn::glue::LspHub::FeatureHandler&):
  unmatched type … "onReply" … Cannot find type entry for
  "std::function"`. ZERO lines mention `src/app/` (an app TU's includes
  never enter codegen — the IDE's doors are plain-typed on a NON-bound
  class), and the generated-file set is IDENTICAL at 47 files: no new
  bound type, the three copies untouched, and the SHELF LITERAL STAYED
  1.2.0 (verified in the installed package:
  `qmnGlueConfigVersion.cmake` says `PACKAGE_VERSION "1.2.0"`). **The
  artifact itself was asked, not just the log**: against the REPAIRED
  1.17.0 wheel, `qmn.LspHub` is present and
  `hasattr(qmn.LspHub, "requestDocumentSymbol")` is FALSE — the tenth
  door is an honest Python-side absence at the wheel, exactly where the
  rejected log says it is.
- **The wheel half rode whole**: the container rebuilt/repaired
  `qmn_native-1.17.0-cp310-abi3-manylinux_2_34_x86_64.whl` (binding
  smoke OK, qtmonaco parity OK — 28 `text_changed` announcements seen,
  the one-Qt maps check riding). pydemo's FOURTH literal moved to the
  1.17.0 wheel path-dep and its headless close-ritual smoke ran green
  TWICE (bare, and over `examples/demo.py` + `examples/demo.json`).
- **The packaging smoke re-ran at the bumped literals**:
  `cmake --install` → `find_package(qmn)` + `find_package(qmnGlue)` in
  the external `examples/consumer` project, both smokes green
  (`41 units, 9 spans`; the glue smoke spawns no server and no
  adapter).
- **The live clangd probe (a LIVE ritual, never ctest)**: `PROBE-OK`,
  **14 steps, clangd 23.1.5**, the three I3 legs landing at steps
  6/7/8 (definition names the uri; references land 2 sites on it;
  `documentSymbol` answers clangd's real hierarchical tree naming
  `main` + `alphaLocal`).
- The car's own code compiles CLEAN. The ONE warning in the build is
  pre-existing and NOT this car's line (`LspHub.cpp:2448`,
  `requestHintsNow`'s narrowing conversion, a car-M8-era site) — left
  untouched rather than folded into this car's diff.

### Carried honestly (PLAN's I3 record)
- **A claimed document whose server is still handshaking, or whose spec will
  never spawn, wears the SAME hub face** (`-32002 no live server serves …`) —
  the hub cannot tell a slow server from a dead spawn at its door, so the
  OUTLINE chose the honest pair: a BOUNDED, out-loud 10-try wait, then the
  plain refusal, and no re-negotiation of the wait per ask (`outlineSummary`
  carries both faces). The same face appears when a document is NOT registered
  at all: the IDE's outline door refuses a file it opened through the plain
  read path without a session registration, because the syncer's mirror — the
  text the answer was computed against — is then unknown and a reveal would be
  built against a guess.
- **No app-side staleness guard for the overlays** (code actions / rename): a
  row is the ANSWER'S snapshot, and the applier's version guard is the only
  freshness law (`documentChanges` paths). The pinned sequence is drift-free by
  construction (the fake's two applied edits anchor at the document's two
  ends), and v1 keeps the row honest: command-only and create-file rows STAY
  VISIBLE and REFUSE THROUGH THE APPLIER rather than hiding.
- `requestWorkspaceSymbol` is STILL not shipped — no I3 feature consumes a
  workspace-wide list. It rides to the car that asks (symbol quick-open, the
  Ctrl+T class) and is asked again at gate-close review.
- NO new VIEW API this car — the I1 `setSelection` widening carried every
  reveal (definition/reveal caret law carried by the same door: the CARET ends
  at the selection START for a jump, at the row END for a panel/outline row).
  No Ctrl+click jump either: the view has no click-supply door and the app
  never installs an eventFilter over the view; jumps ride the chords, the
  palette, and an outline/panel row.
  The app TU decodes wire positions through
  `qmn::lsp::PositionConverter`, `DocumentSyncer::mirrorText` and
  `LspClient::positionEncoding` (reachable through `qmn_glue`'s PUBLIC
  `qmn_lsp` link) and stores NO protocol/lsp value in an app header — the
  I0 forward-decl law stands.
- ctest stays TEN entries: no new binary; the fakeserver remains a support
  target (now also a build dependency of `tst_ide`).

## [1.16.0] — 2026-11-28 — GATE 4 car I2 CLOSED — quick open (Ctrl+P) and the command palette (Ctrl+Shift+P) in the IDE, the `src/fuzzy/` scorer library (its own guiless ctest entry — the 10th), LEDGER catch #2 (the file pool) found and closed in the SAME car, and the chord-table audit tripwired

### Added
- **`src/fuzzy/` — the scorer joins the born-headless family** (car
  I2's promotion, the `src/search/` precedent's shape): QtCore ONLY,
  real export set `qmn::fuzzy` (core-shape install, the IDE app links
  it PRIVATE), `tst_fuzzy` GUITLESS. The promotion record is honest
  (PLAN): the plan's three-user conjunction (quick-open AND palette
  AND a search-boost) did NOT fully materialize — TWO users ride it;
  the search-boost is not shipped — and the promotion was taken on the
  strength of the property-pair test surface the car owes (a brute-
  force reference pair needs a linkable face) + the two real users.
  The wheel crossing is NOT taken (no Python consumer asked). The law
  froze at the header: score = Σ per matched char (start/boundary/
  camelCase +4, base +1; the boundary set " \t/\\_-:.~") + Σ per
  ADJACENT PAIR +2, as the MAX TOTAL over embeddings — adjacency is a
  PAIR bonus inside one embedding, never an occurrence property
  (tripwired two-sided); ties resolve to the LEXICALLY EARLIEST
  position vector (the DP's greedy-completion walk vs the reference's
  lex-order strict-keep — the law pinned from BOTH mechanisms); the
  empty needle matches (score 0 — the caller's unfiltered face); a
  longer needle never matches (LENGTH decides); SIMPLE case folding
  only (the documented 'ß'/'SS' seam, pinned both directions);
  offsets are UTF-16 code-unit indices (astral surrogate legs).
- **LEDGER catch #2 — `SearchSession::startList` + the `fileListed`
  signal.** Quick-open needs the pool of EVERY listed file; the query
  walk carries only MATCHED and SKIPPED files (a clean miss is silent),
  and the impossible-query enumeration trick was NOT taken. The door
  was granted additively the same car: the SAME tree walk, filters,
  pacing, budget caps and frozen stop faces, contents NEVER read (the
  size/binary/IO decisions belong to the open, not the list — the list
  face's matched/skipped counts are honest zeros). `fileListed` fires
  ONLY in list mode — the I1 signal contract rides UNCHANGED, pinned
  both ways (the query walk never emits it). The list root refusal
  lands SYNCHRONOUSLY inside `startList` (the connect-before-start law
  paid again at the pool's CTOR).
- **Quick open (Ctrl+P)**: the file pool re-arms at the project door
  (LIST face; a mid-walk project switch takes the cancel→pending→
  restart-inside-`finished` seam — pinned whole-and-only-B by
  `poolReplacesOnProjectSwitchSeam`). The ranking law froze: empty
  needle = the pool's WALK order (the scorer never called); otherwise
  fuzzy score DESC, ties by the displayed project-relative path
  CODEPOINT ASC. The scorer scores the DISPLAY string (what the user
  reads is what gets matched). The 50-row cap truncates VISIBLY (the
  summary spells the hidden count), a filling pool is a VISIBLE face,
  no project is a LOUD refusal. Activation rides the openFile truth
  (one-tab law included): success closes the overlay, a false — a
  vanished file, an out-of-range row — keeps it open and the status
  bar carries the failure.
- **The command palette (Ctrl+Shift+P)** over the window's own
  registry (built ONCE in the ctor, frozen order: quick-open, palette,
  find-in-files-focus, close-tab): empty needle = registry order;
  fuzzy filter over labels, score DESC, ties by REGISTRY order;
  commands run CLOSE-then-RUN (the ordering face pinned: the quick-
  open command run from the palette leaves the palette hidden and
  quick-open UP); out-of-range run = NOTHING ran; re-triggering the
  already-open overlay is a NO-OP (never wipes the typed query) while
  the OTHER popup still switches.
- **The three chords + the chord-table audit tripwire**: Ctrl+P,
  Ctrl+Shift+P, Ctrl+W — the view's frozen keymap contains NO Key_P
  and NO Key_W (the audit is a PIN: `
  paletteChordsRideTheWindowNotTheView` — chords reach the WINDOW, the
  editor keeps focus, the document stays byte-identical). The popup's
  Esc is child-scoped (`WidgetWithChildrenShortcut`) — the view's
  frozen Escape stays the editor's own. F7/Shift+F7 ride UNBOUND in
  the IDE (no diff mode yet); symbol quick-open was DECIDED at this
  car — NOT shipped (the good face is the ledger's
  `requestWorkspaceSymbol` seed, which rides to I3; grep-style symbol
  search is Find-in-Files in a hat).

### Tests
- ctest GROWS to TEN entries: `fuzzy` GUITLESS. `tst_fuzzy` (12
  slots): hand faces of the frozen law, the pair-bonus two-sided
  reading, the lex-earliest tie class, the ß seam, the astral legs,
  and the 40 000-pair fixed-seed (0xC0FFEE) pair vs a brute-force
  full-enumeration reference — ZERO mismatches, 513 tie-class legs
  (never vacuous), plus a third-mechanism self-consistency leg
  (reported vector embeds the needle; its total recomputes to the
  reported score). `tst_search` 20 slots (`listModeFaces`: hand-pinned
  walk order, names-never-content, budget/synchronous-root/cancel/
  reentry, the both-ways contract audit). `tst_ide` 19 slots (eight
  new — pool/rank/activation/refusal/truncation/seam/palette/chords).
  Shake: `search|ide|fuzzy` under `--repeat until-fail:10 -j8` + 10
  standalone runs each — ZERO flakes.
- THE `tst_lsp` STARVATION HOLE, FOUND AT THIS CLOSE AND FIXED HERE
  (the 1.14 fold-liveness precedent's shape): the first 1.16.0 full
  ctest crashed `tst_lsp` ONCE (SEGFAULT) inside the window where the
  container wheel build was oversubscribing the host; 10 standalone +
  10 ctest until-fail reruns on the idle box were green, and an
  INTENTIONAL oversubscription repro (8 busy loops on the 12-core box)
  failed `lspCapabilityRegistryAndApplyEditDoor` CLEANLY (not segfault)
  — exposing the slot's own connect-order hole: the `hoverFlips`
  recorder connected AFTER the ready QTRY, and the starved batch can
  deliver the initialize response AND both registration rounds in ONE
  readyRead pass, flipping hover on/off BEFORE the recorder exists (the
  post-start fresh-registry pin moved to the synchronous point right
  after `start()` RETURNS, where no event loop has run). After the fix:
  the WHOLE `tst_lsp` binary passes TWO rounds under the same
  oversubscribed load (101 PASS, exit 0) plus idle runs. The SEGFAULT
  tail itself stayed unreproduced at 20+ idle repeats and is recorded
  as-is; the removal of the slot's pre-recorder race closes the one
  known trigger the loaded repro gave.
- The DP told its own mistakes on the way (PLAN record): a prefix-
  optimal reconstruction that is FALSE as a proof ("ab" in "aab"), a
  step-0 adjacency slip and a sentinel-identity slip — all caught by
  the brute-force pair before any pin was trusted; the first driver's
  hand-guessed "expected" scores were wrong, and the reference stood
  as the oracle (hand-computed tables are claims; the reference
  decides).

### Meta
- Package literals 1.15.0 → 1.16.0 (the single-car close per the Gate
  rhythm). The GLUE shelf does NOT bump (1.2.0 stands): nothing
  shelf-visible — the widenings ride `qmn::search` (unbound) and the
  new `qmn::fuzzy` (not crossing the wheel), and NO view or glue door
  changed, so the close `--codegen` audit expects a ZERO-delta
  rejected-log against the 1.15.0 baseline (recorded below).
- The WHEEL half rode whole: the container rebuilt/repaired
  `qmn_native-1.16.0-cp310-abi3-manylinux_2_34` (smoke + parity green,
  the one-Qt maps check with the `libQt6*` delta EMPTY); the
  `--codegen` audit rode the BOTH-WAYS diff against the archived
  1.15.0 rejected-log set: **1824 lines, ZERO delta** — no door
  silently crossed, none silently dropped (the car touched no bound
  type, and the audit says exactly that). pydemo's fourth literal
  moved to the 1.16.0 wheel and its headless close-ritual smoke ran
  green. The packaging smoke re-run at the bumped literals:
  `cmake --install` ships the NEW `qmn::fuzzy` export
  (`fuzzy/FuzzyMatcher.hpp` installed, the target in `qmnTargets`) and
  the widened `qmn::search` header, and `examples/consumer`
  configures, builds and runs its no-spawn smoke clean.
- GATE 4's LEDGER worked again on its second car: catch #2 (no file-
  pool enumeration face) was FOUND by quick-open living on the exported
  surface, WRITTEN before the impossible-query workaround, and CLOSED
  additively in the same car. The remaining planned seeds ride
  unchanged: `LspHub::requestDocumentSymbol` (I3), the
  `requestWorkspaceSymbol` decision MOVED with the symbol-quick-open
  record to I3 (decided at I2: not shipped, the door belongs to the
  LSP-depth car), the M5 gutter-kind check (I5) and the read-only
  editor-mode question (I4) — none asked yet.

## [1.15.0] — 2026-11-28 — GATE 4 cars I0+I1 CLOSED — the IDE dogfood train opens: `qmn-ide-demo` living ONLY on the exported surface, the QtCore-only `src/search/` library, and LEDGER catch #1 found and closed in the SAME car

### Added
- **The IDE pair** (car I0): `qmn-ide-demo` — the repo's SECOND full
  app, and the gate's whole point: it consumes ONLY the exported
  surface (`qmn::view` + `qmn::glue` + `qmn::search`, all through
  public doors; its header knows the shelf and the engine only behind
  forward-decls). The shape mirrors the demo pair in kind: the window
  compiles into the `qmn_ide_app` STATIC lib and `ide_main.cpp` is a
  thin main, so `tst_ide` drives the exact doors the dock widgets
  call, offscreen, and NO dialog is ever exec()ed.
  The doors: `openProject(dir)` (ONE door carries the tree root, the
  session's workspace root and the `.qmn/lsp.json` fold — the demo
  set its root at the first openPath because it had no project
  concept; the IDE knows the root EARLIER), `openFile(path)` (a
  failed read is false + the non-modal status-bar message, the
  demo's drivability law), and the CLI face: one positional
  DIRECTORY, a FILE root refuses LOUD (stderr + exit 1, measured at
  the smoke), `--exit-after-ms` headless door, `--lsp` OFF by default.
- **The ONE-tab law** (the deliberately first real pressure point):
  the IDE keeps ONE tab per path — re-opening a path FOCUSES the
  existing tab (never a second tab, never a second registration), and
  a LEXICAL variant of the same path (`dir/./file`) focuses the same
  tab (the tab key is the normalized absolute path). `tst_ide` pins
  the tab-count + focus-message face, plus the close→reopen face (the
  session drop rides `closeTabAt`, so no registry squatter is left).
  The sketch's "one registration, one `didOpen`" registration pin
  stays tst_glue's JOIN turf — the IDE offers no second-VIEW face yet,
  and an observation door the app itself does not need was NOT added.
- **`src/search/` — the first new layer since Gate 2's five** (car
  I1, the promotion law's BORN-HEADLESS exception): QtCore ONLY,
  export set `qmn::search` (a REAL export like core — NOT the
  link-only internal_diff mechanism; the IDE app IS the consumer and
  links it directly). Pure faces `Engine::queryRefusal/scanText/
  scanFile` + the paced `SearchSession` walk (`start/cancel`, 8 files
  per zero-timer tick — a big tree never freezes the UI), results
  over SIGNALS (car E's law: `fileMatched/fileSkipped/progress/
  finished`, every record a plain-Qt struct — wrappable by Shiboken
  from birth, though the wheel crossing is NOT taken until a Python
  consumer asks). The frozen stop-face prefixes: `""` = completed,
  `"query: …"`, `"root: …"`, `"cancelled"`, `"budget: …"` — a
  cancelled walk never retracts the partial `fileMatched` signals and
  never poses as a clean zero-hit success. REFUSAL faces (bad query,
  bad root) emit `finished` SYNCHRONOUSLY inside `start()` — the
  connect-before-start law, car E's mechanism, now WRITTEN AT THE
  DOOR. The walk contract: dot-hidden entries and the `.git` subtree
  default-skipped (their un-skipped faces are doors), a NUL in the
  first 8 KiB = Binary, stat-first 5 MiB cap = TooLarge, maxDepth,
  the 200 000-file budget; per-directory entry order is the engine's
  own CODEPOINT sort (locale-independent — the locale-aware
  `QDir::Name` sort is NOT it).
- **The wholeWord SLIDE law** (caught at writing time, kept as a
  named tripwire): the non-overlap law binds ACCEPTED matches only —
  a REJECTED wholeWord occurrence SLIDES one position, it never skips
  past its window ("a.a" over "xa.a.a": the occurrence at 1 has a
  dirty left boundary, the nested one at 3 is CLEAN; slide answers
  exactly 3-6, jump-past-window answers ZERO). Three mechanisms — the
  fixed-string `indexOf` loop, the regex lookaround-wrap face (PCRE
  slides lookaround-failed starts itself), and the naive reference's
  manual slide loop — one answer: `tst_search::wholeWordNestedSlide`.
- **The Find-in-Files panel** (car I1's half in the IDE): query row +
  case/whole-word/regex toggles, the results tree (file groups, one
  leaf row per MATCHED LINE, the label shows the line 1-BASED while
  the engine row is 0-based), and row activation opens-or-focuses the
  file and reveals caret + selection on the match through the PUBLIC
  view doors. The panel refuses LOUD with no project open (never a
  silent zero), and its Russian summary carries the engine's MACHINE
  reason verbatim inside the human text (refusals, budget, cancel —
  the panel never erases the truth the engine told). Read doors
  `searchSummary/searchResultRowCount/searchResultFileAt/
  searchResultLineAt` are the tst_ide observation channel —
  panel-level doors; the engine keeps NO row-flattening concept.

### Changed (recorded widenings, not redefinitions)
- **LEDGER catch #1 — `CodeEditor::setSelection(anchor, caret)` went
  PUBLIC.** The panel's reveal hit the first REAL API hole: the
  frozen public surface carried only `selectAll`/`clearSelection`
  plus the M11 a11y text-interface channel for programmatic
  selection. The hole went into the LEDGER before any workaround, and
  the a11y-driving workaround was NOT taken — the fix landed the same
  car as an ADDITIVE widening: the raw door the a11y bridge and the
  diff machinery already route through became public, contract
  written at the declaration (both ends clamped through `clampPos`,
  reversed ends legal because read/draw sort, the SECOND argument is
  the CARET — `position()` returns it; D1 single-caret law: extra
  carets cleared; any edit chain broken; `cursorMoved` +
  `selectionChanged` fire on EVERY write, the collapse face
  included; the view scrolls itself). Tripwire:
  `tst_codeeditor::programmaticSetSelectionDoorReveals`. Wheel face:
  plain-Qt-typed on an ALREADY-bound class — m7's precedent, NO
  three-copies edit; the close `--codegen` run's rejected log carries
  NO new line (the set rides the 1.13.0-baseline archive diff), and
  the repaired wheel's presence check is recorded below.

### Tests & ritual
- ctest GROWS to NINE entries: `search` GUITLESS (the layer is
  QtCore-only — no QT_QPA_PLATFORM story) and `ide` OFFSCREEN. PLAN's
  I1 DoD said "8 entries" — a COUNT slip in the plan (the head rode
  7); the record says nine, all green.
- `tst_search` (guiless, 19 slots): the FIXED-SEED (0xC0FFEE) corpus
  paired against a NAIVE per-position reference — the wholeWord-regex
  face pairs two DIFFERENT mechanisms (the engine's lookaround-wrap
  vs the reference's raw-iterator + manual boundary check + manual
  slide; their agreement is the pin); astral-column UTF-16 legs (the
  tree-sitter-2× trap's sibling class); the walk-contract faces; the
  cancel leg's honest "cancelled"; the synchronous refusals + the
  reentry law (a running() start emits NOTHING); scanFile≡scanText
  face-agreement; and a generator slip (18 corpus files once hid
  behind ONE path) tripwired by the exact reference-walk count.
- `tst_ide` (offscreen, 11 slots): project round-trip, tab/language
  faces, the failed-open face, one-tab + close/reopen, the panel rows
  (engine walk order, out-of-range honesty), the reveal (caret at the
  span END, selectedText == the needle), the refusal and cancel
  faces, and the `--lsp` slot mirroring tst_demo's law whole — the
  ONE hub slot opens only UNCLAIMED languages, nothing ever spawns.
- Shake (the event-loop-paced class): `search|ide` under
  `--repeat until-fail:10 -j8` plus 10 standalone runs of each —
  zero flakes.
- The measured perf record (NEVER a wall-clock pin — ctest pins the
  CAP faces): `tools/bench_search.cpp` (the bench_model precedent) —
  generated seeded corpus (500 files ≈ 16.3 MB UTF-16): BEST of 3
  paced walks **81 ms** (162 µs/file, 449 566 spans reported), pure
  `scanText` **73 ms**; the repo's OWN tree smoke: **142 ms** best of
  3, 1510 files scanned / 368 skipped / 16 241 matches, pure face
  53.6 MB in 80 ms — a snapshot of one day's tree, NOT a pin. Its
  link needs `-fPIC` (the trap line rides the tool header and
  AGENTS): this TU destructs inline QByteArray temporaries, and the
  direct PC32 reference to Qt's PROTECTED `QByteArray::_empty`
  becomes a copy relocation the PIE linker REJECTS — the bare
  bench_model recipe does not ride on that luck.
- The WHEEL half of the close ritual (the class the 1.9.0 close forgot):
  the container rebuilt + repaired `qmn_native-1.15.0-cp310-abi3-
  manylinux_2_34_x86_64` and the smoke/parity legs ran green (the
  one-Qt maps check included — the `libQt6*` delta stayed empty), the
  `--codegen` rejected-log set rode a BOTH-WAYS diff against the
  archived 1.13.0 baseline: **1824 lines, ZERO delta** — no new silent
  drop, and `setSelection` in particular is WRAPPED (presence +
  behaviour checked LIVE against the REPAIRED wheel: `hasattr` true and
  `setSelection(TextPosition, TextPosition)` produced the expected
  selection through the wheel). pydemo's fourth literal moved to the
  1.15.0 wheel and its headless close-ritual smoke ran green.

### Meta
- The package literals (root `project(VERSION)`, `pyproject.toml`, and
  the pydemo wheel path-dep) all rode 1.14.0 → 1.15.0 in ONE commit
  (the two-literals law + the wheel-half fourth). The GLUE shelf did
  NOT bump (1.2.0 stands): nothing shelf-visible changed — the widening
  is a VIEW-package door, an additive MINOR for the wheel because the
  already-bound `CodeEditor` grew a callable.
- GATE 4's LEDGER worked as designed on its first car: a hole was FOUND
  by the app living only on the exported surface, WRITTEN before the
  workaround, and CLOSED additively in the same car. The next planned
  entries ride as seeds only: `LspHub::requestDocumentSymbol` (I3),
  `requestWorkspaceSymbol` (decide at I2), the M5 gutter-kind check (I5)
  and the read-only-editor-mode question (I4) — none asked yet.

## [1.14.0] — 2026-11-26 — GATE 3 car S1 CLOSED — the demo grows into the live showcase IN PLACE: the diff trio + F7 chords, the grammar door, typed DAP controls, and the `--tour` pin table

### Added
- **The diff door** (machine S1-1): `MainWindow::openDiffPair(a, b)`
  opens the trio — original | modified | side-by-side diff, FOCUS on
  the diff tab — and the pair of nav chords lands on the view: F7 /
  Shift+F7 walk hunks in diff mode through the existing
  `CodeEditor::nextChange`/`previousChange` doors (strict-edge, NO wrap
  at either edge — the same semantics M10 pinned at the door level, now
  pinned through the key; Ctrl/Alt masked out, an honest no-op outside
  diff mode). CLI `--diff A B` rides a raw-argv PRE-SCAN (Qt6
  `QCommandLineParser` value options never collect two tokens —
  measured on 6.12), and a mis-shaped pair fails loud on stderr + exit
  1. A failed read of either side opens NOTHING (no half-pair).
- **The grammar door** (machine S1-2): demo doors `loadGrammarLibrary`
  + `setLanguageForSuffix` rebind a suffix to a compiled parser
  library at run time (the runtime-extensible registry, 1.8.0 sliver),
  and CLI `--grammar` (+ `--grammar-id/-symbol/-lang/-query/-suffix`,
  zipped by occurrence — one value per flag per occurrence) drives it
  headless. A bogus library REFUSES loud (exact status-bar refusal,
  registry unmoved), and the stem-derived symbol default
  (`tree_sitter_<libname>`) failing is ALSO loud (exit 1) — a silent
  companion drop flips the positive leg on its own.
- **The typed DAP control doors** (machine S1-3): `DapHub` grows four
  plain-typed bool doors — `continueDebugging()` / `stepOver()` /
  `stepIn()` / `stepOut()` — the answer-door precedent's siblings: the
  wheel drives a session WITHOUT ever touching the unbound `DapClient`
  (the raw `request()` route stays C++-only). Shared gate `threadControl`:
  Ready AND the LAST `debugStopped` named a thread (control requests
  are per-thread — the single-thread v1 shape), and the thread memory
  RETIRES on a `continued` event or any session end, so pressing before
  the first stop or after a continue returns false without touching the
  wire; the wire shape stays byte-unchanged (fire-and-forget through
  `request()`, the client still never sends event frames). Demo doors
  `debugStep`/`debugContinue`/`debugStop` + CLI `--debug-*`: the ride
  QUEUES through a 300 ms beat (the session is event-paced — flags
  WITHOUT `--dap` print a refusal to stderr and exit 1).
  `tests/dapfake` grew the `steps2` mode: one hit on line 3 of a six-
  line doc, threadId 7, and the walk next → stepOut → next-pause →
  next-past-EOF → continue-with-a-live-terminate-arm, with `x = 42` +
  decoy variables as the far-side witnesses.
- **`qmn-demo --tour`** (machine S1-4): the scripted SHOWCASE TOUR — a
  14-row pin table (`PASS/SKIP/FAIL n: leg — detail`) over a FROZEN
  built-in corpus (`tour.py` 5 lines + the diff pair + `demo.c`),
  exiting NONZERO at the FIRST failed pin, prints skips AS skips, and
  exits 0 otherwise. Legs: corpus/boot/model (edit + undo byte-
  identical), the golden 15-span python highlight table (exact), the
  diff trio + F7 walk (exact hop table), the grammar door's before/
  load/refusal faces (spans EQUAL the golden table), a settings
  round-trip through the UNCHANGED 15-knob surface (baseline restored),
  clangd and the live lldb-dap/gdb legs PRESENCE-shaped (exactness
  stays owned by `probe_clangd.sh`/`probe_dap.sh`), and the dapfake
  leg's BYTE-EXACT status sequence (including the refusals and the
  disarm), band/caret/dots `{2,6}` verbatim past EOF and the first-
  wins hint ` = 42`. Fixture resolution = build-tree guess relative to
  the executable + `QMN_TOUR_*` env + ≤3 positional tail paths; a
  NAMED-but-missing fixture/adapter is LOUD (stderr + exit 1) while an
  empty discovery SKIPS honestly — `QMN_TOUR_NO_LIVE_DAP=1` prints the
  honest "scoped off" reason, never "not found on PATH" on a host that
  HAS the binary. The tour is a LIVE ritual, NEVER a ctest entry, and
  `Qt6::Test` never links into `qmn_demo_app` (waits ride the tour's
  own spin helper; keys ride raw `QKeyEvent`s).

### Fixed
- **A PRE-EXISTING tst_lsp flake, caught during S1 verification**
  (test-only; no shipping code touched):
  `hubViewHandoverKeepsWireFeedsAndMarksStanding`'s last liveness leg
  sampled the `foldingRange` request count the instant the syncer's
  version bump landed — but the fold feed re-arms at 300 ms while the
  syncer flushes at 400 ms, giving the fakeserver's stderr echo only
  ~100 ms of event-loop windows to arrive. Measured 6/30 isolated
  failures at v1.13.0 AND at the pre-fix head (throwaway baseline
  worktree — the flake PREDATES S1). The pin now WAITS for the
  far-side witness (this slot's own idiom two legs up): 0/30
  isolated after, and the `-j7 --repeat until-fail:3` full-suite
  stress — the load that surfaced it — came up 7/7 three times.

### Tests & ritual
- `tst_codeeditor` 293→294 (the chord slot), `tst_dap` 42→43 (the
  typed-door wire gate), `tst_demo` 14→23 (two slots per door + the
  tour's two). ctest 7/7 green on the shipping run plus the stress
  passes above.
- The tour faces, all MEASURED: offline CLI face 14 rows / 11 PASS +
  3 SKIP / exit 0; the LIVE host face (clangd 23.1.5 + lldb-dap +
  gdb) rows 1–11 PASS — clangd claimed `demo.c` and answered 3
  diagnostics after `bad(` — and row 12 FAILs with the adapter's own
  face (`пуск отклонён` = ENOEXEC: the auto-start launches `tour.py`
  ITSELF, no shebang, no exec bit; owner-accepted — exact live DAP
  pins stay `probe_dap.sh`'s), exit 1; the named-bogus-fixture face
  FAILs at row 7, the named-missing-adapter face exits 1 BEFORE any
  printed row (both pinned as tripwires by
  `tourCliDoorFailsLoudOnBadTailAndMissingNamedAdapter`). `tst_demo`'s
  `tourTableRunsGreenMinusTheServerLegs` (LAST slot — the process-wide
  grammar registry means the before-face needs `pyext` absent) pins
  the 14 frozen row prefixes, the golden table, the diff hop detail,
  the dapfake witnesses, the forced-off SKIP reasons and the teardown
  (`EQUAL the golden table`, `baseline restored`, `tab count 0`).
- The WHEEL half of the close (the 1.9.0 lesson): wheel 1.14.0 rebuilt
  + repaired (`manylinux_2_34`) + smoke + qtmonaco parity green in the
  container; the `--codegen` audit diffed the glue drop-SET against
  the archived 1.13.0 log — 44 glue lines, SET diff EMPTY, and the
  four new hub doors ABSENT from the log (they crossed; no drop the
  log does not show crossed by accident); the doors' PRESENCE on the
  shipped wheel probed Python-side, not assumed; pydemo's wheel-version
  path-dep re-pointed (the fourth literal) and the headless pydemo run
  green (`QT_QPA_PLATFORM=offscreen uv run main.py --exit-after-ms
  400`, exit 0).

### Meta
- Package literals 1.13.0 → **1.14.0** (`CMakeLists.txt` +
  `pyproject.toml`); shelf `QMN_GLUE_VERSION` 1.1.0 → **1.2.0** — the
  second shelf bump, MINOR: S1-3's four doors are additive, Python-
  visible growth riding the ALREADY-bound hub class (m7's precedent:
  no new record type, the three-copies lists untouched).
- Showcase rule held: NO second binary — S2 (pydemo) re-declares the
  frozen corpus + golden-table literals as Python literals and the two
  printed tables get diffed leg-for-leg at S2's close.

## [1.13.0] — 2026-11-25 — GATE 3 car E (wheel-2) CLOSED — DapHub across the wheel, the DAP alias fan-out, and the three answer doors

### Added
- **The DAP alias fan-out** (car E machine E1, killing the divergence car D
  recorded by name): `ProjectSession::editorsForUri(uri)` — every live
  view of the registered document, owner first — is the DAP decoration
  resolver, so breakpoint dots, dap diagnostics, the stopped band and the
  value hints land on EVERY view of the document (the hint math runs once
  per stop, one resolved list feeds every view). The DAP CARET stays
  OWNER-only (`setPosition`): a stop must not yank the caret of a view the
  user is typing in, and after an owner-death handover the next view owns
  the caret.
- **`qmn.DapHub` crosses the wheel** (machine E2): the shelf's third
  member joins Python — PUBLIC ctor, nine signals, the breakpoint doors,
  `isDebugging`/`isReady`/`adapterCapabilities`/`breakpointMap`/
  `requestedBreakpoints`, `startDebugging`/`configurationDone`/
  `terminateDebugging`/`stopDebugging` — and it needed NO new record type
  (both its structs are private), so the three-copies lists each grew
  exactly one entry. The new container crossings are smoke-pinned, not
  assumed: `QVector<int>`↔`list`, `QMap<int,int>`↔`dict`,
  `QJsonObject`↔`dict`, and `editorsForUri` OUT (type absence — always one
  element in Python while the attach ctor stays `remove="all"`).
- **The three ANSWER doors** (machine E3) — the plain-typed way back for
  the relays the wheel can see: `LspHub::answerShowMessageRequest(spec,
  id, actionItem)` resolves through `clientForSpec` (a READ — an answer
  door that lazy-spawned a server it was only replying to would be its own
  bug class, pinned by `showMessageRequestAnswerDoorRefusalsHaveNoSide
  Effects`), and `DapHub::answerRequest(id, body)` /
  `DapHub::answerRequestError(id, code, message, data = Undefined)`
  answer or fail a relayed reverse request from Python; the error door
  carries the WHOLE DAP error table (`code`→`error.id`,
  `message`→`error.format`, object `data` merges — pinned far-side by
  dapfake). First-answer-wins stays the RpcClient rule: the bool says THIS
  call was the answer; the client's Null/"not handled" default still
  covers apps that never call these. `LspClient::respondShowMessage
  Request` widened `void`→`bool` to let the shelf report honestly;
  `respondApplyEdit` stays void and NO applyEdit twin was added (the
  shelf's own applier self-answers; a second answer frame is
  far-side-invisible through the erase-once table anyway).

### Fixed
- **The reason-string capture-order defect** (machine E2, caught by the
  WHEEL smoke, invisible to every ctest slot): both `LspClient` and
  `DapClient` built their FAILED reason as `"<arm>: <transport issue>"`
  with the capture slot connected BELOW the `new RpcClient(...)` line —
  the client's own ctor slot runs NESTED inside the same emission, so the
  capture was SECOND and the reason arrived with an EMPTY tail while
  `!isEmpty()` pins passed on the bare prefix. The capture is now
  connected BEFORE the RpcClient exists, the pins spell the whole stable
  half plus the presence of the Qt half, and `DapClient::errorKindName`
  grew the missing `ServerDied` case (`transport closed: ServerDied:
  process exited with code 7` — the same vocabulary as LSP's).

### Tests & ritual
- tst_dap: the alias fan-out pair (dots/diags/collapse over two views,
  the edit burst ONE `editConn` per uri), the stopped-feed fan-out +
  caret-owner-only pin, the shelf-driven reverse race
  (`dapHubAnswerDoorWinsTheReverseRaceAndTheShelfStands`) and the whole-
  error-table leg (`dapHubErrorDoorTravelsWholeErrorTable`); the
  no-session sweep grew both answer-door `false` legs. tst_lsp: the
  `showMessageRequest` battery answers through the SHELF door (first
  `True`, second `False`, exactly one accepted answer far-side) plus the
  no-spawn refusal slot. dapfake: no new mode, but `reverse`'s
  `startDebugging` arm grew an `error.id == 9001` discriminator
  ("hub-answer-refused", object data `appId == "daphub-door"`) auditing
  the whole error table end-to-end, and a disconnect audit (bailing
  before step 2 exits 2 — the far side now REJECTS an incomplete battery).
- The wheel smoke grew the answer-door legs (E4): `hasattr` + honest
  `False` probes for unknown spec / registered-but-never-started spec /
  no-wire / dead-session (the dead-session leg provably pins the
  CLIENT's `!session_` guard — the hub keeps `client_` after a session
  dies), and the plain 3-arity `answerRequestError` call proves Shiboken
  carried the defaulted tail itself (no shelf overload pair was needed —
  the pre-authorized fix was never triggered).
- The LIVE DAP wheel ritual ran (E4, scratch script, pydemo venv, both
  adapters, lldb-dap FIRST then gdb `-i=dap`): the five PLAN-pinned
  anchors held on the live wire — Ready (28 / 26 caps fields),
  `setBreakpoints [4]` answered `{4: 4}` with the verified dot at model
  line 4, `debugStopped("breakpoint")`, the caret feed agreeing,
  `stopDebugging` riding `sessionEnded`. Honest printing kept: NEITHER
  adapter relayed a reverse request that session, so the answer doors'
  live reverse leg DID NOT RUN — dapfake stays their far-side oracle.
- The close ritual: ctest 7/7 at the bumped head (101.70 s); the
  packaging smoke grew the three answer-door reads through the INSTALLED
  shelf (the LspHub leg re-pins `clientForSpec("clangd") == nullptr`
  right after the door call — the installed door does not spawn either);
  container `--codegen` exit 0 (glue drop set 34 `LspHub` + 1
  `ProjectSession` + 9 `DapHub`, ZERO rejections for the new doors, the
  wrapper-TU list byte-identical to the pre-close baseline); full
  pipeline and `--wheel` both exit 0 — `qmn_native-1.13.0-cp310-abi3-
  manylinux_2_34_x86_64.whl` rebuilt/repaired/smoked/parity-green (Qt
  delta `[]`, 28 `text_changed` announcements); pydemo re-pointed at the
  new wheel, lock re-resolved (the wheel-hash trap again), headless run
  exit 0, NO new demo door this car (the mirror doors are S2's);
  `tools/probe_dap.sh` PROBE-RITUAL-OK, 7 steps both adapters agreed
  (lldb-dap 28 caps / gdb 26 — the same counts the wheel ritual read);
  `tools/probe_clangd.sh` PROBE-OK 11 steps on clangd 23.1.5 as a
  REGRESSION guard only — none of its steps touches the answer door, so
  the fakeserver's `MSGREQ` markers stay that door's only wire proof.

### Meta
- Both package literals bumped 1.12.0 → 1.13.0 in the close commit, and
  `QMN_GLUE_VERSION` rode 1.0.0 → 1.1.0 — the FIRST shelf bump, and the
  rule that made it legal (post-G3 the shelf is wheel-visible: additive
  Python-visible growth is a MINOR bump riding a package close) was
  written into the comment at the bump site and into AGENTS. The "16
  glue drops" figure was read against the archived logs and named what
  it always was — a SET name, not a line count (34 + 1 + 9 at this
  close, 17 public `LspHub` doors among them); the forward-looking
  sentences in PLAN and AGENTS now carry the real figures while the
  historical close records keep their set-diff wording. Car E lands as
  ONE commit (the owner's call — the car's design record never reached
  git history, so record + code + close ride one commit, unlike car D's
  two-commit shape) plus the annotated tag `v1.13.0`.

## [1.12.0] — 2026-11-23 — GATE 3 car D CLOSED — any number of views over one document

### Added
- **The attach ctor** (the car's ONLY public widening):
  `CodeEditor(qmn::view::CodeDocument* document, QWidget* parent = nullptr)`
  builds a SECOND (or third…) view over an existing document. Attach is a
  CTOR FACT — `buffer_` is a reference member, so there is no attach/detach
  door and a view never switches documents. LIFETIME IS THE CONTRACT: the
  document must outlive every view of it (recorded in `CodeDocument.hpp`,
  pinned in `tst_codeeditor`'s death slots; the legal extension for moving
  ownership around is `document()->setParent(...)` before a view dies).
  Shared text, shared undo stack, per-view caret/selection/scroll/clip
  board/find state/popups. Python: `remove="all"` in the typesystem — an
  honest absence, since the wheel has no consumer-owned `CodeDocument()`
  either and a garbage-collected owner would decide the lifetime contract
  badly (opening the door is a later car's lifetime-pin question).
- **The core's single edit observer became a LIST** — `TextBuffer` now keeps
  an observer vector behind `addEditObserver` (returns a stable token),
  `removeEditObserver(token)`, `clearEditObservers()`, and
  `notifyEditObservers(ev)` fans out in slot order over a snapshot, so an
  observer that unsubscribes mid-notification is inert (`setEditObserver`
  keeps its v1 reading — install ONE observer, replacing the whole list —
  but nothing in the library calls it any more: the document and every view
  land on `addEditObserver` with their own token). The v1 one-slot rule is
  what made a second editor over one buffer a SILENT HIJACK: the newcomer
  stole the slot and the old owner stopped hearing its own text. Core stays
  QtCore-only; 6 new `tst_textbuffer` property pins (order, token stability,
  mid-notification mutation, re-entrant mutation firing a nested event).
- **The document is the multiplexer.** Every `CodeDocument` installs its own
  core observer slot and RE-ASSERTS it as the buffer's LAST slot whenever
  another observer lands; each attached view registers a per-view pass
  (highlight/fold/wrap/diff/a11y) ahead of it. Per mutation: [view passes in
  attach order] → (`modificationChanged?`, `editApplied`, document
  `textChanged`) → each view's own `textChanged` tail. One trio on the wire
  per mutation, however many views share the document, and for ONE view the
  v1.11 order is byte-identical — the whole pre-car-D suite is the
  tripwire. `setText`'s replace machinery brackets the mutation with
  `beginReplace()/endReplace()` and the mux defers the trio past the hooks
  (the replace exception: still EXACTLY ONCE, no stale-state window).
- **The origin tag** (machine D3): every text-mutating `CodeEditor` door
  wraps its action in a nestable `beginAction/endAction` bracket, so the
  document knows WHICH view authored the in-flight mutation. A view that
  did not author it maps what it maintains instead of running the self path
  (caret, selection, folds, wrap, diff state, and the accessible
  deleteText/replaceText door), and at action END every view diffs its own
  undo/redo MARK stacks against the buffer and aligns them — the frame-
  pairing knot the record reserves. A missed tag reads as a foreign edit
  and double-shifts a caret: LOUD, not silent.
- **ONE tree-sitter parse per document** (D4): the document owns the lazy
  shared `HighlightEngine` (`setLanguage` is the ONLY creator,
  `existingParse()` reads and never materializes). Language is document
  state, last-writer-wins, while `LanguageProperties`/tab-stop overrides
  stay per-view. The engine's viewport is a per-SURFACE SET
  (`setViewport(const void* key, …)` + `dropViewport`): the parse window is
  the monotone bounding-box union of the live surfaces, so two views at
  opposite ends of a big file parse both halves and ONE reparse serves both
  views per keystroke. The diff original's `origHighlight_` relay engine is
  GONE — the chrome borrows a window into the original document's own
  engine, and a caller-supplied original that carries no parse inks PLAIN.
- **Document-scoped LSP glue** (D5): one `LspHub` registration per uri
  carries a VIEW LIST. `openDocument` for a second view of a registered
  document is a **JOIN** — the list grows, that view's caret/accept/mouse
  taps connect, the fold/hint/pull feeds re-arm (the join is an open edge,
  so a joined view is painted without waiting for an edit) — and the WIRE
  sees nothing: no second `didOpen`, no second syncer, no version-stream
  restart. Every fold/hint/diagnostic paint and every hub-driven popup
  dismissal fans out over the list; `syncerFor`/the feature doors/
  `saveDocument` resolve through ANY view; an EMPTY uri on a registered
  document resolves to that registration's key (never a minted `untitled:`
  fork). `ProjectSession` keeps ONE entry per uri with the same alias rule
  (`documentOpened` deliberately does NOT re-fire for a joining view — a tab
  strip rides document-opened), the squatter refusal intact, plus the
  mirror-half refusal for a document already registered under another uri.

### Changed (recorded widenings, not redefinitions)
- Hub-driven dismissals (`setPopupTriggers(…, false)`, a document teardown
  with live views) close the popups in EVERY view of the document — leaving
  one view showing an orphan the wire can no longer update was the worse
  story. Popup-OWNER state (the arm bit, the three debounces, the pending
  asks, the interaction anchor) stays per-document; the POPUPS stay
  per-view and follow the view that MOVED. The mouse-dwell no-refire pin is
  read SAME-view-only (one popup per view, so a second view dwelling at the
  same point owes its own), and the `workspaceConfiguration` re-push stays
  OWNER-only (the buffer is per-view).
- A push-published diagnostic report is remembered on the registration and
  REPLAYED onto a joining view (`publishDiagnostics` has no ask to re-send,
  so a join could not otherwise catch up). The M8 stance that a close never
  wipes published marks survives, now in every view; a PULL set is still the
  hub's to clear.
- DAP divergence, recorded on the door (`DapHub::editorForSourcePath`): a
  breakpoint asked from EITHER alias view resolves (uri → document
  identity), but the door returns the OWNER view, so the gutter dots paint
  there only — DAP's decoration table has no per-uri fan-out door, and
  alias painting is car E's question.
- `CodeEditor.hpp`'s diff-mode contract was stale in two places and now
  tells the truth: the "(the one editor per document contract untouched)"
  parenthetical is gone (car D replaced that rule), and SOFT WRAP IS LIVE
  inside diff mode (car B's weighted row axis — the header still claimed it
  inert while the `DiffState` doc said otherwise).

### Fixed
- **The frame trap in the D3 foreign-edit mapping** (caught in D3's own
  debug run and named in the code comment at the site): mapping a bystander's
  caret/selection through a foreign mutation must not resolve a PRE-op
  position against POST-op text. `offsetOf` happily resolves a stale line
  number by CLAMPING it, so a foreign whole-line delete mapped a bystander
  below the edit onto offset 2 and landed its caret at {0,0} instead of
  lifting it one line. The fix is the armed pre-action frame expressed as
  OFFSETS (the only frame in which the pre-op positions are honest), then
  pure offset algebra on the event. Pinned by
  `foreignLineDeleteLiftsBystanderCaretAbove` and
  `foreignLineDeleteClampsBystanderSelection`.
- **The hub's `resolveUri` minted a SECOND `untitled:` key** for the second
  view of an untitled document, putting a second `didOpen` for ONE document
  on the wire (and a second version stream). Found by the join's far-side
  frame count, not by a client-side assertion: the fix is a leg BEFORE the
  `documentUri`/`untitled:` legs that resolves an empty uri to the existing
  registration whose document is this one.
- **The lazy-parse boundary, now a discipline instead of a guarantee.** The
  pre-car-D engine always existed, so every "there is no parse yet" path was
  new territory: each engine READ (`indentFoldsActive`, `foldEndForLine`,
  `recomputeFoldables`, `foldLine`, `highlightSpans`) treats a parse-less
  document as GRAMMAR-LESS — never a shortcut that kills the M13 indent fold
  fallback, and never a read that materializes the parse (`existingParse()`
  reads, `ensureParse()` creates). The pre-existing slots that car D had to
  keep green are the tripwire here: `foldMapBasicsIndentMode` (indent folds
  with no language, hence no parse) and `setLanguageUnknownFallsBackToPlain`
  (an unknown language really does drop back to plain text).
- **Language is document state, so the plain-vs-grammar choice is
  last-writer-wins across views** — a second view asking for plain text
  un-inks the first view's grammar, on purpose, and the fan-out repaints
  everyone. Pinned by `sharedLanguageLastWriterWinsAndPropsStayPerView`
  (per-view `LanguageProperties` survive the flip).

### Tests & ritual
- 32 new slots: `tst_textbuffer` +6 (the observer LIST), `tst_codeeditor`
  +19 (D2 attach/lifetime 5, D3 origin-tag and foreign-mapping 10, D4
  shared parse 4 — one counted reparse per keystroke across both views, the
  viewport union, the registry remap reaching one engine), `tst_lsp` +5
  (the far-side fakeserver story: one `didOpen` for two views, one ordered
  version stream whoever types, the server's own `saves` counter for either
  view's save, ask counters ONE per edge not per view, handover keeps the
  wire/feeds/marks standing, popups follow the interacting view and a
  disarm hides both), `tst_glue` +2 (the session alias pair, no server ever
  spawned in that binary). `tst_codeeditor` 291 slots, `tst_lsp` 98,
  `tst_glue` 8; host ctest 7/7.
- One pre-existing slot was REWRITTEN honestly, not deleted:
  `diffOriginalChromeSyntaxHighlight` had encoded the chrome's own private
  engine, which D4 removed; the rewritten pin spells both truths (a
  parse-less original inks plain, an original that a view of its own gave a
  parse inks the syntax through it).
- **Perf A/B on the 61 MiB / 1M-line bench doc** (car-D measurements; both
  cores built by the SAME CMake Release recipe and linked into the same
  bench TU, four interleaved runs each): the pre-car-D baseline (HEAD
  `e6802f8`'s core — the car's only commit so far is the PLAN-only design
  record, so that core IS v1.11.0's — built in a throwaway worktree) mean
  **11.0 µs/op**
  (11.0 / 11.1 / 11.1 / 10.7), `setText` 8.6-9.1 ms; the car D core mean
  **10.9 µs/op** (11.1 / 10.8 / 10.6 / 11.1), `setText` 8.2-9.5 ms, with
  identical piece counts after the run (nodes=29973) — the observer LIST
  (a snapshot-guarded loop where v1 had one `std::function` call) costs
  nothing measurable. The README's worst-edit row now carries a measured
  cause instead of an inherited one: an instrumented copy of the bench
  (argmax index, scratch, not a repo file) shows the ~25 ms spike is
  always **op #0** — the first split of the single loaded piece, whose
  unbuilt-newline-list half-count the `splitChars` comment already
  described (~26 ms).
- **Two build-shape traps found while measuring this**, both recorded so a
  future close does not chase them: (1) hand-invoked archives are a
  different build — a `g++ -fPIC -c` core without `-DQT_NO_DEBUG
  -mno-direct-extern-access` runs the same bench ~5x slower (~55 µs/op),
  and mixing one tree's header with another tree's TU segfaults the bench
  (the include-path slip that does it: `-Isrc` for a foreign `TextBuffer.cpp`);
  (2) an absolute µs/op reading is not a baseline — the same v1.11.0 source
  read 7.2 µs/op in an earlier hand-invoked run of this session and 11.0
  µs/op on the Release build now, and README's ~7 µs row was the v1 freeze's
  reading on a different day. Every perf claim in this repo means an
  interleaved pair from ONE build; the README row now names the day it was
  measured.
- **The README perf row is RE-MEASURED, not re-asserted.** Its rows were the
  v1-freeze readings (~5 ms `setText`, ~7 µs/op) and this runner prints
  ~9 ms and ~11 µs/op — the shape car 0's own record already reported
  (8-10 ms, 11.7 µs/op), so the drift is not car D's. Honest footnote for the
  next close: A/B baselines drift with the machine, not only with the code —
  the SAME pre-car-D TU measured 11.1 µs/op today and 7.2 µs/op in an earlier
  run of this session, which is why every perf claim here is a pair measured
  in one interleaved run, never a comparison against an older close's number.

### Meta
- Both package literals bumped 1.11.0 → 1.12.0 in the close commit;
  `QMN_GLUE_VERSION` stays 1.0.0 (the shelf itself did not break — car D
  widens it additively, and `DapHub`'s only change is a comment on
  `editorForSourcePath`). The wheel half: the container rebuilt the 1.12.0
  wheel, auditwheel-repaired (manylinux_2_34, cp310-abi3), smoke green (one
  `libQt6Core`, one `libQt6Network`) and qtmonaco parity green (28
  `text_changed` announcements); pydemo's fourth literal re-pointed to the
  new wheel path and its headless run green (uv re-resolved 1.11.0 →
  1.12.0 in the install line). `--codegen` re-run: the model is clean, the
  function-modification check passes (the new `remove="all"` rule matches a
  real door) and the rejected-log delta is 11 qmn entries, all private
  seams with deliberately unbound types — the previously-dropped public
  glue surface is byte-identical (the sanctioned `std::function`/
  `qmn::lsp`-typed doors the AGENTS inventory counts) and the four NEW
  `qmn::glue` drops are all PRIVATE `LspHub` helpers (`registrationAt`,
  `interactionView`, `connectViewTaps`, `hidePopupsEverywhere`), so no
  public door appeared or vanished (the honest removal never reaches
  the log at all: `remove="all"` precedes rejection, so the absence is only
  visible AT the wheel, which a container probe against the repaired wheel
  then pins: `CodeEditor(document)` is a `TypeError`, `CodeDocument()` a
  `NotImplementedError`, every other 1.11.0 door byte-intact). The C++
  packaging smoke too: `cmake --install` + `examples/consumer` built both
  smoke binaries against the installed 1.12.0 package. ctest 7/7 in three
  rounds; both live probes re-run at the head (clangd PROBE-OK 11 steps on
  23.1.5, the DAP ritual PROBE-RITUAL-OK on both adapters).

## [1.11.0] — 2026-11-22 — GATE 3 car C (M8b) CLOSED — LSP folds, signatureHelp, inlay hints and pull diagnostics on the shelf

### Added
- **The fold-provider seam in the view** (car C machine C1, the only
  public-surface widening of the car): `CodeEditor::setFoldRanges(
  QVector<FoldRange>)` / `clearFoldRanges()` — installing a server list
  (even an empty one) puts the fold system in SERVER mode: the grammar's
  `@fold` captures and the indent fallback go silent, the LSP owns folds
  ATOMICALLY, never mixed. The door normalizes: clamp to the document,
  drop `end <= start`, sort start-asc/end-desc, one entry per start wins
  by WIDEST end. `FoldRange` joins the wheel as a bound nested record;
  `clearFoldRanges()` hands folds back to the grammar. The nested
  `CodeEditor::FoldRange` record and both doors cross the PySide6 wheel;
  `tst_codeeditor` grew 5 fold tripwires.
- **signatureHelp on the hub** (C2): the 7th `FeatureHandler` door
  `requestSignatureHelp(...)`, fired by the typed `(` and `,` INSIDE an
  open paren (the auto-close-pair press AS the gesture), 150 ms debounce,
  the answer painted in the HOVER popup at fire-time caret — the frozen
  view surface untouched, six-machine popup math reused.
- **foldingRange, wire to seam** (C3): the hub asks
  `textDocument/foldingRange` on open/re-READY, debounced edits and
  explicit refresh; a `FoldingRangeProvider` capability (static or
  dynamically registered) makes the server the fold authority from the
  FIRST answer, an error answer hands folds back to the grammar. The
  dedupe tie IS the view door's WIDEST-per-start rule — one rule, both
  sides of the boundary.
- **LSP inlay hints** (C4): the hub asks `textDocument/inlayHint` for a
  window capped at 2000 lines, concatenates `label` parts, bakes
  paddings as real spaces and feeds the ALREADY-BOUND M5
  `setInlayHints` door — zero new view API. 300 ms refresh, 500-hint
  cap cuts the wire window. The recorded asymmetry with folds: an error
  answer leaves the LAST set standing (no grammar under the hint door to
  hand control back to).
- **Pull diagnostics** (C5): the hub declares
  `diagnostic {relatedDocumentSupport:false}` in `initialize`; with the
  provider advertised or dynamically registered, the hub asks
  `textDocument/diagnostic` (never a `previousResultId` — always a full
  pull) on open/re-READY, didSave and debounced edits at 600 ms, while
  that server's `publishDiagnostics` is DROPPED (one authority per
  document). `kind:"unchanged"` keeps the paint with ZERO door writes;
  `"partial"` is read as a full report (the tolerant read). The push
  route's items and the pull report's `items[]` share ONE decoder — the
  severity/range-clamp/swap discipline exists once. An advertised-then-
  refused pull flips the document back to push for good until an
  open/re-READY edge (no ask hammering). `LspHub::
  diagnosticsFedFromServer` (a new plain-Qt glue door, Python-reachable)
  answers whether the marks on the editor came from the hub's own PULL
  generation — the only marks a teardown or fallback may wipe;
  push-published marks keep the pre-C5 M8 stance (a close never wipes
  them). `textDocument/diagnostic` joined `LspClient`'s registrable set.

### Fixed
- **`client/unregisterCapability` now reads the spec's `unregisterations`
  key** (`LspClient`): it had been reading `registrations`, which made
  every dynamic unregistration a silent NO-OP that still answered null.
  Caught red-first by car C's dynamic pull leg; the fakeserver's own
  battery frame had grown to match the bug and now speaks the spec too,
  so the 9007 battery leg pins the reader from the other side.

### Close ritual — live clangd probe (clangd version 23.1.5)
- `tools/probe_clangd.cpp` grew four car C legs (steps 8..11) and ran
  PROBE-OK twice over against the live 23.1.5: **signatureHelp** names
  `betaFn` and both params at the typed-comma position inside a fresh
  `betaCaller` body, `triggerCharacter ","` riding the context;
  **foldingRange** proved SERVER mode end-to-end — the fed bit true, two
  clangd folds ([3..5] main's body, [8..9] betaCaller's) installed with
  the grammar `@fold` silenced by the C1 seam; **inlayHint** landed the
  `firstArg` param-name hint through the M5 door (zero new view API);
  **pull diagnostics observed honestly** — clangd 23.1.5 claims NO
  `diagnosticProvider` (static or registered), so the pre-C5 push stance
  stands on the live server, the fed bit stays false, zero asks (the
  pull machinery itself is the fakeserver's ctest turf).
- The probe's first signatureHelp answer came back EMPTY and the fault
  was the drill document, not the client: at cpp the unterminated
  half-typed `int rebind = alphaLoc` line swallows the NEXT line's
  `void betaFn(...);` declaration into parser error recovery — hover
  still answers via clangd's name recovery, signatureHelp cannot (no
  real declaration to call). The block now lands before the broken
  line; the leg's step text records the trap.
- `tools/probe_clangd.sh` lost its `-no-pie` (binutils 2.47 REJECTS the
  link outright: copy relocations against Qt's PROTECTED `QString::_empty`
  are non-copyable — and Arch's GCC builds PIE by default anyway, the
  old flag bought nothing) and gained `build/src/dap/libqmn_dap.a`
  (since D3 the shelf PUBLIC-links `qmn_dap`).

## [1.10.0] — 2026-11-22 — GATE 3 car B (M10b) CLOSED — word-level inline diff, the wrap×diff budget math, and the read column that wraps

### Added
- **Word-level inline highlight inside replace hunks** (the first M10b
  machine): `src/diff/WordDiff` — a line PAIR goes in, per-side UTF-16
  span lists come out (deleted-token spans in original coordinates,
  inserted-token spans in modified), plus `changedTokens` (the token
  edit distance, the test oracle). Token grammar: maximal
  `[letter/digit/_]` runs, maximal whitespace runs, every other code
  point its own token; Miller trim then the SAME Myers D-loop as the
  line engine — the kernel moved into an internal shared seam
  (`diff/MyersCore.hpp`, never a public door; the LineDiff suite pins
  the extraction). Spans group per change block, then an absorb pass
  merges whitespace-only gaps (a word move reads as one wash). Per-pair
  cap 256 edits; exhaustion = whole-line spans, valid but coarse.
  `tests/tst_diff.cpp` grew to 25 slots.
- **The inline wash in the view** (no new public door): a sync tail of
  `recomputeDiff` computes the pair spans per replace row; the modified
  window paints the inserted wash, the chrome the deleted wash, under
  the glyphs. Two NEW additive Theme Roles (`DiffAddedWord`,
  `DiffDeletedWord`) — the decoration-role widening is the M5/M10
  precedent, and they cross the wheel as plain enum values of the
  already-bound Theme class (three-copies untouched). Latency guards:
  400 pairs + 150 ms per pass, exhaustion leaves lower rows bare-band
  (the visible top wins first). Tripwires:
  `diffInlineWordWashPixels`,
  `diffInlineWashSkipsPureInsertDeleteRows`,
  `diffInlinePassCapsLeaveLowerRowsBareBand`.
- **Soft wrap is LIVE inside diff mode on BOTH columns** (the deepest
  machine): the alignment row axis goes WEIGHTED —
  `weight(row) = foldHidden(mod) ? 0 : (wrap OFF ? 1 : max(1, modSlots,
  origSlots))`, unmeasured lines provisional-1 (M25's honest-monomotone
  discipline verbatim), one `kWrapBudgetMs` deadline per pass covers
  both sides' frontier walkers, the ORIGINAL document gets its own
  wrap-plan cache in `DiffState` (read-window px as its width key).
  Paint/hit/hover/drag on both columns resolve `(slot − rowPrefix[row])`
  as the fragment index: clicks ride their fragment, the band right of a
  fragment's last glyph clamps to the FRAGMENT end, over-tail slots (the
  other side wraps deeper) carry no modified ink and clicks there
  degrade to col 0 of the mapped line, the inline/selection washes and
  the glyph clip cut at the break, the row number rides the first slot
  only, and the original selection's hairline frame spans the whole row
  (no interior stripe cuts a wrapped line). Five tripwires
  (`diffWrapKnobInsideDiffWeightsTheRowAxis` …
  `diffWrapOrigSelectionFrameSpansTheRowNotTheSlot`) build expected
  cuts by simulating the break discipline, never by reading the
  engine's tables back; every wrap-OFF twin stayed green byte-for-byte.

### Changed
- The recorded M10 divergence "the read column does not wrap —
  triple-click is the way to take a long line" NARROWS: with the wrap
  knob on, the original column wraps too and clicks/drags/hover select
  per fragment.
- The engine's wrap fits test is pinned ABSOLUTE
  (`xAt(col) ≤ rowOrigin + width`): a continuation row gets the full
  window from its own origin (the test-side simulation first got the
  dimension wrong; the engine's measured totals were right).

### Wheel half of the close (the four-literal ritual)
`qmn_native-1.10.0` rebuilt in the container; smoke + qtmonaco parity
green against the repaired wheel (one Qt6Core, one Qt6Network); the
`--codegen` rejected-log audit holds the G3 baseline EXACTLY (the 16
glue drops, all other entries pre-existing noise, NO new drop);
pydemo's path-dep bumped to the new wheel and its headless run exits 0.

## [1.9.2] — 2026-11-22 — GATE 3 car 0 close: the recorded defect pair — the a11y undo-mark drift and the overview-ruler O(doc) cliff

### Fixed
- **The accessibility edit doors drifted the undo mirror** (recorded
  2026-11-15, Debug symptom: `ASSERT: "undoMarks_.size() == …"` in
  `accessibleTextOffsetsMapDocumentAndDriveCaret`; release symptom: undo
  restores a stale caret). The route: `QAccessibleTextInterface::deleteText`
  (which `replaceText` rides) called `setSelection` + `deleteSelection`
  with no mark around the mutation, so each call left the core's history
  one group ahead of `undoMarks_` forever. The fix mirrors `deleteLineAt`'s
  pattern in the a11y door: capture `captureEditMark()`, ride
  `deleteSelection()`, `reconcileUndoMarks(pre)` — and `deleteSelection`
  itself stays a bare helper with that contract recorded in the header
  (which is why every caller brackets it). Tripwire:
  `accessibleEditDoorsKeepTheUndoMirrorAligned` (codeeditor 258→259) pins
  the mirror + caret through the public a11y doors for both `deleteText`
  and `replaceText`; it fails red on the old door (caret lands `{1,0}`
  instead of `{0,3}` after an undo chain). The original record's theory
  ("type-over pushes TWO undo groups") was superseded by a core trace —
  the view typeover pushes exactly ONE; the drift is one mark per a11y
  `deleteText` call.
- **The overview-ruler paint cliff on loaded documents** (recorded
  2026-11-16: ~230 ms per paint on a 12k-line/6 MiB single-piece file,
  shipped since v1.6.1). `offsetOfNthNewline` scanned WITHIN the holding
  piece from the piece start — O(doc) per sample on a never-fragmented
  document. The fix is the core line index the record called for: every
  treap node now carries `nl`, an immutable buffer-absolute newline-offset
  LIST plus its window `[nlLo, nlHi)` (lines == nlHi − nlLo). The list is
  LAZY: fresh nodes keep the v1 eager line-COUNT scan (setText cost
  unchanged), the list materializes ONCE per piece at the first line read
  that lands on the node, and a piece split re-cuts the windows with one
  `lower_bound` — no text scan, no list copy. `offsetOfNthNewline` then
  indexes the k-th `\n` directly. Tripwire:
  `rulerLineReadsStayIndexedOnOnePieceDoc` (textbuffer 19→21, two new
  slots; the vacuous-pass timing style, best-of-3 600 spread
  `offsetOfLine` probes < 30 ms): the OLD core measured **601 ms**
  against that budget, the new one ~9 ms total; `newlineWindowsSurvivePieceSplits` pins the window
  algebra through mid-line cuts, cut-AT-newline, whole-line deletes and
  undo re-creation, and the property suite's `checkSubtree` now verifies
  every node's window against its piece text on all 2,000 random ops.
  A correctness pin rides the same release: piece splits no longer
  re-count lines by scanning (old hidden cost: per-keystroke O(half
  document) on loaded docs).
- **Perf A/B on the 61 MiB / 1M-line bench doc** (car-0 measurements,
  recorded in code comments so they never regress silently): setText
  stays at its v1 cost (7.7 → 8–10 ms — the eager COUNT scan only), the
  20k random-op suite stays at baseline (12.5 → 11.7 µs/op mean, the
  first-split half-piece count scan unchanged as the max-op spike), and
  the one-time per-piece list build rides the first line read (SSE2 scan
  ~15–25 ms at 1M lines, then every ruler sample is O(log n)). The A/B
  pinned two traps the fix must never re-enter: `QVector::append` as the
  list storage (~50 ms per build — the d->size member chain) and a
  memchr-per-hit scan loop (~12 ms per pass at the bench doc's ~62-byte
  newline density) — the shipping shape is one SSE2 `_mm_cmpeq_epi16`
  pass + `std::vector` push_back, with the scalar loop only off-x86.
  Materializing the list at LOAD or at SPLIT was tried and REJECTED:
  both regressed setText or the first-keystroke spike.

### Meta
- Both package literals bumped 1.9.1 → 1.9.2 in the close commit;
  `QMN_GLUE_VERSION` stays 1.0.0 (the shelf untouched — the fix is
  core-internal, no new public view/glue doors, three-copies and the
  codegen rejected-log unaffected). The wheel half of the close ritual:
  1.9.2 rebuilt/repaired/smoked/parity-green in the container, pydemo's
  fourth literal re-pointed, headless pydemo green. ctest 7/7 on the
  host (the `lsp` flake settled as host load).

## [1.9.1] — 2026-11-21 — hotfix close: the wheel half the 1.9.0 close forgot, and the GCC-<12 compile break its rebuild exposed

### Fixed
- **The GCC-<12 compile break at `kJsonRpcCodec` (found only by the wheel
  rebuild).** `inline constexpr` of a POLYMORPHIC type — the D1 default
  codec — is rejected by the wheel container's Rocky 9 g++ 11.5 ("virtual
  constexpr destructor used before its definition", a GCC bug fixed in
  later releases; clang and newer GCC are fine), while the Arch host's
  compiler waves it through. The CI `wheel` job runs the SAME container
  script, so the pushed 1.8.x/1.9.0 trees would fail there — a shipping
  break, not a local quirk. Now `inline const`: a trivial type
  value-initialized identically (constant-initialized, zero static-init
  cost), and no consumer ever needed the constexpr. The same
  container-catches-host class as the system-tree-sitter trap — recorded
  as a new AGENTS portability bullet.
- **pydemo was broken since the 1.8.0 close.** The wheel-version
  path-dep in `pydemo/pyproject.toml` still spelled a long-gone
  `qmn_native-1.7.0` filename, so `uv run` could not even RESOLVE the
  dependency (`Failed to generate package metadata … No such file or
  directory`); and the 1.9.0 close left `dist/repaired/` holding only
  the stale 1.8.0 wheel — the versions simply did not stack. The dep now
  points at the freshly rebuilt 1.9.1 wheel and the headless pydemo
  smoke (five `examples/demo.*` fixtures, `--exit-after-ms`, offscreen)
  is green.

### Meta
- **The close ritual gained its recorded WHEEL half** (AGENTS): after
  bumping the two package literals, REBUILD the wheel via the container
  pipeline and bump the FOURTH literal — the pydemo path-dep (uv takes no
  glob) — and land a green headless pydemo run. The rebuild pays for
  itself twice: it proved the GCC fix on the real shipping compiler and
  it re-synced dist/ with the tagged tree.
- Both package literals bumped 1.9.0 → 1.9.1 in this commit;
  `QMN_GLUE_VERSION` stays 1.0.0 (no shelf change). The wheel 1.9.1
  passed smoke + qtmonaco parity in the container; ctest 7/7 green on
  the host. `v1.9.0` stays where it was pushed — the tag with the known
  defect stays, `v1.9.1` is the fixed tree (the 1.6.0→1.6.1 precedent).

## [1.9.0] — 2026-11-21 — CAR 4 (DAP) CLOSED — Gate 2's last car: the DAP protocol layer, the debug shelf, the demo door, and the live-adapter probe that rewrote two faked handshake rules

### Added
- **The EnvelopeCodec seam + the `src/dap/` layer (machines D1+D2).**
  `RpcClient` went POLICY-FREE: every wire shape routes through an
  injected `EnvelopeCodec*`; the JSON-RPC policy was EXTRACTED VERBATIM
  into `JsonRpcCodec` and LSP traffic stayed byte-identical (tst_lsp +
  the fakeserver transcripts passed with ZERO slot edits). The 7th ctest
  entry `dap` (a support binary `tests/dapfake/` as the far-side oracle:
  its exit code audits the transcript — exit 2 on any wire lie, exit 3 on
  a hang): production `DapCodec` byte pins (UNDEFINED args/body members
  OMITTED not null, positive `error.id`s, cancel-as-request carrying
  `arguments.requestId`, the `disconnect`-without-`exit` stop barrier);
  `DapClient` as the LspClient lifecycle mirror — NO auto-restart for
  adapters (a crashed adapter killed the user's debug session; the
  restart door is the explicit `restartServer()`), the generic
  `dapEvent`/`dapRequest` relays with the honest in-envelope default
  answer, inbound-cancel-fulfils-exactly-once with the invented
  `kErrCancelledByPeer`, the five additive protocol-shelf doors
  (any-notification/any-request handlers, the answer shelf,
  `setOnCancelRequested`, `cancelPending`, codec cancel vocabulary).
- **Machine D3 — `DapHub` as the glue shelf's THIRD member** (LspHub +
  ProjectSession + DapHub; `qmn_glue` PUBLIC-links `qmn_dap`): every DAP
  source resolves through the G2 uri map (the hub NEVER reads disk; an
  uncovered frame relays `sourceUnresolved`); the APP owns breakpoint
  truth — `setBreakpoints(editor, lines)` speaks DAP, re-feeds verified
  dots AT THE ACTUAL line through `setBreakpointLines` (the 9→11 move
  pin), unverified ones become `source:"dap"` Warnings, the DESIRED store
  survives sessions (ready()-leg RE-PUSH) and an edit RESENDS through the
  400 ms debounce; the single-thread stopped feed drives the caret
  (`setPosition`) + frame band (`setHighlightedLines`) + value hints at
  word-end (`setInlayHints` — the M5 door finally carries the DAP meaning
  its name was minted with); `stopDebugging()`/`terminateDebugging()`
  (renamed: `disconnect` would shadow the QObject statics), capability-
  gated terminate, `terminated` clears feeds but leaves the client ready
  (v1 split), adapter death merges into `sessionEnded` and EMPTIES the
  feed; two generation guards (sessionGen_/stopGen_) drop in-flight
  chains; `startDebugging(program, args, launchArgs, adapterId)` has NO
  built-in matrix and NO `.qmn/dap.json` — an adapter is not a language
  server.
- **Machine D4 — the demo door + the shelf's `launchRejected(message)`
  signal** (relays a Ready-leg launch refusal — error answer or the 5 s
  timeout — and KEEPS the session): `qmn-demo --dap <adapter-program>` +
  repeatable `--dap-arg` + `--dap-program` (deviation from the designed
  greedy `--dap <adapter> [args…]`: repeatable flags keep adapter args
  and the launch target honest); OFF by default, auto-starts once per
  armed hub at the first tab, demo stores bps before `startDebugging`
  (the legal store-before-ready order walked), and the status bar shows
  every shelf signal (Russian strings). tst_demo drives the door against
  dapfake (`launchreject` mode) — the recorded EXCEPTION to the `--lsp`
  door's no-spawn rule, dapfake is CI-built. DAP does NOT cross the
  wheel in this release (deferred G3-style; every hub door is
  shiboken-shaped from day one).
- **`tools/probe_dap.cpp` + `tools/probe_dap.sh`** — the live-adapter
  close-car ritual (ad-hoc g++ like `bench_model`, never a CI gate): a
  real `-g -O0` C drill driven through the hub against REAL debuggers,
  7 pinned steps (handshake Ready, verified dot at a real source line,
  stopped shape, caret-vs-dot agreement, stackTrace→scopes→variables,
  `answer=41` read back, terminated→`sessionEnded` + feeds cleared).
  THIS release closed with both host adapters GREEN: `lldb-dap` and gdb
  18.1 `-i=dap` agreed end-to-end.

### Fixed
- **The handshake direction (the probe's first kill).** The D2 client
  wrote the `initialized` EVENT after the initialize response — WRONG
  direction: on the DAP wire that event is the ADAPTER'S, and gdb's
  python DAP server CRASHES on a client-side event frame (`KeyError:
  'command'` → "DAP: terminating"). dapfake had mirrored the wrong order
  as its "mandatory next client frame", making every handshake test
  tautological. Now Ready rides the initialize RESPONSE ALONE, the
  client sends NO event frame (the `event()` door stays pinned open,
  unused in v1), and the adapter's `initialized` rides the generic
  relay — written late, mid-`launch`, by both live adapters. dapfake
  now writes its OWN `initialized` behind every answered initialize and
  every mode exits 2 on a client-side event frame — the gdb crash
  pinned as a tripwire. (`src/lsp/` untouched: the client-sent
  `initialized` is LSP-correct.)
- **The configurationDone ordering (the probe's second kill, found while
  re-running after the first fix).** Deferring the word behind EVERY
  setup answer deadlocked against gdb: its adapter answers `launch` only
  AFTER `configurationDone` (the daplog shows the inferior start waiting
  for the word). The setup band now counts the ANSWERED
  `setBreakpoints` pushes ONLY (the launch deliberately OUT), the
  deferral is one-shot and settles when the band drains — an early word
  starts gdb's inferior before the pending breakpoints resolve and the
  stop never lands. Pinned near-side by the FakePeer slot
  `dapConfigurationDoneIsDeferredBehindTheSetupAnswers` (dapfake's reads
  cannot see which of its answers the hub has processed).
- Live facts learned and pinned on the way: gdb answers pre-launch
  `setBreakpoints` with `verified:false reason:"pending"` and upgrades
  the dots through `breakpoint` reason:"changed" verified:true EVENTS
  (the hub's id-keyed event machinery carried it unchanged); lldb
  verifies IN the response when bps follow `launch` — bps-before-launch
  proved unreliable (one lldb run never hit the bp).

### Meta
- ctest 7/7: `dap` grew machine by machine to 35 slots (16 s) — and the
  lesson stands: a fake that mirrors the WRONG spec makes the tests
  tautological; the live-adapter ritual is now part of a DAP-touching
  close, recorded before the car may close.
- Both package literals bumped 1.8.0 → 1.9.0 in this commit;
  `QMN_GLUE_VERSION` stays 1.0.0 (every shelf change was additive).

## [1.8.0] — 2026-11-19 — M8 LSP CLOSED (Gate 2 car 3): the protocol stack, the LSP session, the app-side hub, the parity hooks

### Added
- **M8 machine 1 — the protocol layer** (`src/protocol/`, QtCore+QtNetwork,
  ZERO view/core — the layer rule made literal; the 5th ctest entry `lsp`,
  which then GREW machine by machine instead of adding entries):
  `JsonFraming` (incremental `Content-Length` decode, lenient inbound header
  forms while `encode()` always writes CRLF, dead-until-reset after any error
  — a framing desync cannot be resynchronized mid-stream — and the 64 MiB
  body bound fails as a TRANSPORT ERROR before an allocation, the declared
  body simply never being read in); `Transport` + `ProcessTransport`
  (QProcess stdio, terminate-3 s/kill-5 s escalation, `ServerDied` only for
  unwanted deaths, one session per instance) + `TcpTransport`; `RpcClient`
  (monotonic ids, every pending fulfilled EXACTLY once —
  success/wire-error/timeout/cancel/eviction, erase-before-callback against
  re-entrancy, per-door timeouts pinned at initialize 10 s / features 5 s
  rather than a blanket, `$/cancelRequest` on BOTH supersede and timeout
  then local fulfillment with the real LSP code `-32802`, the two-phase stop
  barrier `shutdown`→`exit`, pending-eviction with an honest
  transport-closed error, and the server→client "always answer, never lie"
  MECHANISM: unregistered request → `-32601`, unknown notification ignored).
  Client-side failures live in the invented `kErr* = -331xx` band and never
  masquerade as wire codes. `qmn::protocol` joins the PUBLIC export set (a
  real export, unlike the `internal_*` link-only mechanism) and
  `Qt6::Network` joins `find_package` + `qmnConfig.cmake.in`.
- **M8 machine 2 — the session owner** (`src/lsp/LspClient`): one
  Transport+RpcClient pair per spawn, rebuilt WHOLE per session;
  `initialize`→`initialized` on the pinned 10 s door; `ready()` re-fires on
  every (re-)READY; an unwanted death auto-restarts EXACTLY ONCE (300 ms
  backoff) then FAILED + the manual `restartServer()` door; a HANDSHAKE
  failure never auto-restarts (a live-but-deaf server must not be spawned
  twice); a transport that died before `opened()` burns no restart budget
  (the typo'd-path no-retry-loop). The capability registry answers
  `client/registerCapability` all-or-nothing (one unknown method → `-32803`,
  registers NOTHING), `unregisterCapability` is idempotent; non-Ready
  requests refuse locally with `-33103` and `notify()` drops silently.
  `tests/fakeserver/` — the oracle server (a support binary, NOT a ctest
  entry) whose exit code is the verdict: 0 clean, 7 crash, 2 contract lie,
  3 watchdog.
- **M8 machine 3 — the document sync** (`src/lsp/DocumentSyncer` +
  `PositionConverter`): the UTF-16 mirror with deltas batched into ONE
  `didChange` `contentChanges` array, 400 ms debounce + a typing cap,
  version per flush, the FULL-sync fallback on any desync detector and after
  server-primed edits, the re-`didOpen` self-heal riding `ready()`, and the
  `beginServerEdit`/`endServerEdit` pair that keeps a server-driven edit from
  echoing back as a delta. The converter honours the server's
  `positionEncoding` (utf-8/utf-32 columns, spec default utf-16). The
  fakeserver `sync` mode keeps a TRUE server-side text model and answers
  VERIFY per flush — deltas are validated before the wire, Cyrillic/emoji
  round-trips included.
- **M8 machine 4 — the app-side glue** (`src/app/glue/LspHub`, the
  `qmn_glue` STATIC lib — app code, NOT in any export set, so the package
  surface is unchanged and no view→lsp arrow exists): the built-in server
  matrix with `${WORKSPACE_ROOT}` expansion, the deep-merged `.qmn/lsp.json`
  (objects recurse, arrays replace whole) loaded before anything starts,
  lazy start on the first `didOpen` per language, one client per spec
  serving many documents, the `editApplied`→`applyDelta` feed, the
  `publishDiagnostics` decode into `CodeEditor::setDiagnostics`, the
  `window/showMessage`/`logMessage` relays as SIGNALS (visible, not debug
  prints), and the hub destructor owning the stop barrier.
- **M8 machine 5 — the write path**: the four-shape `WorkspaceEdit` decoder
  (including clangd's `command.arguments[0]` form) and an ALL-OR-NOTHING
  applier — every uri gated BEFORE anything is touched, structure operations
  (create/rename/delete file) handed to the app whole, version-pinned
  `documentChanges` checked after a flush, cross-wire and readOnly and
  overlapping-range refusals — then applied per document through the
  server-edit pair (N documents = N undo steps, one undo reverses one
  document's whole rename). The new view door `applyTextEdits` + the feature
  doors that flush the syncer first and refuse LOCALLY (server code
  `-32601`) when no spec claims the language, no live server serves the uri,
  or the capability is absent (nested gates included). Fakeserver `features`
  mode judges the whole battery from the server's side.
- **M8 machine 6 — the popups + `willSaveWaitUntil`**: the view-internal,
  FOCUS-INERT completion/hover popups (`FindBar` precedent) behind six doors
  (`showCompletionList`/`hideCompletionList`/`completionListVisible`,
  `showHover(range,plainText)`/`hideHover`/`hoverVisible`) and the two
  nested records `CompletionItem{label,detail}` + `HoverRange{startLine,
  startCol,endLine,endCol}`; anchors ride EXISTING geometry only
  (`xForCol` + the a11y characterRect formula), scroll/resize RE-PLACE a
  visible popup, press on either popup dismisses both. The SAVE path is
  hub-side and gates on the `textDocumentSync` OPTIONS object carrying
  `willSaveWaitUntil:true` (the integer change form can never carry it):
  flush → request → decode (bare `TextEdit[]` OR `WorkspaceEdit`) → applier
  → `didSave` → `markSaved`; a refusal never vetoes the save, and no
  capability means a byte-identical synchronous door.
- **M8 machine 7 — the qtmonaco parity hooks**: the view doors
  `addContextAction(id,label)` + `contextActionIds()` (custom context-menu
  items, appended below the built-ins, idempotent BY ID, an empty id refused
  locally; deliberately NOT named `addAction`, which would hide
  `QWidget::addAction`) and `setStoredWorkspaceConfiguration` /
  `storedWorkspaceConfiguration` + `workspaceConfigurationChanged()` (the
  view is the OPAQUE buffer; it never parses or applies it). The hub owns
  "buffered until init": the buffer rides `LspClient::ready`, the document's
  own `open`, and the view's change signal, always RE-READ from the view at
  push time; an empty buffer means "never configured" and sends NOTHING, and
  a non-object buffer is refused locally. Fakeserver `config` mode: config
  before `initialized`, or an absent/empty `settings`, is a structural lie
  (exit 2).
- **The live-server probe** (`tools/probe_clangd.sh`, a manual CLOSE-CAR
  ritual, never a CI gate — clangd versions drift and CI has no clangd).
  Against the dev machine's clangd 23.1.5 at this close: **PROBE-OK (7
  steps)** — handshake Ready, 4 `publishDiagnostics` decoded with the
  undeclared-symbol error landing on line 4 in the utf-16 frame, hover on a
  local, completion at a half-typed word, 5 real clang-format edits applied
  and reversed by ONE undo, a version-pinned rename (2 edits) reversed by
  ONE undo, and the save path clangd actually advertises
  (`{"change":2,"openClose":true,"save":true}` → the plain synchronous
  `didSave` round, no `willSaveWaitUntil`).
- **M8 through the wheel (wheel 1.8.0).** The write path and the popups
  cross: the nested `TextEdit` write record, `CompletionItem`/`HoverRange`
  and the six popup doors, `applyTextEdits`, and machine 7's four doors
  (no new type — plain `QString`/`QStringList` on the already-bound
  `CodeEditor`). The shim gained `add_action(action_id, label, language=...)`
  (the language precondition accepted-and-ignored — the native editor is
  already scoped per document) and
  `update_workspace_configuration(dict)` (the dict travels as SORTED COMPACT
  JSON, the exact string the hub pushes), relaying
  `context_menu_action_triggered(str)` and `workspace_config_updated(bool,
  str)` where True reports the LOCAL accept, not a server round-trip
  (documented divergence). `set_lsp_header`/`get_lsp_header` stay absent ON
  PURPOSE even after M8: the header is text prepended to the document ON THE
  WIRE ONLY, while all six native LSP paths rest on "the server's document
  IS the editor's document" — a ±H offset tax on every path for a hack no
  native stack needs (server context belongs in `initializationOptions`, the
  workspace configuration, or a second document). The honest
  `AttributeError` stands.

### Changed
- **The package version has one home now.** `project(qtmonaco-native VERSION
  …)` had drifted (it still said 1.6.1 while the wheel's `pyproject.toml`
  rode 1.7.0); both now say **1.8.0**, and the hub's `initialize`
  `clientInfo.version` is CONFIGURED from `PROJECT_VERSION`
  (`QMN_PACKAGE_VERSION`, private compile definition on `qmn_glue`) instead
  of being hand-kept in the source.
- **The frozen view surface widened ADDITIVELY only** (the Gate-1.5
  precedent): the `applyTextEdits` door, the six popup doors,
  `addContextAction`/`contextActionIds` and the stored-configuration doors —
  no new view mapping or geometry primitive anywhere; popup anchors are the
  existing `xForCol` + characterRect math.

### Tests & gates
- ctest **5/5** (`textbuffer`, `diff`, `lsp`, `codeeditor`, `demo`); the
  `lsp` binary grew 23 → 62 slots across the seven machines (it drives real
  `CodeEditor`s from machine 4 on, so it is widget-carrying with
  `QT_QPA_PLATFORM=offscreen`), `tst_codeeditor` 252 → 254.
- C++ packaging smoke green against the WIDENED export set:
  `cmake --install` then the external `find_package(qmn)` consumer builds
  and runs offscreen (41 units, 9 spans).
- The Python wheel rebuilt from the pinned container: codegen clean (the new
  doors wrap, nothing in the rejected log), smoke + qtmonaco parity against
  the auditwheel-REPAIRED `cp310-abi3-manylinux_2_34` wheel with the repo off
  `sys.path`, one `libQt6Core` in maps.
- The close-car live-clangd probe (above) run green at HEAD of the car.

## [1.7.0] — 2026-11-17 — Gate 2 open; the M25 soft-wrap car landed, M10 diff built

### Added
- **M10 diff view (Gate 2, car 2).** The two-column native diff, all three
  machines:
  - *The engine* (`src/diff/`, QtCore-only like `core`, the 4th ctest entry
    `diff`): Miller–Myers line diff over hashed lines (trim + greedy O(ND)
    trace + budget fallback) producing hunks + the alignment table.
    `qmn_view` PRIVATE-links `qmn::diff` (the 2026-11-16 layering decision;
    the static-package export rides the `qmn::internal_tree_sitter`
    mechanism as `qmn::internal_diff`); no diff type crosses any public
    view header.
  - *The doors*: `setDiffDocuments(CodeDocument*, CodeDocument*, language)`
    + the plain-QString overload, `clearDiffDocuments()`, `isDiffMode()`,
    `nextChange()/previousChange()` (F7/F8, strict-edge hunks, no
    wrap-around — documented divergence from Monaco's cyclic navigation).
    Diff mode speaks the MODIFIED document everywhere (caret/undo/
    `textChanged`/`toPlainText`/`readOnly`); the ORIGINAL side is a
    standalone `CodeDocument` (the new no-editor ctor installs its own edit
    observer) — selectable-for-copy, never editable. Live recompute: a
    120 ms debounce fed by BOTH buffers, caret-slot anchored.
  - *The chrome*: one aligned-row axis (rows replace wrap/fold slots,
    blank cells are weight-1 pseudo-rows, soft wrap inert in diff v1);
    `gutterWidth()` grows by `diffChromeWidth()` — the x-frame tiles
    `bp slot | fold zone (FLIPPED to the new door `foldZoneLeft()`) |
    ORIGINAL digits | ORIGINAL read window (the 50/50 width parity with
    the modified text region) | connector strip | the modified number
    column`. The ORIGINAL read window is SYNTAX-HIGHLIGHTED through a
    second `HighlightEngine` session riding the document's `editApplied`
    fan. Read-only column gestures (click/drag/double/triple in ORIGINAL
    space), `originalSelectionText()`, and the copy/cut routing (cut
    always speaks MODIFIED).
  - *The theme*: five additive roles `DiffAddedBand/DiffModifiedBand/
    DiffDeletedMarker/DiffConnectorFill/DiffChangeGutterMark` (+preset
    maps), token overrides ride the M24 `setTokenColor` machinery.
  - Descoped to M10b (honest): wrap×diff budget math, inline/word-level
    highlight, original-side soft wrap.
- **M10 through the wheel** (wheel 1.7.0): the doors above bind as ordinary
  CodeEditor methods; the standalone `CodeDocument()` ctor stays C++-only
  (Python never builds a document — the typesystem removes both ctors). The
  shim gains `Monaco.open_diffs(original, modified, language=None,
  original_uri=None, modified_uri=None, options=None)` — qtmonaco-shaped:
  the modified side becomes the editor's value, `text_changed` announces
  it once through the relay, the uri/options params are accepted-and-
  ignored (`renderSideBySide:false` included — inline mode is out of v1);
  `set_text` exits diff mode with qtmonaco's flag-before-early-return
  order. `close_diffs` is our exit door qtmonaco never had.
  `parity_monaco.py` grew the diff section (chrome geometry identities,
  the same-modified no-announcement divergence pinned, the read-only
  original selection read).
- **M25 soft wrap (Gate 2, car 1).** `options().softWrapEnabled` — the 14th
  options knob, default OFF, full M19 signal discipline. WORD wrap only: an
  unbreakable token (a word longer than the viewport, or after a run of
  spaces) OVERFLOWS past the right edge; wrap width =
  `horizontalViewportWidth()`; the horizontal-scroll doors go no-op while
  wrap is ON. Measurement is lazy and viewport-bounded (the 8 ms paint
  budget with the escalation pattern for pathologically long lines).
- **`CodeDocument`** (`src/view/`, M25 machine 1): the editor-owned text
  model — the `TextBuffer` moved into it (the sanctioned OWNERSHIP
  deviation, AGENTS.md), plus the URI door, the modified flag (`markSaved`)
  and the `editApplied(start, end, inserted)` edit stream with pre-op
  offsets — exactly the LSP `textDocument/didChange` semantics and the diff
  car's re-key signal. Reachable through `CodeEditor::document()`, ALWAYS
  non-null, editor-attached for life (v1: one editor per document). The
  wheel binds it (the bound-type THREE-copy sync held; ctor removed —
  editor-owned, like options()/theme()).
- The wrap knob through the demo stack: C++ dialog checkbox («Перенос
  длинных строк по словами») + template round trip + `tst_demo` drift
  tripwire; the pydemo mirror (`soft_wrap_enabled`, wheel >= 1.7.0
  expected — an honest `AttributeError` on older wheels).

### Changed
- **The `visible*` row doors changed UNITS, not names (lines -> visual
  slots)** — the sanctioned Gate-2 deviation, no new doors:
  `visibleLineCount()`, `firstVisibleLine()` and `modelLineForVisibleIndex()`
  now walk ONE slot table shared with folds (a fold range may clip a
  wrapped line's slots partially; fold markers ride the first slot, the
  hidden-run ellipsis the last visible slot). With wrap OFF, slot == line:
  the wrap-OFF path keeps the 1.6.1 cost exactly (the slot table collapses,
  the paint loop is verbatim). In DIFF mode the same doors speak ALIGNED
  ROWS (M10: rows replace wrap/fold slots — blank cells are weight-1
  pseudo-rows — and `Up/Down` become the direct MODIFIED-line neighbor
  walk). `parity_monaco.py`'s `lh` scroll math was
  revalidated against the repaired wheel.
- `Monaco.set_text` now EXITS diff mode (qtmonaco's `_diff_mode = False`
  semantics, flag checked before the same-value early return) — a
  same-value `set_text` during a diff closes the session without any
  announcement.
- Caret navigation follows the slot unit: Up/Down move ONE visual slot and
  keep row-local-x proximity (a column walks down a wrap chain);
  `positionAt` lands mid-wrap on the visual line you clicked;
  `ensureCaretVisible`/`revealAt`/the IME anchor ride slot space.
- `tst_codeeditor` grew 13 softWrap slots — 8 PURE map tests written
  BEFORE the paint/hit/caret wiring (the E1→E2 lesson), then behavior
  (hit-test, caret proximity, fold∧wrap, selection ink) and the perf DoD
  tripwire `softWrapResizeStormStaysInsideTheEscalationBudget` (6 MiB /
  12k-line document, 40-width resize storm; the STRUCTURAL tripwire — row
  count stays O(viewport) above docLines — is the real guard, the
  wall-clock legs carry 5x+ margin).

## [1.6.1] — 2026-11-15

### Added
- **`pydemo/`: the Python demo app on wheels.** A `uv` project mirroring the
  C++ `qmn-demo` door-for-door — tabbed editors, Файл/Настройки menus, the
  settings-template semantics, the `--exit-after-ms` headless-smoke CLI —
  consuming the shipped wheel as a path dependency (see `pydemo/README.md`;
  `uv.lock` stays uncommitted, its wheel path lives in gitignored `dist/`).
- **The wheel binds the M24 theme object.** `bindings/typesystem_qmn.xml` +
  `bindings/CMakeLists.txt` wrap `qmn::view::CodeEditorTheme` (the nested
  `Role`/`Preset` enums, the `ink`/`severityInk` resolvers, the role and
  token override doors, `applyPreset`/`kind`, the `themeChanged` signal),
  ctor removed — the same editor-owned-object pattern as CodeEditorOptions,
  `CodeEditor::theme()` finally reachable from Python. The FROZEN C++
  surface is untouched (this door exists since M24; the typesystem simply
  never wrapped it). The shim exports `qmn.CodeEditorTheme`; the smoke and
  parity suites cover the new crossings (QColor both directions, QRgb out,
  nested enums, the signal).
- pydemo settings dialog: 14th knob `theme_preset` rides `editor.theme()`
  with the C++ demo's mirror rule (same-kind seeds skip `applyPreset`), the
  dialog rows are the C++ table (Custom seeds clamp to the Default row).

### Changed
- **`Monaco.set_theme` now routes through the theme object** (it was a
  label-only round trip): "light"/"vs" apply the Light preset, "vs-dark"
  applies Dark; unknown names (the `hc-black` family — no high-contrast
  preset exists) stay label-only, a documented divergence. The qtmonaco
  contract (label round trip, one `theme_changed` emission) is unchanged.
- Dev tooling (unreleased since 1.6.0, docs-only): the README records the
  VS Code OSS editor setup, and a tracked `.clangd` kills the Arch GCC 16
  `-mno-direct-extern-access` bogus clangd diagnostic (IntelliSense only,
  the GCC build untouched).

## [1.6.0] — 2026-11-14

### Added
- **M4 extension: C and C++ grammars highlighted.** `third_party/
  tree-sitter/grammars/{c,cpp}/` vendors tree-sitter-c v0.24.2 (no
  external scanner — its preprocessor lives in the LR tables) and
  tree-sitter-cpp v0.23.4 (has `scanner.c`; its `parser.c` is ABI 14,
  same as json's, accepted by the v0.27.2 runtime; tarball sha256s +
  keep-vs-dropped notes in `VENDORED.md`). Registry ids `"c"`/`"cpp"`,
  registry order python, json, javascript, c, cpp — `availableLanguages()`
  now returns the five (the two full-list assertions in
  `languagePropertiesTriStateAndSharedRegistry` /
  `availableLanguagesShipsPinnedGrammars` pin it). Both apps' suffix
  picks: `.c` -> c; `.h`/`.cpp`/`.cc`/`.cxx`/`.hpp`/`.hh`/`.hxx` -> cpp
  (`.h` is a C++ header first on this widget's home turf; the cpp grammar
  parses plain C headers near identically). No frozen-surface change: the
  24-value `TokenKind` already covered every capture role (three plain
  name-table additions — `delimiter` -> PunctuationDelimiter,
  `function.special` -> Function, `label` -> Function, mirroring the c
  query's short legacy capture names), no new view API, bindings surface
  untouched (the python parity test only checks membership). Fold lists
  `kFoldC`/`kFoldCpp` ride the M13 machinery with only node names
  verified present in these pins' `parser.c` (`switch_body`,
  `for_each_statement`, `handler` are NOT nodes of the cpp pin — an
  unresolvable fold-query name would be silently dropped, so
  `cAndCppGrammarFoldsResolve` is the tripwire that they resolve).
  The c `highlights.scm` is byte-upstream — and with it its grammar
  facts: no ink inside `#define` bodies (no scanner -> `preproc_arg`
  monolithic tokens), `goto` + label colon plain, `@label` maps to
  function ink, char literals one Number span (escapes uncaptured). The
  cpp query is the SECOND recorded local adaptation (after the json
  reorder): upstream v0.23.4's 70 lines stay byte-identical FIRST, a
  documented APPEND block at the END adds the basics upstream never
  colors (comment, the 8 preprocessor tokens this pin lexes —
  `#pragma`/`#error`/`#undef` are not tokens here, number/char/string/
  escape/system_lib_string, `true`/`false`, control/storage keywords,
  the `(identifier) @variable` catch-all mirroring c's line 1, types,
  `@property`, ALL_CAPS `@constant`) and RE-ASSERTS the `@function`
  patterns last (bare-name declarators, `destructor_name` — no
  `declarator` field in this pin, `obj.member()` calls,
  `preproc_function_def` names). Appending is load-bearing under the
  later-wins merge: appended patterns only ever refine the upstream
  ones, never stomp them. New fixtures `examples/demo.c`/`examples/
  demo.cpp` with measured tallies (180/193 spans) in `examples/
  README.md`; tests `cSpansMapToModelOffsets`/`cppSpansMapToModelOffsets`
  assert the exact merged role tables in model offsets.
- (Same release, see Fixed:) the py/json/js demo tallies in `examples/
  README.md` re-measured after the merge fix: 186/60/307 -> 196/61/310
  spans — the fixed merge keeps the string TAIL after a mid-string
  `@escape`/f-string/`${}` capture, which the old code silently dropped.

### Fixed
- **`rebuildSpans` paint-over kept only the LEFT remnant of a straddled
  span.** A later capture fully INSIDE an earlier one (the `@escape`
  capture inside `(string_literal) @string` is the standing case) now
  splits the earlier span on BOTH sides — before this the string's tail
  reverted to plain ink after every escape/embedded-expression, for
  python/json/javascript too (no test had ever covered a mid-string
  inner capture; `cSpansMapToModelOffsets`/`cppSpansMapToModelOffsets`
  now pin the both-remnants contract). The first fix attempt introduced
  a second bug, caught while tallying demo.cpp (heap corruption,
  SIGSEGV in `ts_tree_delete`): `i = insert(...) - spans_.begin()` has
  indeterminately sequenced operands, and when the insert reallocates,
  a `spans_.begin()` evaluated BEFORE the call makes the difference —
  and every index derived from it — garbage, so the next paint inserted
  spans through a wild iterator. The insert position is now recomputed
  in its own statement (comment in `src/view/HighlightEngine.cpp`
  records the trap).
- **Build portability: `tst_codeeditor` only compiled by accident.** Its
  `view/HighlightEngine.hpp` include chains to the vendored
  `<tree_sitter/api.h>`, but `qmn_view`'s `qmn_ts` link is PRIVATE (layering
  rule) and never propagates - on the Arch host the SYSTEM libtree-sitter
  headers (`/usr/include/tree_sitter/`) absorbed the gap; the clean wheel
  container (which builds tests too) fails there. The test target now names
  the vendored include dir explicitly; the same note was added to
  `tools/bench_highlight.cpp`'s standalone g++ recipe.

## [1.5.0] — 2026-11-12

### Added
- **M24 (Gate 1.5): themes — `CodeEditorTheme` + `CodeEditor::theme()`.**
  The last Gate 1.5 car. The public child QObject
  (`view/CodeEditorTheme.hpp`, on the install allow-list; the
  CodeEditorOptions/M23 back-pointer pattern) carries TWO tri-state
  maps behind a Shiboken-safe surface: a 28-value `Role` enum for
  chrome ink (base/text/cursor/selection/highlighted-line band/
  current-line background+frame/gutter digits+separator/fold markers+
  hover region/indent guides/long-line ruler/find match+current/
  breakpoint/severity×4/inlay hints/drop caret/overview-ruler chrome×5)
  with `setColor/clearColor/hasColor/color`, a `TokenKind`→QColor map
  (`setTokenColor/clearTokenColor/hasTokenColor/tokenColor`), and one
  `themeChanged()` (one emit per real change: same-value sets and
  clear-of-unset silent, invalid QColor = the OFF switch). Paint-time
  contract: an explicit QColor wins VERBATIM, an un-set role falls back
  to the historical table — LIVE QPalette nudges (Selection=Highlight@90,
  band@45, wash=Text@30, frame@90, sep/guides/ruler=Text@45/40/40) and
  the fixed constants (fold gray 150, fold-region 150@46, find
  oranges, severity family, ruler chrome) — so the DEFAULT (empty-map)
  theme reproduces today's pixels: the untouched pre-M24 paint tests
  ARE the upgrade tripwire. `severityInk(Severity)` is a theme method
  (wavy underline + gutter dot + ruler band = one lookup). The
  `Preset {Default,Light,Dark,Custom}` kind tracker: any manual edit
  moves kind to Custom, `applyPreset` replaces the whole map and
  announces exactly once; Default = the empty map (live palette),
  Light/Dark pin the grounds (Dark's token map asserted
  value-identical to `HighlightEngine::colorFor` per kind — the engine
  table became the documented FALLBACK under the theme map, the
  "invalid → default pen / skip span" rule unchanged). The editor's
  `themeChanged` connection wipes the GEO CACHE before repainting —
  token ink rides the cached format ranges (chrome reads live). Every
  "set_theme routes it" comment resolved: the fixed-ink helpers
  (severity/find/breakpoint/ruler/fold/fold-region) were deleted, all
  canvas paint sites read `theme_->ink(Role::…)`; the find QUAD wash
  layers its own paint-time alpha 80/130 over the role ink. Deliberate
  scope: the find bar and the DnD drag chip are separate widgets and
  keep riding plain QPalette (documented in code); the 44px ruler
  METRIC stays a constant — chrome geometry is not a theme knob.
  qmn-demo: 14th knob `EditorSettings.themePreset`, a "Тема:" combo in
  the appearance group (Default/Light/Dark rows — Custom is never a
  row, a Custom seed clamps to Default), `applySettings` skips
  `applyPreset` when the kind already matches (no map-wipe/repaint per
  dialog accept), `collectSettings` reads the live `kind()`. Tests:
  `themeObjectTriStateSignalsAndKindTracker` (signal discipline, kind
  tracker, the two maps never cross),
  `themePresetSwapsGroundAndDarkTableMatchesEngine` (palette ground
  sampled BEFORE any preset, Light/Dark ground flips, Dark == the
  engine table per kind, Text never a themed token),
  `themeRoleSwapFlipsBaseAndTextInk` (DoD swap #1: default-pen ink and
  the opaque ground both flip and restore LIVE),
  `themeTokenOverrideFlipsCommentInkAndRestores` (DoD swap #2: the
  python fixture's comment run goes magenta under a Comment override —
  no manual invalidation, proving the geo wipe — while Number stays
  green; clear restores), `themeSeverityOverrideMovesDiagnosticInk`
  (DoD swap #3a: the DiagnosticError role override replaces the fixed
  red wavy/dot ink probe predicate) and
  `themeChromeRoleOverridesFlipFoldBreakpointFindProbes` (DoD swap #3b:
  fold-triangle exact-gray, ruler breakpoint-band red and find-quad
  warm predicates each invert under their role override and restore
  live). Suite: 206 passed / 2 skipped, ctest 3/3. Gate 1.5's train
  (M20–M24) is complete; Gate 2 may open. Binding re-run green is
  owner-side at tag time.
- **M23 (Gate 1.5): language-scoped properties — `LanguageProperties` +
  `CodeEditor::languageProperties(id)`.** Monaco's `[languageId]` model
  made real: resolution is LANGUAGE override (when set) > editor options
  template > factory default. The new public child QObject
  (`view/LanguageProperties.hpp`, on the install allow-list) is the
  tri-state without `std::optional` crossing the Shiboken boundary:
  `setTabStopWidth` (clamped >= 1 like the editor knob) /
  `clearTabStopWidth` / `hasTabStopWidth` / `tabStopWidth` (-1 = un-set
  sentinel) + `tabStopWidthChanged(int)` carrying the new clamped value
  or -1 on a clear (same-value sets and double clears silent). The
  editor hands objects out lazily (`languageProperties(id)`), keyed by
  the SAME normalization as `HighlightEngine::setLanguage` (trimmed +
  lowercased), editor-owned children; the empty key addresses the
  plain-text state. The built-in registry starts EMPTY: zero behavior
  change until a consumer sets an override. Fan-out: `tabStopWidth_`
  became the EFFECTIVE stop — every existing consumer (soft-tab insert,
  literal-`'\t'` render grid via the geo-slot `setTabStopDistance`,
  autoIndent stop math, M21 guide stops) reads it live, so the one seam
  `refreshTabStopWidth()` (re-resolve + wipe geo cache + scroll range +
  update, the pre-M23 `setTabStopWidth` body verbatim) covers all of
  them; it runs on any override change (connect at creation), on
  `setLanguage`, and on the template door. Layering: `setTabStopWidth`
  and the options mirror are TEMPLATE doors — the template now lives in
  `tabStopWidthOption_` and `CodeEditorOptions::tabStopWidth()` reads it
  through friendship, so the settings bus keeps carrying the global
  value and the demo `EditorSettings` round-trip can never bake a
  per-language number into global settings (the DoD's
  "applyEditorSettings stays global, the language layer rides ABOVE
  it"). `availableLanguages()` untouched (grammar table only);
  language-aware autoIndent stays the named out-of-scope hook. Tests:
  `languagePropertiesTriStateAndSharedRegistry` (sentinel/signal
  contract, normalization identity, editor parenting, empty built-ins +
  the unchanged grammar list), `languageTabStopOverrideFansOut`
  (insert count, `xForCol` literal-tab advance flipping with
  set/clear/set — the numeric geo-invalidation proof, autoIndent stop
  math incl. the `{|`-at-EOL conjured closer),
  `languageTabStopOverrideGuideStopsPaint` (M21 blend-predicate pixel
  scans: stop-2 frame lights columns 2/4 on a 6-space lead and the tab
  landing at 2 only on `\t  x`, cleared frame shifts every guide to the
  stop-4 grid), `languageTabStopFollowsLanguageSwitch` (per-language
  overrides flip with the active grammar incl. both normalization sides,
  unknown-id fallback, the empty-key = plain-text rule),
  `languageTabStopRidesAboveTemplateAndSettings` (template moves under
  a live override, bus carries the template, effective exposes on clear,
  mirror reads the template mid-override). qmn-demo: no new global knob
  to wire — `applyEditorSettings`/`EditorSettingsDialog` stay global by
  DoD; the language layer is consumer-side API.
- **M22 (Gate 1.5): fold-gutter hover region + innermost-fold click.**
  No new public API. The mandated probe first: Qt 6.12 REMOVED the
  QWidget hover virtuals (only a `QHoverEvent` forward decl survives),
  so the hover seam is `setMouseTracking` + the already-overridden
  `mouseMoveEvent` with a `Qt::NoButton` branch; the tracking gate IS
  the fold-strip gate (the ctor and `setLineNumbersMode` flip both with
  one condition — gutter Off kills folding and hover together). Hovering
  the fold strip now resolves the INNERMOST fold CONTAINING the hovered
  row (`innermostFoldAt`: a row that itself starts a fold wins with
  `foldEndForLine`'s tightest end; else the nearest covering start above
  — indent mode scans model rows above under a 2048-row cap, grammar
  mode reverse-walks the whole-tree fold table, where reverse order
  visits each start-group end-ascending so the first hit IS the tightest
  end — mirroring foldLine's same-start rule) and paints one
  translucent band (`QColor(150,150,150,46)`, fixed cool ink until M24
  routes it) over that fold's rows in the strip cells. The anchor is the
  MODEL row range (the M16 drop-caret pattern: scrolling keeps the
  region glued to the fold for free; hidden interior rows shrink a
  collapsed fold's region to its start row via the view-line map
  alone), resolution happens on hover-move and FRESH at every click —
  never on the paint path. Invalidation: the buffer edit observer (one
  hook covers typing/paste/undo/DnD/setPlainText), every fold door
  (foldLine/unfoldLine/revealLine/expandAll), ANY mouse press (the
  dragLeave lesson: the clear never relies on a leave arriving) and the
  new `leaveEvent` override. Click semantics widened from marker-row-
  only: a click anywhere inside a fold toggles the INNERMOST fold
  covering that row (caret still NEVER moves); rows covered by no fold
  keep the old caret fall-through; Alt+click, double-click and the
  context menu are untouched. Tests: `mouseClickFoldZoneToggles`
  rewritten for the new rule; `foldHoverRegionPaintsAndClears` (exact
  blend-predicate pixel scans on the one clean strip column, all
  invalidators, shrunken collapsed region, press-clear + toggle combo,
  plus a wheel-scroll leg — one notch = 3 lines moves the frame but the
  lit set stays glued to the fold's MODEL rows (the M16 anchor in
  pixels; the leg also proves the probe column must be re-derived per
  document: the gutter widens with the digit count);
  `foldHoverTrackingGatedByFoldStrip` (tracking flips with the chrome,
  a forced hover stays pixel-inert without it);
  `foldClickResolvesInnermostFold` (indent nesting: inner fold from a
  mid-fold click, start-row self-rule, subsumption) and
  `foldHoverGrammarInnermostClick` (python captures: innermost
  resolution proves the reverse-walk, outer folds over a collapsed
  inner, fall-through on the grammar path too). qmn-demo: nothing to
  wire (no new knob).
- **M21 (Gate 1.5): indent guides.** The options-only trio grows a third
  member: `setIndentGuidesEnabled/indentGuidesEnabled` on the M19
  `CodeEditorOptions` (no flat public setter — M19 rule) plus the bus
  signal `indentGuidesEnabledChanged(bool)`; DEFAULT ON, state stored in
  the editor like every other knob. Painting: `paintIndentGuides` per
  visible line INSIDE the text slot loop — one 1px vertical guide per
  tab-stop strictly inside the line's tab-EXPANDED leading-whitespace
  span, plus every stop a literal tab lands on (VS Code's rule: "\tx"
  lights column 4, the same-width "    x" lights nothing; "  \tx" lights
  its tab landing too). Guides are per-line segments (band height —
  unlike the full-height M18 ruler), ink and h-scroll clip copied
  verbatim from that ruler (Text@alpha40, x never left of contentLeft(),
  never reaching the overview strip), painted UNDER the caret and the
  glyphs of the same pass. Ambient like the ruler: no cache key, no
  scroll-range, no hit-test change; folded-away lines never reach the
  loop (collapsed interiors paint nothing for free). The stop grid is
  read LIVE per paint (tabStopWidth_ — the M23 fan-out seam); the
  leading-ws scan is windowed + early-exiting like indentOfModelLine
  (kIndentWindow cap, stops past the window's right edge never even
  computed). Tests: `indentGuidesKnobOnOptions` (default ON, one emit
  per real change, same-value silence), `indentGuidesPaintBandsAndHScroll`
  (pixel band scans at exact Text@40-blend columns across space-, tab-
  and mixed-indented leads + an empty line: ink at every interior stop,
  tab landings at the text edge, nothing past the first non-ws char,
  the OFF frame kills every lit column, ON-vs-OFF diff frames at h=60
  show the shifted guides and ZERO diff in the gutter strip, and the
  public −100 door clamps to 0 with the grid back at its unscrolled
  columns) and the extended `optionsMirrorsKnobsAndNotifies` trio-spy.
  `paintClusterWindowXOffsetProbe` pins the decoration OFF (its
  200-space lead must stay EXACTLY base — same pre-pinning as the M18
  wash).
- `qmn-demo` M21 half: `EditorSettings.indentGuidesEnabled` joins the
  template as the 13th knob (struct `==` covers the round-trip), the
  dialog gains the "Вертикальные линии отступов" checkbox in "Текст и
  отступы", and the defaults tripwire + `customSettings()` carry it.
- **M20 (Gate 1.5): font/zoom onto the settings surface.** The M17 code
  font + zoom factor join the M19 `CodeEditorOptions` mirror (pure M19
  pattern: the store and all validation stay in the editor, the options
  object mirrors, getters read LIVE editor state): `setCodeFont/
  codeFont` (the zoom-1.0 BASE) and `setZoomFactor/zoomFactor`, plus
  the bus signals `codeFontChanged(QFont)` / `zoomFactorChanged(double)`
  — named after the getters like every other M19 signal, not the
  tentative `options*` names from the plan. The editor now emits from
  EVERY font/zoom door: `setCodeFont` (silent on a same-definition set,
  `QFont::operator==` on the as-last-set base), `setZoomFactor` (the
  early-return no-op covers same-value; the emitted value is always the
  CLAMPED truth; the zoomIn/Out/resetZoom chords and Ctrl+=/-/0 and
  Ctrl+wheel ride this door), and the M17 FOREIGN `QWidget::setFont`
  REBASE path in `changeEvent` (base and zoom halves captured before
  the branch, each announced after the re-measure only if it actually
  moved; the self-doors' own FontChange lands in the non-rebasing path
  where both halves are already the current values, so nothing ever
  double-fires). Shiboken-clean as ever (QFont/double, no templates).
  Tests: `fontZoomKnobsOnOptions` (options door + flat door + chords on
  ONE spy each, same-value silence, clamp-emits-then-silent, 1.5→1.875
  exact binary chord, cellWidth growth as the numeric no-vision proof)
  and `foreignFontRebaseRidesOptionsBus` (rebase announces both halves
  once; re-pushing the effective font is a Qt no-op and stays silent;
  a foreign font equal to the base but under a live zoom resets ONLY
  the zoom half).
- `qmn-demo` M20 half: `EditorSettings` grows `codeFont` + `zoomFactor`
  fields (struct `==` covers them for free), defaulted by a new shared
  `demoDefaultCodeFont()` that replicates the library ctor's font
  recipe — the drift tripwire (`defaultSettingsMirrorFreshEditorDefaults`)
  now compares WHOLE QFont definitions, not pixels. `applySettings/
  collectSettings` route the pair through the options doors like every
  other knob. The dialog gains a "Шрифт и масштаб" group:
  QFontComboBox + px spin (1–128) + zoom `QDoubleSpinBox` whose range
  IS the editor's documented [0.25,4.0] clamp window (2 decimals, step
  0.05). The dialog edits only family + px size + factor; the rest of
  the font definition (weight/style/the no-hinting strategy the metric
  rule depends on) rides through from the seed, so seed→controls→
  collect round-trips compare EQUAL as QFonts. Deliberately avoided:
  `QFontComboBox::setCurrentFont` — fontconfig resolves an ALIAS family
  like the shipped recipe's "monospace" to some concrete family and
  silently REWRITES it on collect (measured); the row selection works
  on model TEXT rows instead, and "still on the seed family's row"
  keeps the seed family verbatim. Tests: `customSettings()` now carries
  the pair, `applySettingsHitsEveryEditor` asserts the caret grid grew
  (numeric), the dialog round-trip walks the clamp edges (99→max,
  −5→min, 9999px→128) and a real family switch through
  `QFontDatabase::families()`.
- Post-1.0 DnD polish (M16 gap, view-internal — the frozen public API
  gains nothing):
  - Drop-target caret during a drag: `dragEnter`/`dragMove` park it in
    private document-coordinate state via the SAME `positionAt` mapping
    `dropEvent` re-derives from the final drop point — the mark is where
    a release there would land the text (gutter/ruler overhangs clamp to
    the nearest text edge, exactly like a click). Painted in the line
    loop with the typing caret's 2px rule + window culling but NO
    `caretOn_`/blink gate (it must stay readable while the typing caret
    blinks); edge auto-scroll (the M1 helper, already riding
    `dragMoveEvent`) moves the viewport, never the document-coordinate
    mark. Cleared by the NEW `dragLeaveEvent` override (QWidget's
    default impl ignored the event and the bar would linger) AND at the
    top of `dropEvent` unconditionally — an ignored drop on X11 ends the
    gesture with no DragLeave at all. This implements the visible half
    of what the M16 spec already promised ("drop caret tracked" was,
    until now, only the re-derived drop offset).
  - Shift-at-drop = COPY: a shared `acceptTextDrop` answers all three
    protocol stages (enter/move/drop) with `CopyAction` —
    `setDropAction` + `accept` — whenever Shift is held under a proposed
    Move (so the drag cursor already says copy), and `dropEvent` skips
    the internal-move recognition under Shift even for a live self-
    marker. The answered action is NOT cosmetic: it is what the source's
    `drag.exec()` sees, which keeps our post-exec Move source-delete
    disarmed for synthetic drags and foreign Move requests, not only
    for the same-app X11/Wayland shapes Qt's own Shift-inversion already
    bends. (Source-read Qt 6.9 `qxcbdrag`, not desktop-measured: the
    target-side `QDragMoveEvent`/`QDropEvent` carry the live keyboard
    modifiers as handed by the event filter /
    `queryKeyboardModifiers()` — the target-side check is the reliable
    half; the source-side inversion is only a default-action choice.)
  - Tests: `dropCaretTracksDragTarget` — pixel proof on EMPTY-line bands
    (no vision, exact-`Text`-color pixels): enter shows a solid 2px×lh
    bar at `contentLeft` (col-0 clamp), a drag-move relocates it (never
    doubles it), `dragLeave` and an accepted-but-empty-text drop both
    clear it, model untouched / nothing undoable.
  `shiftAtDropCopiesInsteadOfMoves` — own live marker + Move + Shift
    copies (source intact, one undo step), the SAME events without Shift
    still move (the gate must not leak), Copy+Shift stays a plain copy,
    a foreign marker + Shift still cannot arm a move. `sendDropAt` grew
    a defaulted `modifiers` arg riding BOTH event stages. Suite:
    186/0/2.
- `qmn-demo`, a full C++ demo application (post-1.0 owner request; app
  layer only — the frozen view API gains nothing): a QMainWindow whose
  central widget is a closable QTabWidget. Файл→Открыть… (Ctrl+O,
  multi-select) appends one tab per file (UTF-8 loader with CRLF/CR
  normalized to LF — the spike's stance; encoding detection stays a
  future milestone); grammar is guessed from the suffix (.py/.json/
  .js/mjs/cjs, unmapped suffixes stay plain text — setLanguage's ""
  fallback); tab title = file name, tabData keeps the full path, the
  window title tracks the current tab, and the status bar shows the
  current editor's 1-based caret + selection length riding
  cursorMoved/selectionChanged. Tab close buttons + Файл→Закрыть
  вкладку (Ctrl+W); out-of-range closes are no-ops. Настройки→
  Параметры редактора… (Ctrl+,) opens a Russian-language
  EditorSettingsDialog over the ten M19 knobs (line numbers mode,
  current-line highlight, long-line ruler column, tab stop, auto-indent,
  tab-changes-focus, overview ruler, scroll-beyond-last-line, auto-close
  pairs, read-only) — font/zoom deliberately stay editor chords, not
  template material. The dialog seeds from the FOCUSED editor (stored
  template when no tab is open); on ACCEPT its values go through every
  open editor's `options()` object (so the M19 *Changed signal bus
  fires like any other change door) AND become the template future tabs
  inherit. Open failures are non-modal status-bar messages on purpose —
  nothing can block the harness. Window+dialog compile into the static
  lib `qmn_demo_app` so `tests/tst_demo` drives the exact doors the menu
  slots call (`openPath`/`applyEditorSettings`/`closeTabAt`,
  `setSettings`/`settings`) fully offscreen — no QFileDialog/QDialog
  exec anywhere. The demo's settings defaults mirror the library's,
  tripwired against a fresh editor's live `options()`
  (`defaultSettingsMirrorFreshEditorDefaults`). 9 new slots: tab
  open/activate/tabData/close bookkeeping, the non-modal failure gate
  (missing file + directory), apply-to-every-editor + template
  inheritance by later tabs, dialog↔struct round-trip across every enum
  row and spin clamp, suffix→grammar (with CRLF normalization). Suite:
  11/0/0; ctest is now 3/3 (textbuffer + codeeditor + demo).
  `qmn-spike` untouched.

### Fixed
- Post-1.0 owner-reported paint bug: a line-count edit on a FOLDLESS doc
  left the new last line unpainted - no caret there, further typing on it
  invisible, while the buffer itself was fine; ANY fold toggle
  "magically" restored the display. The M13 slot space caches
  `visibleLineTotal()` (`foldVisibleTotal_`), and the ONLY writer on the
  edit path was `rebuildHiddenRuns()` - reachable only through fold ops.
  The edit observer's (`shiftFoldStateForEdit`) `collapsed_.isEmpty()`
  fast path returned without touching the cache, so after Enter at EOL
  the paint loop (`lastSlot = min(vt-1, ...)`), the caret leg, hit tests
  and the vBar range all kept walking the stale, one-line-short count.
  Every M13 fold-edit test kept a fold OPEN (which routes edits through
  the full delta bookkeeping + rebuild), so the foldless fast path never
  had a tripwire. The fast path now refreshes the cache itself
  (`vt = max(1, lineCount())` - `hiddenRuns_` is empty by definition on
  this path), and the paintEvent extent probe (`totalHeight()` routes
  through `visibleLineTotal()`) re-ranges the vBar by itself. Tripwired
  by `foldlessEditKeepsPaintSlotCache`: `visibleLineTotal() ==
  lineCount()` numerically through Enter/undo/Ctrl+X on a foldless doc
  (both directions), pixel scans of the new line's band (exact-Text 2px
  x lh caret bar at `contentLeft`, then non-Base glyph ink with the
  current-line wash OFF), and the deep-wheel vBar clamp following the
  map on a scrollable foldless doc (grows and shrinks by exactly one
  line). Tripwire proven: it fails against the reverted fix, passes
  with it. Suite: 187/0/2.
- **Folding in big documents collapsed only the lines that fit in the
  viewport** (owner report, python-shaped docs past the adaptive-parse
  threshold). On those documents the engine switches to viewport-RANGE
  parsing (the 8ms full-reparse budget), and the range-clamped tree ends
  every fold node at the window seam — `foldsFull()` forced the whole
  fold QUERY but queried the clamp, so `foldLine(0)` on a 30k-line def
  hid ~20 rows. `foldsFull()` now escalates the PARSE exactly like
  `spansFor()` does: a tree-coverage shortfall (`covStart_/covEnd_`
  short of the document) pays one synchronous full reparse before the
  whole-tree fold query — the documented single-hit cost, the adaptive
  rule flips Viewport back on the next reparse. `foldableRanges()`
  resolves EVERY end through `foldEndForLine` now (cached grammar ends
  were exact only under a full tree, seam-truncated under a windowed
  parse; the paint still never comes through that door). Fix test:
  `foldEndEscapesViewportParseClamp` (600KB/30k-line python: visible
  total must be 1 after `foldLine(0)`, the exact door must report
  endLine 30000 — pre-fix it reported the seam). Suite: 207 passed /
  2 skipped, ctest 3/3.

## [1.0.0] — 2026-11-12

### Added
- Phase F wheel hardening: the wheel now carries a real abi3 tag
  (`cp310-abi3`, scikit-build-core `wheel.py-api`) — honest because it always
  was: all 11 generated TUs compile with `Py_LIMITED_API=0x030a0000` inherited
  from the wheel's `Shiboken6::libshiboken` interface (measured in
  `compile_commands.json`); only the cosmetic `cp311-cp311` tag dies.
  `build_in_container.sh --wheel` now runs `auditwheel repair --plat
  manylinux_2_34_x86_64` (PySide6 6.12's own baseline: our extension ELF
  references only up to GLIBC_2.14 — measured — but its `Qt_6.12` versioned
  refs resolve only against the Qt PySide6 bundles, which needs glibc ≥ 2.34)
  with a measured `--exclude` set for everything deliberately NOT shipped: Qt6*
  (+ its ICU subtree, pruned) and the pyside/shiboken 6.12 SONAMEs — provided
  by the pinned PySide6 at runtime, grafting copies would load a second Qt and
  violate the one-Qt rule — plus libGLX/libOpenGL (host libglvnd, exactly as
  PySide6 itself needs it). Smoke + parity run against the REPAIRED wheel
  (installed from `dist/repaired/`; repair rewrites the extension RUNPATH from
  the absolute build paths to `$ORIGIN`+graft dir), with tag tripwires
  (`cp310-abi3` before repair, `manylinux_2_34_x86_64` after). Wheel metadata
  pins `PySide6-Essentials~=6.12.0` — not fussiness, but how the extension
  links: DT_NEEDED carries the versioned SONAMEs
  `libpyside6.abi3.so.6.12`/`libshiboken6.abi3.so.6.12` + `Qt_6.12` versioned
  symbol refs. The wheel no longer leaks the Phase F C++ install tree
  (`include/qmn/`, `lib64/*.a` — measured): scikit-build-core
  `install.components = ["python"]` + `COMPONENT python` on the `_qmn` install
  rule. `[tool.cibuildwheel]` config added (manylinux_2_34 image, x86_64,
  repair command mirroring the exclude set) for a future PyPI flow whose
  before-all still needs the Qt 6.12 bootstrap; the shipping v1 path is the
  new CI `wheel` job reusing the pinned container. auditwheel + patchelf (PyPI
  wheel; RHEL9 has neither) are baked into the binding image, since runs
  execute as `--user` and cannot pip at runtime.
- Phase F parity surface (C++ doors + full Gate-1 Python binding): view
  doors `insertTextAt(TextPosition, QString)` / `deleteLineAt(int)` back
  `insert_text`/`delete_line` — riding the SAME user-edit machinery as
  typed keys (undo-bracketing mirror discipline
  `captureEditMark`/`reconcileUndoMarks`, caret normalization, surrogate
  safety) and SELF-GATING on the M19 readOnly flag at entry, caret
  included (the single-caret `deleteSelection()` path reaches the buffer
  without a readOnly check, so the doors guard themselves; the Python
  layer pre-checks and raises ValueError — qtmonaco's error semantics).
  `insertTextAt` parks the caret just past the insert (Monaco
  `executeEdits`); `deleteLineAt` removes the whole line with its '\n'
  and clamps the caret; invalid input is a silent no-op.
  `revealAt(TextPosition, RevealMode)` is the set_cursor
  `moveToPosition` door (reveal-ONLY, caret never moves; M13 auto-unfold
  first), its Center/NearTop/Minimal mirroring Monaco's
  revealPositionInCenter / revealPositionNearTop / revealPosition.
  `textChanged()` now fires from the core EditEvent observer for EVERY
  mutation (typed, paste, drag, programmatic, undo/redo); the shim's
  echo guard keeps `set_text` announcing once per real change.
  The typesystem now covers the WHOLE frozen surface: CodeEditor plus
  its nested records (HighlightSpan/Diagnostic/InlayHint/MatchRange/
  FoldRange as value types) and enums (TokenKind/Severity/RevealMode/
  LineNumbersMode/CurrentLineMode, FindFlag with
  `flags="FindFlags"` — PySide6's own flag-enum shape; a separate
  value-type FindFlags also binds but costs a TU and loses flag-set
  behavior), plus CodeEditorOptions (ctor removed: only
  `CodeEditor::options()` hands one out); PerfStats stays unbound
  (perfStats() self-drops, resetPerfStats() removed). The qmn shim grew
  a `Monaco(CodeEditor)` class mirroring qtmonaco's public API:
  1-based cursor dicts (`current_cursor` property), the set_text ORDER
  (same-value early return → readonly ValueError → TypeError),
  insert_text's line/column rules, delete_line(None) = cursor line,
  the moveToPosition reveal mapping, minimap→overview-ruler, the
  vim-mode warn-only stub, and honest AttributeError for the Gate-2
  absences (open_diffs + LSP hooks). Driver:
  `bindings/tests/parity_monaco.py` (state/numeric assertions, run by
  the container script against build tree AND installed wheel).
  Container build fixes measured on the way: vendored tree-sitter needs
  `runtime/src` on qmn_ts's PRIVATE include path (its internal headers
  include the vendored ICU subset as "unicode/utf8.h"; Arch's system
  /usr/include/unicode masked that on the host, RHEL9 proved it fatal),
  and CMAKE_POSITION_INDEPENDENT_CODE is set for `QMN_BUILD_PYTHON=ON`
  builds — the extension MODULE cannot link our archives otherwise
  ("relocation R_X86_64_32S ... recompile with -fPIC"; Arch's
  default-PIE GCC masked this too).
- Phase F C++ packaging: `install(TARGETS)` + exported namespace `qmn::`
  (`qmn::core`, `qmn::view`, internal `qmn::internal_tree_sitter`),
  `qmnConfig.cmake`/version file (`find_dependency(Qt6 6.6)`), public-
  header allow-list (HighlightEngine/QueryData tree-sitter seam and
  CodeEditorAccessible deliberately not installed), and an external
  consumer smoke (`examples/consumer/`, `find_package(qmn)` against the
  INSTALLED package only; also in both CI jobs) exercising language
  doors, undo, options, decorations and the a11y interface across the
  export boundary. STATIC archives shipped instead of shared (SOVERSION
  is a no-op there — documented deviation from PLAN's freeze line); the
  vendored tree-sitter PRIVATE-static export hole (CMake drops a private
  archive from another STATIC lib's export) closed by shipping
  `libqmn_ts.a` inside the package and re-referencing it from qmn_view
  via `$<INSTALL_INTERFACE:qmn::internal_tree_sitter>`.
- M3 undo/redo, core + view. `TextBuffer` now owns the undo history: every
  `insertAtOffset`/`removeRange` is recorded as an op (`start/end/removed/
  inserted`), grouped into undo steps with auto-coalescing — typing bursts
  merge into one step (64-code-unit cap, newlines break the chain),
  Backspace/Delete runs merge into one chunk without a size cap, and only
  same-kind ops ever coalesce. `beginEditGroup`/`endEditGroup` bracket a
  compound user action into one atomic step (nesting depth-counted, bracketed
  groups never coalesce), `breakUndoCoalescing()` freezes the top chain, and
  `undo()/redo()/undoDepth()/redoDepth()/undoPushSerial()` drive the stacks.
  History caps at 2048 groups / 32 MB of logged text, dropping oldest groups;
  `setText()` wipes both stacks.
- `CodeEditor::undo()/redo()/canUndo()/canRedo()` bound to Ctrl+Z,
  Ctrl+Shift+Z and Ctrl+Y. The view mirrors the core stacks one mark per
  group, so undo/redo restores the caret — and the selection, when the undone
  action consumed one. Caret motion (arrows, click, drag, `setPosition`,
  Ctrl+A) freezes the typing chain, so click-then-type is its own undo step;
  paste/cut are bracketed into single steps, Backspace runs coalesce, Enter
  breaks chains.
- Multiple carets (Phase D1). Alt+Click adds a caret (the clicked caret
  becomes PRIMARY, the old one demotes to an extra); Alt+press on an
  existing caret arms an Alt+Drag that selects inside that slot; plain
  click, middle click, `setPosition()`, `selectAll()` and `setPlainText()`
  collapse the set back to the primary caret. Escape is two-stage: the
  extras drop first, the primary selection second; a third Escape passes
  through. Typed keys, Enter, Backspace/Delete, Ctrl+Backspace/Ctrl+Delete
  (word runs), clipboard cut/paste and every navigation key fan out per
  caret; copy joins ALL slots' selection texts (or the distinct caret lines
  when nothing is selected) with `\n`. One key press is ONE bracketed undo
  group across all carets, and undo/redo restores every slot (the undo mark
  carries the extras). Public surface: `additionalCaretCount()`,
  `additionalCarets()` (doc order), `clearAdditionalCarets()`.
  Normalization after every gesture/edit: exactly-stacked slots fold (the
  primary survives), a selection contained in another dies, a bare caret
  strictly inside another slot's selection dies.
  Deliberate v1 divergences from VS Code, pinned by tests: overlapping
  per-caret edits keep the RIGHTMOST edit and drop the colliding leftward
  one (no merge); paste puts the SAME text at every caret (multi-line
  clipboards are never distributed line-per-caret); whole-line cut lands
  stacked carets at the merged block start and folds them in one action;
  Alt+click does not remove a caret (no toggle); a reverse selection
  extended past its own anchor collapses to zero-length instead of
  re-orienting.
- M4 syntax highlighting (Phase D2), vendored tree-sitter. `third_party/
  tree-sitter/` vendors runtime v0.27.2 (single amalgamation TU) plus
  generated parsers python v0.25.0, json v0.24.8, javascript v0.25.0 with
  their upstream `highlights.scm` (embedded into the build as raw strings;
  pins + sha256 in `VENDORED.md`; only json's copy is locally reordered —
  the pair-key capture moved last — to fit the engine's merge convention).
  The engine, `qmn::view::
  HighlightEngine` (`qmn_ts` stays PRIVATE to `qmn_view`; `src/core/` stays
  QtCore-only), feeds the parser zero-copy from the piece table via
  `TSInputEncodingUTF16LE` — tree-sitter byte offsets are exactly 2× model
  offsets, no transcoding. Every primitive core edit becomes one
  `ts_tree_edit` immediately (new QtCore-only core hooks:
  `setEditObserver` firing one `EditEvent` per piece-table mutation,
  `pieceAt`/`PieceView` zero-copy reader); the reparse itself rides the
  next `paintEvent`. Bench-settled adaptive policy (no threads for editor
  v1 — threading deferred to M13; `tools/bench_ts_split.cpp` measured
  python's incremental full reparse at ~23 ms/keystroke vs ≤0.7 ms for
  viewport-range parses): full-incremental until the measured parse
  exceeds an 8 ms budget, then viewport-range parses anchored at the
  nearest col-0 non-blank line; capture queries are window-scoped
  (`ts_query_cursor_set_byte_range`) on any document ≥ 16k UTF-16 units.
  The policy is invisible through the public API: `highlightSpans()`
  always returns exact spans for the requested window, escalating with at
  most one synchronous full-document pass (`HighlightEngine::spansFor`)
  — pinned by `largeDocViewportPolicyKeepsSpansExact`. Public view API:
  `setLanguage(id)`/`language()`/`availableLanguages()` (python, json,
  javascript; unknown ids fall back to plain text), `highlightSpans(
  start, end)` returning `HighlightSpan{start, end, kind}` in model
  offsets, and `TokenKind` (24-value Q_ENUM: the union of the vendored
  grammars' capture names; the view assigns roles, themes own the colors). Painted colored runs keep the single-layout invariant
  (`QTextLayout::draw` with `FormatRange`s, run edges snapped to grapheme
  cluster boundaries). Captures merge paint-over: later-starting (inner)
  captures win; identical spans resolve to the LATER query pattern —
  tree-sitter master's conflict convention, the one the current upstream
  py/js queries are written for (catch-all `(identifier) @variable`
  first). The v0.27.2 runtime does not evaluate query predicates (its
  cursor emits every syntactically matching capture, probe-verified), so
  the engine applies `#eq?` (exact text equality) and `#match?`
  (unanchored regex search) itself; directives like `#is-not? local`
  pass as satisfied. Pinned by `queryPredicatesFilterRefinedRoles` and
  `jsonKeyQueryPatternWinsOverPlainString`. A/B against the pre-flip
  engine (`tools/bench_highlight`, 100 KB python doc): per-keystroke
  `edit+refresh` mean 9.4 ms vs 7.7 ms, i.e. engine predicate filtering
  costs ≈ +1.7 ms/keystroke there — accepted for correct role resolution.
  Also public: read-only viewport accessors `firstVisibleLine()` and
  `visibleLineCount()`.
- `examples/` highlighting gallery: one demo document per pinned grammar
  (`demo.py`, `demo.json`, `demo.js`), dense in exactly the token roles
  their vendored `highlights.scm` emits — `examples/README.md` carries the
  measured per-grammar role tables and documents which upstream roles
  never fire for structural query reasons (json punctuation, python
  parameter names and `class` header names, js formal parameters).
  `qmn-spike` now picks the grammar from the file suffix
  (`.py`/`.json`/`.js`/`.mjs`/`.cjs`) and accepts `--language
  python|json|javascript` to override.
- M5 decorations + line-number gutter (Phase D3), the design-forward
  Gate-2 bridge: three layers that must express diagnostics, breakpoints
  and inlay hints without new view primitives. Gutter glyph layer
  (breakpoint dots + diagnostic severity icons; fold triangles join at
  M13), whole-line bands under selections (qtmonaco's highlighted-lines
  pair + an opt-in current-line band), inline layer (severity wavy
  underlines, inlay hints painted WITHOUT re-flow — adding re-flow later
  is a rendering refinement, not an API change). All APIs are batch
  replace-all (add = set, update = set again, remove = set without the
  item), so M8/LSP and DAP glue stay thin consumers.
- `setLineNumbersMode(LineNumbersMode::{Off,On,Relative,Interval})`,
  default On (Monaco parity, qtmonaco's `set_line_numbers_mode` row);
  `lineNumberText(line)` exposes the displayed string (Relative =
  distance to the caret line, caret line itself absolute; Interval =
  only 1-based multiples of 10; Monaco behaviors). The digit column is
  `qRound(digits * cellWidth)` and grows at the 9→10-line crossover;
  one breakpoint slot is reserved while ANY breakpoint exists (dots
  never shift the digits), while diagnostic icons ride in the digit's
  right padding — LSP state never re-lays-out the gutter. New x anchor
  `contentLeft()` (= padding + gutterWidth, 0-width when Off) drives
  caret/selection/paint/hit-test, `xForCol`, `positionAt` and the IM
  cursor anchor alike; clicks inside the gutter resolve to col 0.
- Public decoration state: `setDiagnostics(QVector<Diagnostic>)`
  (range + `Severity::{Error,Warning,Information,Hint}` + message held
  for consumer hover, zero-width ranges paint one phantom cell, stored
  sorted), `setBreakpointLines()` (sorted + deduped), `setInlayHints()`
  (sorted by line,col), `setHighlightedLines(start,end)` /
  `clearHighlightedLines()` (inclusive 0-based pair, swapped args
  tolerated; binding converts qtmonaco's 1-based pair),
  `setCurrentLineHighlight(bool)` (off until the set_theme pass picks
  the default). Decoration ink (severity colors, breakpoint red) is a
  fixed VS Code dark constant until `set_theme` routes it through the
  palette.
- M6 find/replace (Phase D4). Public API: `setFindText`/`findText`,
  `setFindFlags`/`findFlags` (`FindFlag::{MatchCase,WholeWord,UseRegex}`,
  Q_FLAG trio, default MatchCase), `findPatternValid()`, `matches()`
  (full sorted `MatchRange` list as model ranges — D4 DoD), `matchCount()`,
  `currentMatch()` (the EFFECTIVE index: counts only while the selection
  covers the match, -1 after any caret move — read-only, never mutated by
  paint/label refreshes), `gotoMatch(index)`, `findNext()`/`findPrevious()`
  (wrap, F3/Shift+F3), `replaceNext(replacement)` (own undo step, caret
  lands at the replacement end, never wraps behind your back),
  `replaceAll(replacement)` (the whole batch is ONE bracketed D1 action;
  returns the count), `showFindBar`/`hideFindBar`/`toggleFindBar`/
  `findBarVisible`/`clearFind`. Shortcuts via standard-key matching:
  Ctrl+F, Ctrl+H, F3, Shift+F3 — they work with the bar closed too (the
  query persists, Monaco parity). The bar is a file-local `FindBar` child
  widget (anon namespace, objectName `qmn-find-bar`) talking only through
  the public API: query + replace rows, Match Case / Whole Word / .*
  toggles, prev/next ▲▼, Replace / All, × close, and a `n/m` count label;
  Esc closes it, the state persists for reopen; top-right anchored
  (4px margin, clamps to a 300px floor at narrow widths — controls
  compress, the bar never vanishes). The D4 confirm step: **Replace All
  is button-only** — Enter/Shift+Enter navigate, Enter in the replace
  row replaces the current match, no key combination ever fires the batch.
- Engine semantics (documented v1 contract): PER-LINE search — matches
  never cross a line break (a pattern mentioning one matches nothing);
  literal queries escape into the same `QRegularExpression` path;
  WholeWord wraps `\b(?:…)\b` (regex-class `\w`, the documented v1
  approximation of Unicode-aware boundaries); an invalid pattern clears
  the match set and `findPatternValid()` tells "invalid" from "no
  matches". Surrogate safety: match bounds snap OUTWARD over split
  surrogate pairs, snapped-equal duplicates merge (PCRE2 steps through a
  pair one unit at a time), and the scan advance is
  `max(rawWidth, 1, from + 1)` — so replacing a match never orphans half
  a pair (surrogate replaceAll pinned by test). Matches recompute
  lazily: any edit marks the set stale and the next paint or find action
  refreshes it (the same at-most-once-per-keypress cadence as the M4
  highlight engine; the set follows Ctrl+Z/Ctrl+Y through the M3 edit
  observer). Painting rides the decoration pass: the match list is
  sorted and the paint binary-searches the viewport window
  (viewport-only renderer preserved).
- M7 overview ruler (Phase E1), the native minimap substitute: a fixed
  44px right-edge strip (`kOverviewRulerWidth`) mapping the WHOLE document
  pixel space `[0, 2*padding + lineCount*lineHeight)` linearly onto the
  strip height — one ratio drives the click gesture, the viewport frame
  and the paint, so the three can never drift apart. Public API:
  `setOverviewRulerEnabled`/`overviewRulerEnabled` (default ON, Monaco
  minimap parity; the binding maps qtmonaco's `set_minimap_enabled` here,
  never onto a Chromium token minimap), `overviewRulerWidth`,
  `overviewRulerGeometry`, `rulerLineAt(y)` and
  `overviewRulerViewportRect` (pure mapping math, the geometry-state
  test surface), plus the `verticalScrollOffset()` viewport getter.
  Gestures: left/middle click or drag inside the strip scrolls
  (clicked line centered, Monaco click-to-center semantics) and never
  moves the caret; middle click never pastes there; the vertical
  scrollbar overlays the strip's right edge, VS Code-style.
  Cost is O(strip height), never O(document): line stripes step by
  `ceil(1/pxPerLine)` (bounded by strip rows), each line read is a
  capped `textRange` window (a 1M-unit line costs one small slice), and
  huge marker sets (breakpoints/diagnostics/find matches) are
  stride-subsampled. Marker layers reuse the M5/M6 inks; ruler chrome
  is deliberately cool-ink (R==G==B) so the warm/red numeric pixel probes
  keep exact-zero negative controls. Painted as the LAST pass over the
  text's right edge. Tests: mapping-vs-duplicated-formula equality per
  strip row, viewport-rect formula across wheel scrolls, disabled-state
  empties, click/drag scroll state assertions, strip-window pixel probes
  (breakpoint red / highlight cool-blue / find warm bands light exactly
  one predicate each).

- M9 horizontal scrolling (Phase E1): the horizontal half of the viewport
  story (soft wrap stays deferred to Gate 2). The text window runs from
  `contentLeft()` to the overview-ruler chrome; the pixel offset lives in
  the same integer space as vScroll and shifts every text-space x (match
  quads, selections, carets, preedit, squiggles, inlay hints — the gutter
  and ruler are chrome and never ride it). Public API:
  `setHorizontalScrollOffset`/`horizontalScrollOffset`,
  `horizontalViewportWidth()` and `maxHorizontalScroll()` (the clamp
  contract: max = docWidth + padding - window), plus the qtmonaco-parity
  hook `setScrollBeyondLastLineEnabled`/`scrollBeyondLastLineEnabled`
  (Monaco's scrollBeyondLastLine; on, totalHeight gains
  `height()-lineHeight_` so the LAST line reaches the viewport top — and
  one formula keeps the vBar clamp, firstVisibleLine and the ruler
  mapping consistent). The doc width is AMBIENT: a visited line's
  phantom-aware px width (same xInLine math as the hit test, exact
  `col*cellWidth` on monospace) joins the extent — the view NEVER walks
  the whole document for the widest line (same no-O(document) rule as the
  ruler); stale widths decay the same ambient way, and `setPlainText`
  resets offset and extent together. `scrollBeyondLastLine` defaults OFF
  — a deliberate divergence from Monaco's ON default that keeps every
  existing end-of-scroll/ruler contract bit-stable; revisit before the
  API freeze. Input: trackpad `angle.x` and Shift+wheel (3 cells per
  notch, mirrors the hBar singleStep; under Shift the vertical axis swaps
  to horizontal, it does not stack), caret-keep-visible flush-to-edge on
  arrows/End/Home (monospace-exact: `ceil(caretX - win + 1)`), horizontal
  drag auto-scroll at the window edges, and an h QScrollBar that stops at
  the ruler chrome (the vBar lives inside the strip's right edge,
  VS Code-style). Paint is windowed: each line pass is clipped to the
  text window and lines fully scrolled past are skipped in O(1) (the
  hitLine visit keeps feeding the ambient extent even for skipped lines).
  Documented v1 trade: per-line glyph tessellation is bounded by the
  `geoMaxUnits` layout budget (~4 viewports wide); past it the far-right
  region of monster lines carries caret/selection/hit-test geometry only
  (phantom cellWidth extrapolation), no painted glyphs. Tests:
  ambient-extent seeding + exact clamp contract, per-arrow-key closed-form
  caret-keep offsets (120 steps), wheel/Shift-wheel axis semantics,
  click mapping through the offset, scroll-past-end flag + ruler-total
  ride-along, and a pixel-band probe (zero-ink control at h=0, then Q
  glyph / selection blend / 2px caret bar ink exactly at predicted
  shifted widget x).
- M13 code folding (Phase E2). Fold ranges come from tree-sitter `@fold`
  captures per grammar (python/javascript/json node lists composed into one
  query by `composeFoldQuery`; every name is filtered through
  `ts_language_symbol_for_name`, so a grammar rename just drops that node
  instead of failing the query); the view's indent fallback
  (`indent(L+1) > indent(L)`, blanks count as no-indent) runs in
  grammar-LESS modes only — with a fold grammar active, nesting is what
  the brackets/syntax say (see Fixed). Public API: `foldableRanges()`,
  `isFoldable(line)`, `isFolded(line)`, `foldLine/unfoldLine/toggleFold`,
  `collapseAll()/expandAll()`, and the ONE view-line map everything routes
  through: `visibleLineTotal()`, `visibleIndexOfModelLine(line)` (-1 =
  hidden), `modelLineForVisibleIndex(i)` (clamped both ways). Painting,
  caret navigation (Up/Down/PageUp/PageDown step SLOTs, jumping a whole
  fold as one unit), selection, gutter, ruler, the v-scroll space
  (`totalHeight()` rides slot space: hidden runs cost no pixels) and every
  hit test ride the map — a click or arrow key can never address a hidden
  line.
- Fold UX: a fixed 18px fold zone at the gutter's right edge
  (`foldZoneWidth()`; gutter Off removes the chrome but the fold API keeps
  working) with ▾/▸ triangles in a fixed cool gray (the warm/red
  decoration pixel probes stay green). Zone clicks toggle WITHOUT moving
  the caret; non-foldable rows fall through to plain caret placement and
  Alt+Click keeps its multi-caret meaning there. Keyboard: Ctrl+Shift+[/]
  fold/unfold at the caret, Ctrl+Alt+[/] collapse-all/expand-all (bracket
  or brace spelling, Meta noise tolerated; the caret is never moved).
  Reveal rule, ONE guard (`ensureCaretVisible`): a caret route that names
  a hidden line opens the containing fold first — and since mouse/keyboard
  are map-routed, only programmatic `setPosition` can name one; a drag
  across a fold never opens it, the selection just spans the hidden text.
- Fold edit bookkeeping (fold state itself is NOT an undoable action —
  documented v1 stance — but edits and undo keep it consistent): the
  buffer observer shifts collapsed ranges by the op's net line delta —
  folds entirely below the edit line shift whole, folds containing it
  shift their END only (a join at the header EOL shortens the body and the
  fold survives), a fold whose end collapses onto its start dies, and
  `setPlainText` resets all fold state. Paint stays O(viewport): foldable
  STARTS resolve inside the paint window (indent ends stay lazy — the
  triangle only needs the start), whole-document fold queries run only on
  explicit user actions (`foldLine`/`collapseAll`), never in a paint pass.
  The ruler rides the same map: its M7 contract recomputes over slot
  space, so hidden lines cost no strip rows and a strip row never maps to
  a hidden line.
- M14 Tab indentation + auto-indent (Phase E3). Soft tabs only: public API
  `setTabStopWidth(int)` (clamped ≥1, default 4 — Monaco's tabSize; a
  change resets the geometry cache and the painter's `QTextOption` tab
  stops, so hit tests and painting agree with the model),
  `setAutoIndentEnabled(bool)` (default ON) and `setTabChangesFocus(bool)`
  (default OFF; ON makes Tab/Backtab `event->ignore()` and hand off to Qt
  focus traversal without touching the model). Plain Tab with one caret
  pads to the next stop boundary right of the caret's VISUAL column
  (a literal `\t` left of the caret counts as its grid advance, a
  mid-band caret only crosses the next boundary); a single-line selection
  under the key is REPLACED, bracketed as one compound undo step, while a
  plain pad stays unbracketed so a Tab burst coalesces like typing. Any
  multi-line selection or extra carets route to `blockIndent()`: every
  line any caret's selection touches gets one stop, MIDDLE lines included,
  the end line excluded only when its END sits at col 0 (the selection
  ends ON it, it doesn't touch it) — one bracketed group, one undo step,
  and every caret remaps through the applied edits (inside a removed
  prefix collapses to the edit start). Shift+Tab is VS Code's "unindent":
  always `blockOutdent()` of the touched whole lines — width w retires to
  `((w-1)/stop)*stop` (a whole stop from a boundary, just the overshoot
  mid-band), a tab never splits, and a col-0 doc records nothing, not even
  an empty bracket. Enter's payload is policy-computed per caret
  (`autoIndentNewline`): leading whitespace rides over, one more stop when
  the caret sits after a trailing `{([:` (whitespace-skipping probe; Enter
  AT col 0 stays plain), and a caret flush inside an empty pair splits it
  — `{|}`, `}|{`, `{|` at EOL (the payload CONJURES the missing closer)
  and `|}` at col 0 — the closer parks on its own line at the parent
  indent and the caret stays on the child line (per-slot `caretTrim` on
  the fan-out commit parks each caret mid-payload); Alt+Enter is the
  documented escape hatch — always a plain `\n`, never the policy. All
  indent math is UTF-16 code units, same as everywhere else.
- M15 caret/mouse gestures (Phase E3, no new public API — behavior only,
  deliberately). Smart Home: Home lands on the first non-blank, and col 0
  only when the caret is ALREADY at the first non-blank — the target is
  derived from the caret position, so there is no smart-Home editor state
  and every other caret motion resets the toggle (unindented lines are
  plain Home and idempotent; blank/EOL targets too; applies per slot
  under multi-caret; End untouched). Double-click selects the word under
  the pointer via the M2 class runs, but as ONE pure run: `wordSelRange`
  pivots right (the run starting at/right of the hit) — pairing
  wordLeftCol with wordRightCol at a class boundary spans TWO runs (
  wordLeftCol skips the space AND the word before it, that is Ctrl+Left
  navigation, not a selection bound), so double-clicking the space
  between words selects exactly that space run; at EOL the run left of
  the hit wins, word-less spots just re-place the caret (Monaco parity).
  Chaining: Qt folds a fast click run into DblClick events, so the chain
  is detected from event timestamps + line + x (slop max(8, cellWidth))
  against `QApplication::doubleClickInterval()`; a re-press at
  mousePress resets it. Triple-click (2nd chained DblClick) selects the
  whole line INCLUDING the trailing newline (caret at next-line col 0;
  last line stops at EOL), and 4th+ clicks grow the span one line per
  click, flipping direction at document edges. A double-click arms a
  WORD DRAG: the selection always covers whole words at both ends (pins
  = the double-clicked word, plus the word under the pointer), release
  disarms and further drags are char-wise again. Ctrl+D (Ctrl only,
  Alt/Meta stay unclaimed): target = the primary selection's text, or
  the caret's word when nothing/whitespace/multi-line is selected (v1:
  occurrences are single-line, plain case-sensitive substring — never
  regex), scanned line-by-line strictly right of the rightmost slot
  edge, never wrapping; a hit becomes a NEW SELECTED extra slot
  (additionalCarets() shows the match END; the new slots are real carets
  so typing fans out over all of them as one undo step), a caret parked
  at its own word start CONVERTS the primary into that word's selection
  instead (VS Code first-press parity, no duplicate slot), and no match
  means: with a selection a no-op (this was the last match), without one
  the caret's word gets selected. The ruler/fold chrome keep their
  gestures: double-clicks there accept-and-no-op, Alt+click double
  events never multi-click. Tests gained a TextPosition QDebug streamer
  so QCOMPARE failures print {line,col} instead of <null>.
- M16 context menu + text DnD (Phase E3, no new public API — user-facing
  behavior; the menu factory + caret-placement rules sit under `protected:`
  as a test seam only, invisible to the binding). Right-click opens a
  QMenu(Cut/Copy/Paste/Select All) whose actions reuse the exact Ctrl-chord
  implementations (M1b whole-line semantics included); Paste alone gates
  on the clipboard having text — and `QClipboard::mimeData()` is NULL
  until the session fills it (and again after a clear(), measured on the
  offscreen plugin), so it is null-checked before deref. Caret rules: a
  right-click outside the selection re-places the caret first (Qt
  convention), inside — inclusive of both edges — keeps the selection
  intact for the menu; ruler and fold-zone right-clicks stay chrome
  guards (accept, no caret, no menu). Drag-out: a press held inside the
  live selection does NOT collapse it; sub-`startDragDistance()` moves
  are swallowed, a never-grown release collapses at the release point,
  and past the threshold a QDrag starts with mime = plain text PLUS a
  private `application/x-qmn-selection` marker
  (`widgetAddressHex:startOffset:endOffset`), `exec(Copy|Move,
  preferred=Move)` (Ctrl at the drop degrades to copy). Drop-in: any
  text payload is accepted (urls count as text — Qt mirrors the uri-list
  into `text()`, so a file-manager drop lands its path); CRLF is
  sanitized like the paste path; a drop over gutter/ruler clamps to the
  text edge via `positionAt` like a click. Internal MOVE (own marker AND
  marker offsets == live primary selection — a foreign widget's or a
  stale selection degrade to copy): the del+ins pair goes through ONE
  bracketed `applyBlockEdits` step (caret pre-parked at the drop offset,
  the remap lands it at the block's end); a drop STRICTLY inside the
  source range is a special-cased caret no-op — the overlapping pair
  must never reach `applyBlockEdits`, whose contract is non-overlapping
  edits. Drag-moves ride `edgeAutoScroll` (the M1 selection-drag helper)
  for autoscroll. Offscreen test traps proven along the way: Qt 6.12's
  `QApplication::notify` routes synthetic DragMove/Drop only to the
  QDragManager's currentTarget (an accepted DragEnter first, DragLeave
  to clean up), and `QDrag::exec` returns NoAction synchronously there.
  9 new slots (161/0/2).
- M17 code font + zoom API. `CodeEditor::setCodeFont(QFont)`/`codeFont()`
  and `setZoomFactor(double)`/`zoomFactor()`/`zoomIn()`/`zoomOut()`/
  `resetZoom()`, with the ladder published as public
  `kZoomFactorStep`/`kZoomFactorMin`/`kZoomFactorMax` (1.25, clamped to
  [0.25, 4.0]). The BASE font is what the setters store; the widget's
  QWidget::font() always mirrors the EFFECTIVE font — base scaled to an
  integer pixel size (pointSizeF as fallback) with PreferNoHinting imposed,
  so the cell-width arithmetic never drifts. Changing either re-measures
  cellWidth/lineHeight/ascent and wipes the geo-cache outright (the font
  is NOT in the cache key); gutter, fold zone, contentLeft, scroll ranges
  and hit testing all re-read the live metrics with no extra invalidation
  of their own (the ambient doc-width extent deliberately stays, M14
  precedent). Chords (VS Code's table, deliberately NOT
  QKeySequence::ZoomIn/Out — the offscreen default table misses the
  canonical Ctrl+=, measured): Ctrl+= / Ctrl++ (Key_Equal|Key_Plus),
  Ctrl+- / Ctrl+_ (Key_Minus|Key_Underscore), Ctrl+0 and the numpad
  Ctrl+. reset — Qt 6.12 has no Key_Kp* constants, the keypad delivers
  the same codes with Qt::KeypadModifier (tolerated), Alt keeps combos
  unclaimed. Ctrl+mouse-wheel is the FONT zoom here (no Chromium-style
  chrome zoom exists): sub-notch trackpad deltas accumulate to whole
  steps, at most 5 per event, and the scroll legs stay fully suppressed;
  a plain wheel resets the accumulator. A raw QWidget::setFont from
  foreign code REBASES: changeEvent sees a font that is not exactly
  scaleFontForZoom(base, factor), adopts it as the new base and returns
  the factor to 1.0, so codeFont() never lies about what is drawn.
  Shiboken-clean (QFont/double only). 6 new slots (167/0/2).
- **M18 auto-close pairs + long-line ruler + current line.** Typing one
  of `()`/`[]`/`{}`/`""`/`''`/`` `` `` (VS Code parity) is claimed by
  `handleAutoClosePair`: per slot it decides Skip > (quote guard) > Wrap >
  Pair > Plain. Skip (closer already at an unselected caret) is pure
  caret motion — no edit, no undo entry, and `moveCarets` grew a
  `freezeChain` param precisely so the hop also leaves the coalescing
  chain alone; a typed closer never wraps or pairs. The quote word-guard
  (`isLetterOrNumber || '_'` touching either side) applies at a BARE
  caret only — prose `don't` stays one char, wrap is never gated. Wrap
  replaces the selection with open+sel+close, caret after the close, ONE
  bracketed step (undo restores the selection whole). Multi-caret: all
  Plain bails to the ordinary typing fan-out, all Skip is a single
  motion pass, mixed rides ONE bracketed fan-out where Skip slots take a
  net-zero replace (closer removed + reinserted identical) to park past
  it — one Ctrl+Z for the whole batch. Backspace with the caret between
  an empty pair removes BOTH sides (textual rule, `pairAroundCol` —
  works on typed/pasted pairs too; single path coalesces, fan-out rides
  the per-press group). `setLongLineRulerColumn(int)` (0=off default,
  negatives clamp, getter verbatim) paints a 1px Text@40 guide at
  `contentLeft + qRound(col*cellWidth) - hScroll`, full height, clipped
  to the text viewport (never under gutter/overview-ruler chrome;
  ambient — no geo-cache or scroll-range change). `CurrentLineMode
  { Off, Background, BackgroundFrame }` (Q_ENUM) replaces the M5 bool:
  default `Background`, wash ink Text@16→30, BackgroundFrame adds a
  cosmetic Text@90 band outline; the old bool setter/getter survive as
  one-line delegates. Shiboken-clean (bool/Q_ENUM/int only). 7 new
  slots (174/0/2).
- **M19 `CodeEditorOptions` (settings object).** `CodeEditor::options()`
  returns a parented child QObject carrying TEN knobs, each with a
  `*Changed` signal: the nine existing editor knobs (lineNumbersMode,
  currentLineMode + the currentLineHighlight bool delegate,
  longLineRulerColumn, tabStopWidth, autoIndentEnabled,
  tabChangesFocus, overviewRulerEnabled, scrollBeyondLastLineEnabled)
  plus TWO options-only settings (the M19 rule: new settings live
  only here): `autoCloseEnabled` (default ON; OFF degrades pair
  typing to plain single-char typing — Pair/Wrap/Skip all die, the
  textual "backspace between an empty pair removes both" rule stays,
  it never claimed pairing) and `setReadOnly`/`isReadOnly` (default
  OFF; VS Code model: EVERY user edit gesture is refused — typing
  incl. IME commit, Enter, Tab/Shift+Tab indentation, Backspace and
  Delete incl. the Ctrl word variant, paste, cut (the clipboard
  stays untouched too), DnD drops (refused at the drag-enter door),
  find/replace ACTIONS, undo/redo — while caret navigation,
  selection, copy, finding and programmatic setPlainText stay fully
  alive; the applyCaretsFanOut/applyBlockEdits entry gates are the
  backstop: a forgotten front door cannot mutate, and callers'
  captureEditMark/reconcile see the zero depth delta and push no
  undo mark). DESIGN note (deliberate deviation from PLAN's literal
  "options-as-store / flat setters become delegates" wording,
  mirror-proxy instead): the EDITOR keeps every value and every
  setter body verbatim — the options setters are one-line
  delegations INTO it (so validation, clamping and invalidation are
  inherited for free and options getters can never drift stale),
  and each editor setter ends `emit options_->xChanged(value)` —
  ONE notification no matter which door the change came through,
  same-value sets stay silent (the early-return guards predate the
  emit), clamped values are notified as-applied. No Q_PROPERTY
  (moc/Shiboken discipline: plain methods + Qt6 signals; the Q_ENUM
  knobs ride QSignalSpy metatypes). 3 new slots (177/0/2).
- **M11 accessibility bridge (QAccessible).** `CodeEditorAccessible`
  (view layer) makes the editor legible to assistive technologies: a
  `QAccessibleWidget` + `QAccessibleTextInterface` + `QAccessible-
  EditableTextInterface` with role EditableText, Name "code editor"
  (a widget property), Value = the whole document (Qt's multiline-
  editor convention) and state {selectableText, multiLine, editable}
  — the M19 lock flips the state to {readOnly, !editable} through the
  options door while the programmatic Value WRITE door keeps working
  (same split as M19). Registration is automatic and needs no app
  wiring: the CodeEditor ctor calls an idempotent `install()` that
  registers one factory keyed on `CodeEditor::staticMetaObject
  .className()` — NOT a hand-spelled "CodeEditor": Q_OBJECT in a
  namespace makes className() QUALIFIED, and the metaObject chain
  means subclasses hit the same entry. Offsets are the RAW document
  frame: 0-based UTF-16 code units INCLUDING the '\n' separators
  (exactly TextBuffer's own frame — `text(from,to)` is `textRange`
  verbatim, clamps and all), no line-number/offset translation layer.
  Boundaries are native over the line model (never materialize the
  whole document): Char/Line/Paragraph native; Line/Paragraph spans
  INCLUDE the trailing '\n' and the before-frame is the Qt default's
  EXACT semantics (line-by-line verified against 6.10's
  textLineBoundary helper: the span terminated by the LAST '\n'
  strictly before the offset; offset ON a '\n' of line 0 fails);
  Word is LINE-LOCAL (letter/number + '_' runs; a '\n' ends the hunt
  — deliberate Gate-1 simplification, documented in the header);
  NoBoundary yields the whole prefix/suffix/document (the Qt default
  fails NoBoundary-before — our friendlier choice, documented);
  Sentence delegates to the Qt base (rare for code, pays the
  whole-doc detour once). The -1 (document end) / -2 (cursor) offset
  conventions and the failure frame ("" with *start=*end=-1) follow
  Qt. Selection is the ONE primary selection (count 0/1): extra
  carets stay AT-invisible (Gate-1), setSelection/addSelection drive
  the primary (reversed ends sort, caret rides endOffset),
  selection(idx!=0) answers the -1/-1 frame. Geometry rides the M13
  view map: characterRect is the GLOBAL rect of the cell (fold-aware
  y through visibleIndexOfModelLine, x through xForCol; EOL/'\n'
  cells clamp to 1px wide), offsetAtPoint is its inverse
  (mapFromGlobal + positionAt), scrollToSubstring is the ensureCaret-
  Visible flush math WITHOUT moving the caret, attributes() returns
  the empty role map with the line's span sans '\n' (Gate-1: no
  syntax roles across the a11y boundary yet). The editable interface
  routes through the editor's own caret doors: insert/replace/delete
  honor the M19 readOnly refusal, ride the undo brackets (Ctrl+Z
  undoes an AT edit as one step) and move the PRIMARY caret (single
  documented deviation for multi-caret states). Live events: cursor-
  Moved/selectionChanged re-emit as TextCursor/TextSelection events,
  the core EditEvent observer re-emits TextInsertEvent and
  TextRemoveEvent — the Remove payload is POSITION only, no text
  (deliberate: the removed text can be MBs; AT queries what it needs)
  — all gated on `QAccessible::isActive()` so inactive apps pay zero
  per-edit cost. Event DELIVERY is not observable offscreen, so the
  4 new slots assert the state/query contracts (interface identity
  through the QAccessible cache, readOnly mirror, offset/caret/
  selection round-trips, boundary frames incl. every fail case,
  char-rect/point-hit round trip, scrollToSubstring flush math +
  caret-never-moves); 181/0/2.

### Changed
- `RevealMode::NearTop` is now an UNCONDITIONAL top-edge flush
  (`CodeEditor::revealAt`), matching Monaco's `revealPositionNearTop`
  measured against monaco.d.ts 0.52.2: that primitive's doc-comment
  carries no "if outside the viewport" clause (the conditional variants
  are the separate `...IfOutsideViewport` APIs), and qtmonaco's
  set_cursor "top" flag calls it. An already-visible line is therefore
  re-flushed; Minimal keeps the conditional edge-flush (it is the
  ensureCaretVisible leg). The mode split has a numeric tripwire pair in
  `revealAtScrollsPerModeAndUnfoldsFolds` (NearTop re-scrolls a visible
  line, Minimal does not).
- The x anchor of all text geometry (caret, selection, painting, hit
  testing, IM anchor) moved from `padding()` to `contentLeft()` =
  padding + gutter width. With the gutter Off the geometry is
  bit-for-bit the pre-M5 position; `padding()` now means the vertical
  chrome only. Widget tests migrated to the new anchor.

### Fixed
- core: M3's undo inverse-capture regression, caught by the Gate-1 bench
  exit criterion. `removeRange` captured the inverse text with a `textRange`
  that walked EVERY piece left of the window (its own comment called it
  "O(pieces-before-end), fine at our piece counts" — the bench document
  disagreed: mean 7 → 37 µs/op on the 1M-line bench, bisected to `ab0f1e0`).
  The walk now prunes with the cached subtree char counts, back to
  O(log n + pieces overlapping the span) — the same walk is also the read
  door for every small view probe (paint space checks, a11y word
  navigation, pair matching), all of which had been paying piece-count
  costs on big documents. `undoStack_` also became a `std::deque`: past the
  2,048-group cap the drop-oldest front-`erase` memmoved the whole window
  per edit (worth another ~2 µs/op). Post-fix `bench_model` on the 61 MiB
  / 1,000,001-line document (GCC 16, -O3, same machine as the v0.1-era
  numbers): setText ~5 ms, mean **7.2 µs/op**, first-edit spike ~20 ms,
  29,973 nodes — the README perf table reproduces on HEAD with the undo
  log present. Tripwires: `textRangeVsReferenceAcrossPieces` (exhaustive +
  random spans over a fragmented document, incl. swapped/clamped/empty
  windows) and `textRangeWalkStaysPrunedWithManyPieces` (1,000
  end-of-document probes on a 20,001-piece document must stay under
  10 µs/probe — the unpruned walk missed it by >5x on any runner).
- M13 fold asymmetry (owner-reported): an edit killing a fold's SOURCE
  (the grammar capture, or the indent pair in grammar-less modes) dropped
  the fold marker of an unfolded fold, but a COLLAPSED one kept its ▸ —
  and its hidden rows — forever, since the marker-persistence branch was
  unconditional. The persistence now has a source re-check: a collapsed
  fold whose header line is no longer foldable by the current source
  AUTO-EXPANDS on that paint, body back and marker gone, fully symmetric
  with the unfolded twin. Grammar modes validate against the windowed
  `@fold` captures; indent modes against the MODEL-level indent pair
  (the fold itself hid line+1, and blank runs skip exactly as the source
  rule does). The check rides the paint-path fold-cache recompute (per
  keystroke `foldsFull()` measured 24ms+ per key on big docs), so it
  costs one O(1) probe per visible collapsed start and never a
  whole-document fold query.
  Test: `foldAutoExpandOnSourceDeath` (both sources × dead and alive).
- M13 fold source slip (owner-reported): the first cut ran the indent
  fallback in ALL modes, so js/json got python-style pseudo-block folds
  following leading whitespace — a deeper-indented continuation or JSON
  key line became a fold start, "nesting depth" tracked indentation. The
  indent scan is now the fallback it was specced to be: grammar-less
  modes, or a language whose fold query failed to compose. With a working
  fold grammar the engine captures are the ONLY source. What the fallback
  used to give grammar modes is now covered BY the grammar: kFoldPython
  gained dictionary/list/set/comprehensions/generator/tuple/parenthesized/
  argument_list/parameters/concatenated_string nodes, kFoldJavascript
  gained call_expression/arguments/formal_parameters — VS Code-like
  multiline bracket folds stay available, single-line captures are
  filtered so one-line literals cost nothing.
  Test: `grammarFoldsFollowBracketsNotIndent`.
- Editing a vendored `highlights.scm` did not re-run CMake configure, so
  incremental builds silently kept the OLD embedded query text
  (`configure_file` is configure-time only). Now the three .scm files are
  `CMAKE_CONFIGURE_DEPENDS` of the `third_party/tree-sitter` directory.
- `TextBuffer`'s constructor never created the add buffer: a document fed
  without a leading `setText()` wrote its pieces into the empty placeholder
  buffer (`buf = 0`), tripping the "piece out of buffer" invariant check.
  Only paths that skip `setText` were affected (exposed by the new cap tests).
- `deleteSelection()` now emits `selectionChanged()` — it was the only path
  annihilating a selection that stayed silent.

### Notes
- Qt 6.12 generic-defaults probe: `QKeySequence::Redo` contains only
  Ctrl+Shift+Z (Ctrl+Y does NOT match), so Ctrl+Y is wired as an explicit
  fallback after the standard-key matches.
- M6 measured traps (both bit hard during development): Qt6 `QFlags(Enum)`
  stores the enumerator VALUE as the mask as-is (no automatic `1<<n`
  shift), so a flag enum with implicit values makes its first enumerator
  (0) an empty mask and `testFlag` on it means "no flags at all" —
  `FindFlag` uses explicit powers of two. And `QStringLiteral` prefixes
  `u""`, so UTF-8 byte hex escapes (`"\xE2\x96\xB2"`) sign-extend into
  mojibake; non-ASCII glyphs there must be `\uXXXX` escapes.
- M13 measured traps: `modelLineForVisibleIndex` CLAMPS, so a foldable
  slot walk bounded only by model lines spins forever when the paint
  window ends at the document end (measured hang on first paint — the
  loop must break on `slot >= visibleLineTotal()`); and libstdc++'s
  `std::binary_search` comparator-argument-order gotchas bit, so the map/
  fold lookups use `lower_bound` + explicit equality everywhere.

## [0.5.0] — 2026-11-09

### Added
- `CodeEditor::xForCol(line, col)`: widget-space x of a text position
  following the glyph engine's cluster advances (public already now because
  M5 decorations need exactly this geometry), and `positionAt(widgetPos)`
  replacing the private grid-based `posFromEvent`. `QWidget::setFont` on the
  editor now works end-to-end: `changeEvent(FontChange)` re-derives cell
  metrics and wipes the layout cache.

### Fixed
- Caret drift on lines containing wide clusters (reported live after
  0.4.0): caret x, selection rectangles, painting and mouse hit-testing now
  share ONE laid-out `QTextLine` per visible line (a fixed, text-keyed LRU
  cache in the view) instead of `col * cellWidth` grid arithmetic. A ZWJ
  family spans 8 code units but only ~1.8 cells of advance — everything
  after it used to slide away from the caret, hit-test and highlight.
  Plain monospace lines keep exact `col * cellWidth` positions (measured
  engine error 0.0), so nothing moved there; a click inside a wide cluster
  floors to the cluster start, and hit-testing keeps the editor-style floor
  semantics (`xToCursor`'s nearest-edge pick is walked back deliberately).
  Qt 6.12 note: `QTextLine::x(pos)/xToPos/cursorRect` are gone — the cache
  builds on `cursorToX`/`xToCursor`, present since Qt 4 and at our 6.6
  floor; a default-constructed `QTextLine` SEGFAULTS on any accessor, so
  every slot use is gated on a `valid` flag. Also measured: on the raster
  paint engine (the widget backing store, both X11 and offscreen)
  `QTextLine::draw`'s pos is the layout TOP-LEFT, not a baseline anchor —
  the engine adds `line.y() + line.ascent()` itself; passing a baseline
  there shifts every drawn line about a line-height below its caret band
  (the first live run of this commit showed exactly that: a fake empty
  line at top, caret a line off the glyphs). New numeric tests include a
  pixel-scan of `grab()` pinning the caret to the layout x (~50px away
  from the old grid position on the probe line) and a per-line ink-band
  assertion catching that draw-anchor class of regression; 55/55 green
  on real X11.

## [0.4.0] — 2026-11-09

### Added
- IME composition (closes Phase C / M2): `inputMethodEvent` renders the
  preedit at the caret with a dotted underline — display-only, it never
  enters the model — and commits arrive through the normal insert path,
  so committed CJK/surrogate text is cluster-safe from the start. Any
  deliberate caret move (keys, mouse, `setPosition`) or document replace
  drops a stale preedit. `inputMethodQuery` answers `ImEnabled`,
  `ImCurrentSelection` and `ImCursorRectangle` (the candidate-window
  anchor trails the preedit, matching the visual caret). Tests drive raw
  `QInputMethodEvent`/`QInputMethodQueryEvent` (Qt 6.12 event shape:
  preedit via ctor, commit via `setCommitString`); 49/49 green on real
  X11.

## [0.3.0] — 2026-11-09

### Added
- M2 word navigation: Ctrl+Left/Right (and Ctrl+Shift to extend) move by
  editor-style word runs (word / space / punctuation classes, VS Code
  `cursorWordRight`/`cursorWordLeft` semantics, deliberately not the ICU
  `Word` boundary), Ctrl+Right then one press crossing the trailing space
  run, Ctrl+Left additionally swallowing the space run before the target
  word. At a line end Ctrl+Right wraps to the next line start (and vice
  versa); at EOL Ctrl+Del joins lines like plain Delete, with a selection
  Ctrl+Del deletes the selection. Targets are always snapped to grapheme
  boundaries.
- M2 grapheme-cluster correctness via `QTextBoundaryFinder` (QtCore,
  ICU-backed): Left/Right arrows move one whole cluster per press (ZWJ
  family sequences, regional-indicator flags, skin-tone modifiers, VS16
  and combining marks measured as single clusters); Backspace/Delete
  remove whole clusters too, superseding the earlier surrogate-pair-only
  guards. A caret sitting inside a cluster (reachable via `setPlainText`,
  `setPosition` or a mid-cluster click) snaps outward on arrows, and
  Backspace/Delete take the WHOLE cluster in both directions, so orphan
  surrogate halves or dangling combining marks can never accumulate.
  `col` numbering stays UTF-16 code units (LSP semantics, deliberate).

### Fixed
- PLAN.md/README M2 tooling note: the earlier "QTextBoundaryRunner
  (Qt ≥ 6.9)" correction was itself wrong — no such class exists in any
  Qt release (verified against the v6.9.0 source tree and the host
  Qt 6.12 headers/symbols); `find_package(Qt6 6.6)` needs no bump.

## [0.2.0] — 2026-11-09

First milestone on the release train (git tag + alpha wheel per milestone).

### Added
- M1b clipboard: Ctrl+C / Ctrl+X / Ctrl+V plus the platform chains matched
  via `QKeySequence` (`Ctrl+Ins`, `Shift+Ins`, `Shift+Del`, Cmd variants on
  macOS). With no selection copy/cut target the whole current line,
  Monaco-style: the non-last line goes with its trailing newline; cutting the
  last line also takes the newline that preceded it (VS Code line-cut
  semantics) so no phantom trailing line appears. Paste replaces any
  selection, normalizes `\r\n`/lone `\r` to `\n`, is a no-op on an empty
  clipboard and never splits a surrogate pair. X11 primary selection: every
  selection (mouse, keyboard, Ctrl+A) mirrors into it and it is released on
  clear/cut; middle-click pastes it at the click position, falling back to
  the regular clipboard where no primary selection exists (Wayland,
  offscreen). Public `copy()`/`cut()`/`paste()`. The suite runs green both
  offscreen (primary-mode tests gate on `supportsSelection()`) and on real
  X11, where all 37 tests execute unskipped.
- PySide6 binding spine (PLAN.md Phase B): the Shiboken6 extension module
  `_qmn` wraps `qmn::view::CodeEditor` + `TextPosition` via the official
  `shiboken_generator_create_binding()` macro; codegen, compile and wheel all
  run in the `bindings/Dockerfile` container (rockylinux:9, PySide6 6.12.0 +
  matching Qt 6.12.0 from pinned mirror archives), driven by
  `bindings/build_in_container.sh`. Packaged with scikit-build-core into a
  `qmn-native` wheel: `_qmn.abi3.so` at site-packages root plus a pure-Python
  `qmn/` shim exposing `qmn.CodeEditor` / `qmn.TextPosition`. Smoke tests
  (build-tree and installed-wheel) assert text round trip, `TextPosition`
  marshalling, `cursorMoved`/`selectionChanged` reaching Python callables, and
  exactly one `libQt6Core.so.6` in the process. Opt-in via
  `-DQMN_BUILD_PYTHON=ON`; host CTest and CI are unaffected.
- M1 selections: Shift+arrows/Home/End/PageUp/PageDown extend from the caret
  (the caret is the active end), Ctrl+Shift+Home/End extend to document
  bounds, Ctrl+A selects all, Escape collapses. Mouse: plain click collapses,
  Shift+click extends, left-drag selects with edge auto-scroll; the caret
  lands at the drag end. Typing/Enter replace the selection; Backspace and
  Delete remove it without touching neighboring text (`selectedText()`,
  `selectedLength()`, `hasSelection()`, `selectionChanged()` signal; the demo
  window title shows cursor position and selection size). Fully covered lines
  paint their selection through EOL using a semi-transparent highlight.
- View-layer edits never split a surrogate pair: Backspace/Delete remove the
  whole pair when adjacent to one (full grapheme clusters remain an M2 item).
- Up/Down navigation on the first/last line now collapses to the line
  start/end (previously it was a no-op, which also made Shift+Down on a
  single-line document select nothing).

### Fixed
- Caret drifted left along the line: cell width was taken from integer
  `QFontMetrics` (e.g. 8px) while the glyph engine advances the pen by the
  font's fractional advance (monospace @14px measures 8.3906px), ~0.39px/col
  drift. The editor now measures the cell width with `QFontMetricsF` (double),
  uses fractional hinting-free metrics (`PreferNoHinting`), places the caret
  at `padding + round(col * cellWidth)`, draws text with a fractional pen
  position, and hit-tests clicks against the same fractional cell grid.
  Regression test: engine advance of a 120-column line must equal
  `120 * cellWidth()` within half a pixel.

## [0.1.0] — 2026-11-09

Initial spike validating the two riskiest layers.

### Added
- `src/core/TextBuffer`: piece-table text model over UTF-16 code units with
  an implicit-treap line index (O(log P) insert/delete and line↔offset
  lookups); debug invariant checking for treap aggregates and heap order.
- `src/view/CodeEditor`: raw-QWidget editor — viewport-culled QPainter line
  painting, blinking caret, keyboard editing (text, Enter, Backspace, Delete,
  arrows, Home/End, PageUp/Down), mouse caret placement, vertical scrolling,
  per-keystroke latency instrumentation.
- `src/app/qmn-spike`: demo/bench harness with `--exit-after-ms` headless
  smoke mode and load-time reporting.
- Tests: property test (2,000 random edits vs naive reference with invariant
  checks after every op) + widget keyboard smoke tests; ctest integration;
  GitHub Actions CI (arch + ubuntu).
- Benchmarks (see README): ~4 ms `setPlainText` for 62 MB, mean ~7 µs per
  random edit inside a 1M-line document.

### Known limitations (v0.1)
- No selection, clipboard, IME, undo/redo, soft wrap, horizontal scrolling,
  syntax highlighting, or grapheme-safe caret movement (UTF-16 code-unit
  semantics; surrogate pairs may be split by programmatic edits, never by the
  view's own input handling).
