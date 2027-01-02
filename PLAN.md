# PLAN

Working plan for qtmonaco-native. Milestones map to the `README.md` roadmap
(M0…M13) and obey the constraints in `AGENTS.md` (layering rule, Shiboken-
wrappable public API, no vision ⇒ numeric assertions only). Toolchain facts
that were *measured* (container, Qt download, macro gotchas, single-Qt rule)
live in `AGENTS.md` — this file is the phase/gate record, not the fact log.
Since 2026-11-30 the file IS the record of history too: closed gates stay
in place (the car close records carry the binding laws, the LEDGER, the
named caps and the fixture lessons), and a careful compaction pass trimmed
only superseded planning prose — the pre-compaction whole (7895 lines) is
retrievable from git (`fb9c82d`) and from the read-only witness copy.

## Status (current at the 2026-11-30 compaction; the original 2026-11-09
## status line is superseded — it described the project at baseline `9666f71`
## with "next up: Phase A", long since done)

GATE 1 froze the editor API at tag `v1.0`; GATE 1.5 closed at `v1.5.0`;
GATE 2 closed at `v1.9.0`/`v1.9.1`; GATE 3 closed at `v1.14.0…v1.20.0`
(S2/Py DEFERRED by owner decision); GATE 4 — the IDE dogfood train —
CLOSED 2026-11-29 at tag `v1.20.0` with the LEDGER's five catches all
CLOSED and NO open entry. **GATE 5 — the USE train — OPENED 2026-11-30:
its opening record is the "GATE 5" section below, written the same day as
this compaction split, after the §measurements it consumes were taken**
(the owner named the train USE on 2026-11-29). **CAR U0 CLOSED at 1.21.0;
CAR U1 (virtual space) DEFERRED BY THE OWNER AT ITS OWN OPENING, 2026-11-30 —
zero code written, the past-EOL band measures 0 of 2 762 live hints newly
paintable (U1's opening record carries the numbers, the four owner semantics
answers kept frozen for a future un-deferral, and both seeds it leaves);
CAR U2 (settings + session + catch #6's save face) IS THE OPEN CAR, OPENED
2026-12-01 — ITS OPENING RECORD IS THE "Car U2" SECTION BELOW, WRITTEN BEFORE any
U2 code, and it carries the owner's five answers as DATA plus the six opening
measurements they were taken from (the tab-open split, the per-engine grammar
attach at 65–77 ms on cpp with ~90% of it inside two `ts_query_new` calls, the
2.5–3.1 ms per-engine residual that made the owner swap his own "lazy" answer for
eager+cache, the interned-query memory slope ~14–16 KB with the json control at
0.0 KB, and the settings/session payload numbers)**. **MACHINE U2-1 (THE LANGUAGE
FACTORY REGISTRY) CLOSED THE SAME DAY: the registry carries FACTORY RECORDS, the
compiled `Language` object appears when an engine asks and its queries are interned
by (grammar, source bytes) and NEVER freed — 12 cpp tabs through the IDE's own doors
went 67.8–73.3 ms/tab → 9.3–9.6 ms/tab, the first document still paying the whole
attach once, and the process peak over those 12 tabs fell ~7.5–7.9 MB; the pair is
interleaved with EACH SIDE LINKED AGAINST ITS OWN TREE (the model-bench law)**. THE
ENTITY THE OWNER ASKS
FOR AT THIS OPENING — "в реестре фабрики классов языков, парсинг query в
конструкторе, лениво" — HAS NO PRIOR RECORD IN THIS TREE (searched: the nearest
neighbours are M23's language-scoped properties and the runtime-extensible grammar
registry), so this car opens it as an owner decision, view-INTERNAL, no public
face. Deferred / owner-excluded
seeds NOT taken into USE (they stay carried): symbol quick-open behind
`LspHub::requestWorkspaceSymbol`, per-producer diagnostics (the LspHub/tasks
coexistence limit), the grapheme train (still owner-excluded), GATE 3's
S2/Py. The gate history below reads top-down: GATE 4 (here, frozen) and
GATE 5 (here, OPEN); GATE 1 → 1.5 → 2 → 3 live in `PLAN-archive.md`.

## Product model — two gates + interlude (decided 2026-11-09; 1.5 added 2026-11-12)

> NOTE (2026-11-30 compaction): this section is kept as the DECISION it was —
> the gates that actually opened later (3, 4) each carry their own opening and
> close records below; where this 2026-11-09 sketch and the shipped reality
> diverge, the gate records win.

**Gate 1 — Code Editor v1.** A complete, self-sufficient native editor
widget: graphemes/IME, undo/redo + multiple carets, syntax highlighting,
gutter + decorations, find/replace, overview ruler, horizontal scroll, code
folding. **Exit DoD:** the same widget usable from **C++** (installed +
CMake-exported package, frozen public headers) **and PySide6** (production
manylinux wheel, plain `pip install` works). No LSP, no DAP, no diff view,
no soft wrap inside Gate 1.

**Gate 2 — IDE surface.** LSP client, DAP-aware features, diff view
(`open_diffs`), soft wrap, remaining qtmonaco parity hooks. Starts only
after the v1 API freeze. Design-forward requirement: the Gate-1
decoration/inline API (Phase D3) must already cover diagnostics,
breakpoints and inlay hints — Gate 2 must never re-operate on the view.

**Gate 1.5 — usability interlude** (owner decision, 2026-11-12): a
post-freeze MINOR train (M20–M24: font/zoom on the settings surface,
indent guides, fold-gutter hover region, language-scoped properties,
themes) runs BETWEEN the two gates; Gate 2 opens only when 1.5 closes.
It widens the frozen v1 surface strictly additively (settings mirror,
theme object, language overrides — v1.x minors on the release train);
view *mapping/geometry* primitives stay exactly as frozen.

Why this shape: the editor alone is a shippable product (writing code
without an IDE is most of real usage), while IDE integration carries its own
failure surface (server/process lifecycle, protocol churn) that must not
gate the editor release. The thin-binding-slice-first logic still holds:
Python bindings freeze the C++ API, and packaging failure modes are cheap to
find early, expensive late — which is why Phase B ran before feature depth.

**Release train** (counterweight to Gate 1's length, decided 2026-11-09):
every completed milestone gets a git tag `v0.x` and an alpha wheel from the
container into `dist/` (its `cp311` tag stays cosmetic until Phase F's real
abi3 retag). Keeps the wheel pipeline hot and progress tangible.

**License** (owner decision, 2026-11-21): **BSD-3-Clause**, copyright
`kai66673`, one `LICENSE` file covering BOTH deliverables (the C++ package
and the `qmn-native` wheel; the wheel declares it via PEP 639 metadata).
Chosen to match the parent qtmonaco; the vendored tree-sitter + grammars
keep their own MIT licenses, every upstream `LICENSE` staying in place under
`third_party/tree-sitter/` (VENDORED.md already records the set). Before
this, the README said "TBD" — a hard blocker for any third-party use.

**Hard ordering rules inside Gate 1:**
- **M2 graphemes before any binding widening** — position semantics change;
  API-freeze rule (risk #6).
- **M4 tree-sitter before M13 folding** — fold ranges come from the AST.
- **M9 h-scroll before M13 folding** — E1/E2 together are one deliberate
  view-line-mapping effort (model line ↔ visible line map), not scattered
  features. Folding makes lines *disappear* from the viewport; h-scroll
  already failed once (risk #3).


---

## CLOSED GATES — archived (2026-11-30, owner decision at the compaction pass)

GATE 1 (Phases 0–F), GATE 1.5 (M20–M24) and GATE 2 (M25/M10/M8 + the glue
shelf + DAP car 4) and GATE 3 (cars 0/B/C/D/E/S1, S2/Py DEFERRED) are kept
in `PLAN-archive.md`, moved WHOLE: no line edited, the split commit carries
the md5 table of every moved segment and a read-only witness copy stands at
`/tmp/opencode/PLAN.md.bak-2026-11-30` (git `fb9c82d` for the pre-split whole).
Read that file for: the frozen-surface history, the M8/M10/M25 design+close
records, the shelf's G1–G3 promotion, the DAP probe ritual, car D's
multi-observer law, car E's wheel/answer-door records, S1's tour table, and
the S2/Py deferral records. This file now holds: the product-model sketch
and hard ordering rules above (the archived sections cite them, so they stay
live), **GATE 4 — the IDE dogfood train (the freshest law source; its car
records I0…I6 carry the LEDGER, the named caps, the fixture laws and the
spawn laws the next train reads)**, and Top risks. New gates open HERE.

# GATE 4 — the IDE dogfood train (opened 2026-11-28, owner decision)

**STATUS (2026-11-28): cars I0+I1 CLOSED at 1.15.0; car I2 CLOSED at
1.16.0 the SAME DAY** — the pair landed and closed as ONE version
exactly as the version-rhythm record planned, and I2 rode its own
single-car close per the same rhythm. The LEDGER rule paid its first
TWO fares: catch #1 (no public programmatic-selection door) was found
by the app living only on the exported surface, written before any
workaround, and CLOSED the same car additively (`CodeEditor::
setSelection` public + tripwire; the a11y-channel workaround was NOT
taken); catch #2 (no file-pool enumeration face for quick-open) the
same shape — the impossible-query trick was NOT taken, the engine
grew the LIST face (`startList` + `fileListed`, contents never read).
The wheel half of both close rituals rode whole: the container
rebuilt/repaired `qmn_native-1.15.0` and `qmn_native-1.16.0`, the
`--codegen` rejected-log set rode BOTH-WAYS diffs against the archived
1.13.0 baseline and the 1.15.0 set — 1824 lines, ZERO delta at both
closes; `setSelection` got a LIVE presence+behaviour pin against the
REPAIRED 1.15.0 wheel (callable through the wheel, produced the
expected selection); pydemo's fourth literal + its headless smoke
green at both wheels. **I3 CLOSED at 1.17.0, I4 at 1.18.0 and I5 at
1.19.0 (each car's own record below) — the ORDERED train I0…I5 is now
COMPLETE as ordered. The OWNER ANSWERED that question at the very next session
(2026-11-29): **GATE 4 does NOT close yet — car I6 is OPENED as the diff-export
car**, the car that answers catch #3 at its own level (the layer's promotion to a
real export is a GATE-level decision, and the gate made it). Ordering stays
DECIDED (see the train line): I6 is the last car of the gate unless the owner
opens another.** **I6 CLOSED AT 1.20.0, AND THE OWNER ANSWERED THE GATE QUESTION THE SAME DAY (2026-11-29): GATE 4 CLOSES — the ordered train I0…I6 is the gate's whole shape, no car I7 is opened, the tag is `v1.20.0` and the push is authorized. The gate-close record is the block at the end of this section, after the I6 close record.**

**WHY (the owner's words, paraphrased):** a showcase that mirrors
itself proves the surface is SELF-consistent; it does not prove the
surface is USEFUL. The strongest test a text-editor library can get is
an application living inside it — so the gate's product is a small but
FULL IDE, `qmn-ide-demo`, built ONLY through the exported/public doors,
while the real deliverable is what the walk exposes: API holes (the
LEDGER), library seams worth promoting, and the binding shape those
seams must keep. The IDE is a means; the honest library is the end.

**CONSTANTS (never in question):** the frozen surface widens only
additively; every public door speaks Shiboken-wrappable plain Qt types
(car E's law: a Python-facing route for a callback rides a SIGNAL, not
a `std::function`); a leg that cannot run prints as a skip, never as a
pass; ctest is the far-side oracle where a far side exists (fakeserver/
dapfake class — CI-built spawn IS allowed; clangd/live adapters are not
CI guarantees, the `--lsp` no-guarantee law rides every new test face);
no vision — every IDE face is pinned programmatically (state/numbers).

**THE LEDGER rule (this gate's core ritual):** whenever the IDE needs
a door the shelf does not have, the hole gets written in the ledger
BEFORE any workaround; the fix lands as an ADDITIVE door in the car
that needs it, with its own tripwires, and if the door crosses the
wheel it rides the three-copies + rejected-log audit like every other
crossing. Seeds already known from the S1-era surface audit (closed
when a consumer actually asks):
- `LspHub::requestDocumentSymbol` — the outline sidebar (I3);
- `LspHub::requestWorkspaceSymbol` — symbol quick-open (decide at I2);
- a possible M5 decoration KIND for gutter/git stripes (I5 — check what
  the five shipped decoration records cover before declaring the hole);
- a possible read-only editor mode for the task-OUTPUT panel (I4 —
  check `CodeEditor`'s surface at I4 opening; if a door exists, the
  output panel is a dogfooded editor; if not, ledger first).

**LEDGER catch #1 (FOUND and CLOSED at car I1, 2026-11-28):** the panel's
reveal (open the row's file, caret + selection on the match) hit a real
hole — `CodeEditor::setSelection(anchor, caret)` was PRIVATE machinery:
the frozen public surface carried only `selectAll`/`clearSelection` plus
the M11 a11y text-interface `setSelection` channel for programmatic
selection. The hole went into the ledger BEFORE any workaround, and the
workaround (driving the a11y channel from app code) was NOT taken: the
fix landed the same car as an ADDITIVE widening — the raw door that the
a11y bridge and the diff machinery already route through became PUBLIC
(contract written at the declaration: both ends clamped through
`clampPos`, reversed ends legal because read/draw sort, the CARET is the
second argument, D1 single-caret law — extra carets cleared, any edit
chain broken, `cursorMoved` + `selectionChanged` fire on EVERY write
including a collapse, the view scrolls itself). Tripwire:
`tst_codeeditor::programmaticSetSelectionDoorReveals` (signals count,
clamped/reversed/cross-line faces, the collapse face tells the truth).
Wheel shape: a plain-Qt-typed door on the ALREADY-bound `CodeEditor` —
m7's precedent, NO three-copies edit; the close-ritual `--codegen` audit
must find it in the generated wrapper and its ABSENCE from the rejected
log (both directions checked, as always).

**LIBRARY-PROMOTION law (G1's precedent, stated general):** app code
becomes a library when it earns a SECOND user — with one exception:
code born headless and pure MAY start as a library on day one (the
`src/search/` case, I1). A promoted/seeded library is QtCore-only
(headless, benchmarkable, fuzzable — the core/diff class), keeps its
public records plain-Qt-typed, and delivers results through SIGNALS on
a QObject. Promotions happen at CAR BOUNDARIES with their own record —
never mid-car surgery (this is what tempts refactor of `qmn_demo_app`
mid-gate: resist, write the candidate down instead).

**ctest shape:** every new lib grows its own guiless ctest entry (the
textbuffer/diff precedent); the IDE app grows as STATIC lib + thin
main (`qmn_ide_app` + `qmn-ide-demo`, the `qmn_demo_app`/`tst_demo`
pattern) so its faces are drivable offscreen from `tst_ide`.

**Version rhythm:** every car close bumps the package (Gate precedent);
I0+I1 are planned to land and close as ONE version (1.15.0 target —
the two cars are one shape: an app skeleton + the lib it consumes;
revisit at close if I1 slips).

## Train ordering (DECIDED 2026-11-28): I0 → I1 → I2 → I3 → I4 → I5; I6 OPENED at
the I5-close answer (2026-11-29, owner decision)

### Car I0 — `qmn-ide-demo` skeleton: project folder, tree, tabs

- New target pair in `src/app/ide/` (or `src/app/` siblings, mirror the
  qmn-demo shape): `qmn_ide_app` STATIC lib + thin `qmn-ide-demo` main;
  links `qmn::view` + `qmn::glue` (PRIVATE, like demo — no glue type in
  an app-defined header beyond forward-decls).
- The window: a sidebar dock (`QTreeView` over `QFileSystemModel` —
  Qt's own tree, app code, nothing to promote; the qmn code is only
  the open-on-double-click), the tab area (`CodeEditor` tabs), the
  status bar (the SAME `messageChanged` visibility route the tour
  reads — keep that channel honest for future tour legs), a project =
  the folder from argv (`qmn-ide-demo <dir>`) or a folder dialog;
  `.qmn/lsp.json` pickup and the `--lsp`/`--dap` door shapes ride
  UNCHANGED from the demo.
- FIRST REAL PRESSURE POINT, deliberately: the IDE keeps ONE tab per
  path — opening the same file twice FOCUSES the existing tab. The
  second tab-group story (same document, two views, ONE `didOpen`) is
  car D's feature; the IDE is its first real consumer, and `tst_ide`
  pins: double-open → one registration, one `didOpen` (the fakeserver-
  style far side is unavailable in tst_ide — the pin rides the glue's
  own `clientForUri`/registration reads, the tst_glue class), plus the
  file-tree not double-listing.
- I0 carries NO search, NO terminal (OUT OF SCOPE by owner decision —
  a terminal drags PTY/pixel questions far from the library's honesty),
  NO git (I5).
- DoD: binary opens with a real project dir, tree-open → tab (offscreen
  drivable), same-file double-open pin, headless `--exit-after-ms`
  exit-0 face, ctest GAINS `ide` (offscreen; NO server spawn; the
  no-guarantee law rides).

**I0 CLOSED 2026-11-28 (rides the 1.15.0 pair-close) — what the code
actually says:**
- The pair landed as `src/app/` SIBLINGS (not an `ide/` subdir):
  `qmn_ide_app` STATIC (`IdeWindow.cpp`) + thin `ide_main.cpp`;
  `qmn_glue` + `qmn_search` linked PRIVATE — `tst_ide` compiles against
  `IdeWindow.hpp` (glue/search types stay fwd-decl'd behind unique_ptrs,
  the AGENTS app-header law) and never names one itself.
- The project door `openProject(dir)` is EARLIER than the demo's
  first-openPath root: the tree root, the session's workspace root and
  the `.qmn/lsp.json` fold all land on this one door; the CLI face names
  it from argv and refuses a FILE root LOUD (stderr + exit 1, measured).
- The ONE-tab law pinned AS ADOPTED: a re-open FOCUSES (tab count stays,
  the status bar says the focus happened — never silence), and a
  LEXICAL variant of the same path (`dir/./file`) focuses the same tab
  (tab key = the normalized absolute path). DEVIATION from the car
  sketch, stated honestly: the sketch asked tst_ide to pin "one
  registration, one didOpen" through glue registration reads — tst_ide
  has NO such reading door (adding one was rejected: an observation door
  the app itself does not need), so that face stays tst_glue's JOIN
  territory and the IDE pin rides the tab-count + focus-message face.
  When a later car gives the IDE a second-VIEW face, that is the moment
  the JOIN story appears in the IDE with its own record — not now.
- `tst_ide` (offscreen, `QTEST_MAIN`): 11 slots green — project door
  round-trip, tab/language faces (session suffix table; unmapped suffix
  honest plain), the failed-open face (false + non-modal status message),
  one-tab + close/reopen (no squatter), the panel faces (see I1), and
  the `--lsp` door slot mirrors tst_demo's law whole: the ONE hub slot
  opens only UNCLAIMED languages, nothing ever spawns.
- Headless faces measured: `qmn-ide-demo examples --exit-after-ms 300`
  exit 0; a file as the project root exits 1 LOUD.

### Car I1 — `src/search/`: the engine library + Find-in-Files panel

- The FIRST new layer since the Gate-2 five: `src/search/`, export set
  `qmn::search`, **QtCore ONLY** — headless like core/diff, its own
  guiless ctest entry from day one (born-headless promotion exception,
  stated above). The IDE app PRIVATE-links it (the `qmn_view`⟶
  `qmn::diff` precedent's mechanism: internal export target is NOT
  needed here — search is a real export set the app links directly).
- TWO faces on one engine: (a) the PROJECT walk — bounded recursive
  scan of the project dir with the walk CONTRACT pinned by tests:
  hidden entries skipped, binary sniff (a NUL in the first read chunk
  skips the file), size cap, hard-skips (`.git`), plus the user's
  ignore globs later cars may add (NOT I1's question); (b) the
  IN-BUFFER face over an open document's text — the same engine fed a
  `QString` (the 0-based UTF-16-code-unit `[start,end)` law holds for
  its offsets, exactly like everywhere else).
- PUBLIC shape (wrappability from birth): records
  `SearchQuery{text, caseSensitive, wholeWord, isRegex}`,
  `MatchSpan{startCol, endCol}`, `FileMatch{filePath, line, spans,
  preview}` — plain Qt types only; the searcher is a QObject with
  `start(query, roots)` / `cancel()` / progress + results as SIGNALS
  (car E's law — a Python-facing callback route is a signal); a bogus
  REGEX pattern is a loud QUERY-REFUSAL record, never a crash and
  never an empty-looking success. The fixed-string path never compiles
  a regex (the perf path); wholeWord rides word-boundary handling on
  the regex path.
- TESTS are the heart (guiless, deterministic): property test against
  a NAIVE `QString::indexOf`-style reference on a `QTemporaryDir`
  corpus generated with a FIXED seed (the `tst_textbuffer` style), the
  case/wholeWord/regex faces, the walk-contract faces (binary skip,
  size cap, hidden skip), the cancel leg (a half-scan cancels and
  reports honestly, NOT zero-results-as-success), and the UTF-16
  column pins — a match AFTER an astral character must speak UTF-16
  UNITS (this leg is what catches the byte-offset slip; the tree-sitter
  2× trap's sibling class).
- The PANEL (in the IDE): a query row (case/word/regex toggles) +
  results tree; double-click opens the file (or focuses the tab) and
  the caret lands + the selection reveals the match — pinned
  offscreen through `tst_ide` (counts, caret, selection text). Status
  bar: the Russian UX law keeps working (`N файлов, M совпадений,
  K пропущено`).
- Bounded perf face (a MEASURED record, not a frozen ctest pin):
  `tools/bench_search.cpp` (the `bench_model` precedent) over a
  generated corpus; the DoD records the measured number, and the
  ctest pins the CAP behavior instead of wall-clock (the AGENTS
  vacuous-pass style for timing).
- DoD: ctest 8 entries (search guiless + ide offscreen both green),
  the panel faces in tst_ide, the measured bench number in the record;
  the engine scanned against the repo's OWN tree as a smoke whose
  COUNT is a recorded measurement, not a pin (trees drift).

**I1 CLOSED 2026-11-28 (rides the 1.15.0 pair-close) — the honest
shape, code over sketch:**
- `src/search/` shipped as sketched: QtCore-ONLY, real export set
  `qmn::search` (core-shape install, NOT the internal_diff link-only
  mechanism), the app PRIVATE-links it, `tst_search` GUITLESS from day
  one. (The DoD's "ctest 8 entries" was a COUNT SLIP in the plan — the
  head rode 7 entries; search + ide make NINE, all green.)
- The public records deviate from the sketch in ONE way and the record
  says so: `FileMatch{filePath, lines}` NESTS a per-line
  `LineMatch{line, spans, lineText}` (the panel needs whole-file groups
  and per-line rows; the sketch's flat line/spans/preview spelling
  cannot carry a file's many lines). `lineText` IS the capped PREVIEW
  (240 units + '…', cap+1 length; the CR of a CRLF line is stripped for
  PRINT only — spans speak the raw between-`'\n'` slice). Query/refusal/
  walk-knobs/stopReason prefixes all froze as written at the door
  (header): `""`, `"query: …"`, `"root: …"`, `"cancelled"`,
  `"budget: …"`; refusal faces emit `finished` SYNCHRONOUSLY inside
  `start()` — the connect-before-start law written at the door, paid
  once in the panel's CTOR.
- A real semantic divergence CAUGHT AT WRITING TIME and kept as a named
  tripwire (`tst_search::wholeWordNestedSlide`): the non-overlap law
  binds ACCEPTED matches only — a REJECTED wholeWord occurrence must
  SLIDE one position, never skip past its window ("a.a" over "xa.a.a":
  the occurrence at 1 has a dirty left boundary, the nested one at 3 is
  clean; jump-past-window answers ZERO hits, slide answers exactly
  3-6). The fixed-string `indexOf` loop and the regex pattern-wrap face
  (PCRE slides lookaround-failed starts by itself) agree at 3-6; the
  naive reference carries its OWN slide loop — three mechanisms, one
  answer, that is the pin. Documented seam kept OUT of the corpus on
  purpose: regex `\w` with unicode properties covers combining MARKS,
  which the shared letter/number/'_' boundary class does not — a face-
  agreement question for the ledger IF a consumer ever needs marks.
- `tst_search` (guiless): 19 slots — the FIXED-SEED (0xC0FFEE) corpus
  vs a NAIVE per-position reference (the wholeWord-regex face pairs two
  DIFFERENT mechanisms: the engine's lookaround-wrap vs the reference's
  raw-iterator + manual boundary check + manual slide), the astral-
  column UTF-16 legs (the tree-sitter-2× trap's sibling class), the
  walk-contract faces (binary NUL sniff, stat-first size cap, hidden +
  `.git` default-skip and their un-skipped faces, maxDepth, budget cap,
  the cancel leg's honest "cancelled" never a clean zero), the
  scanFile≡scanText face-agreement, and the synchronous-refusal +
  reentry legs.
- The PANEL (I1's half in the IDE): query row + case/word/regex toggles,
  the results tree (file groups, matched-LINE leaves), rows → the engine
  walk's own deterministic order (the engine sorts per-directory
  codepoint-order, locale-INDEPENDENT — spelled inside the engine, not
  the locale-aware `QDir::Name` sort); row activation opens-or-focuses
  the file and reveals caret+selection through the PUBLIC view doors
  (that is LEDGER catch #1 above, closed in this same car). Panel read
  doors `searchResultRowCount/searchResultFileAt/searchResultLineAt/
  searchSummary` are the tst_ide observation channel (app-level doors,
  NOT library widenings — the engine keeps no row-flattening concept,
  that is the panel's own model). `tst_ide` pins rows/lines out-of-range
  honesty, the reveal faces (caret at span END, selectedText == the
  needle), the refusal faces riding the engine's MACHINE reason verbatim
  inside the Russian UX, and the panel-level cancel face ("остановлен ·
  частичный", never the completed spelling).
- The MEASURED perf record (`tools/bench_search.cpp`, the bench_model
  precedent — release-built archive, this time `-fPIC`-linked: THIS TU
  destructs inline QByteArray temporaries and a direct PC32 reference
  to Qt's PROTECTED `QByteArray::_empty` gets a copy relocation the
  linker REJECTS in a PIE link — the bare bench_model recipe does not
  ride on that luck, the trap line sits at the tool header):
  * generated corpus (seeded, 500 files × 400 lines ≈ 16.3 MB UTF-16,
    "const" fixed-string, caps OFF): BEST of 3 event-loop-paced walks
    **81 ms** (162 µs/file, 449 566 spans reported); pure `scanText`
    face **73 ms** over the same corpus in one buffer;
  * the repo's OWN tree smoke (working tree incl. `build/`, .git
    default-skipped): **142 ms** best of 3, 1510 files scanned / 368
    skipped / 16 241 matches, pure face 53.6 MB in 80 ms — a snapshot
    measurement of one day's tree, NOT a pin (the DoD's own law).
  ctest pins the CAP faces (budget/cancel/sizes), never wall-clock —
  the vacuous-pass law rides the timing class.
- The wheel crossing of `qmn::search` was NOT taken at this close: the
  library is wrappable BY CONSTRUCTION (plain-Qt records, signal
  routes — the header states it) but no consumer asked for a Python
  face yet; the crossing is a three-copies entry whenever one does.

### Car I2 stub — quick open + command palette

`Ctrl+P` fuzzy file finder (rides I1's walker for the file list +
app-local fuzzy scoring; the `qmn::fuzzy` promotion decision is taken
AT this car: if quick-open AND the palette AND a search-boost all use
the scorer, it promotes per the law — headless QtCore lib with a
subsequence-soundness property test vs a brute-force reference, fixed
seed). `Ctrl+Shift+P` over the window's own command registry. Symbol
quick-open decides here: grep-style vs the ledger's
`requestWorkspaceSymbol` door. Chord-table law: NEVER re-bind a frozen
view chord (F7 is diff-nav since S1 — the IDE's palette chords must
mask against the view's keymap table at I2 opening).

**I2 CLOSED 2026-11-28 (rides its own 1.16.0 single-car close) — quick
open + command palette shipped; two LEDGER rulings and one promotion,
each told honestly:**

- THE FUZZY PROMOTION: the stub's conjunction (quick-open AND palette
  AND a search-boost all using the scorer) did NOT fully materialize —
  TWO users ride it (quick-open, the palette); the search-boost is NOT
  shipped (the Find-in-Files row order law pinned at I1 is the engine's
  WALK order, and re-ranking shipped rows was not a feature this car
  was asked for). The promotion was taken ANYWAY under the same
  born-headless exception `src/search/` rode at I1, and the reason is
  written at the boundary: this car's real test deliverable is the
  subsequence-soundness property pair vs a brute-force reference, and
  that needs a LINKABLE face (a static helper in the app TU cannot be
  property-tested from a foreign binary); the scorer also earns its
  living as a REAL export set `qmn::fuzzy` (QtCore ONLY, own GUITLESS
  ctest entry, plain-Qt records — wrappable by construction, wheel
  crossing NOT taken, no Python consumer asked). The law's mechanism
  (promotion only at a car boundary, never mid-car surgery) was paid;
  the strict three-user condition was a SUFFICIENT trigger, and where
  it did not fire the deviation is recorded here rather than quietly
  kept.
- THE SCORER LAW froze at the header and is pinned from BOTH
  mechanisms: score = Σ per matched char (start/boundary/camelCase +4,
  base +1 — the boundary set " \t/\\_-:.~" spelled in the law, not a
  class reference) + Σ per ADJACENT PAIR +2, taken as the MAX TOTAL
  over all embeddings — adjacency is a PAIR bonus INSIDE one embedding,
  never an occurrence property (`tst_fuzzy::
  adjacencyIsPairBonusNotOccurrenceProperty` pins the two-sided
  reading: a consecutive occurrence NOT in the reported max vector
  carries no bonus); ties between max-total embeddings resolve to the
  LEXICALLY EARLIEST position vector — the DP enforces it with the
  greedy left-to-right walk ("smallest position that can still COMPLETE
  to max"), the brute-force reference walks embeddings in lex order and
  keeps only STRICT improvements; the empty needle MATCHES (score 0,
  empty positions — the caller shows its unfiltered list); a needle
  longer than the haystack never matches (LENGTH decides); SIMPLE case
  folding only (`toLower` both sides — the documented 'ß'/'SS' seam,
  pinned both directions); offsets are UTF-16 code-unit indices (the
  astral surrogate legs pin it — the tree-sitter-2× trap's sibling
  class).
- THE DP'S WRONG FIRST ATTEMPT, told as it happened: the first
  reconstruction decided each step from PREFIX-OPTIMAL prefix scores —
  FALSE (a max embedding's prefix need not be prefix-optimal: "ab" in
  "aab" puts the lex-earliest max vector through position 0, which the
  prefix-optimal 'a' at 1 cannot complete to); caught at writing time
  and replaced by the greedy carrying the FACTUAL prefix score along
  the chosen chain. Two more slips fell to the pair before any pin was
  trusted: a step-0 transition that counted adjacency for the FIRST
  matched char, and a max-chain that dropped the sentinel identity at
  the row edge. The hand-computed "pins" in the first local driver
  carried GUESSED expectations that were wrong ("ab" in "aab" cannot
  embed at 0,1 at all) — the naive reference was the ORACLE and the
  lesson rode the record: hand-computed score tables are claims, the
  reference decides. Final pair: 40 000 fixed-seed (0xC0FFEE) pairs,
  ZERO mismatches, 513 tie-class legs (the agreement is never vacuous);
  plus a THIRD-mechanism self-consistency leg: the reported vector
  embeds the needle and its total recomputes to the reported score.
- LEDGER CATCH #2 (written before the workaround, closed the same
  car): quick-open needs the pool of EVERY listed file, and the I1
  query walk's signals carry only MATCHED and SKIPPED files — a
  scanned-clean miss is silent, and no never-matching-query trick
  enumerates names without reading every file's contents. The
  impossible-query face was NOT taken; the missing door was granted
  ADDITIVELY: `SearchSession::startList(root)` + the `fileListed
  (filePath)` signal — the SAME tree walk, filters, pacing, budget caps
  and frozen stop faces, but contents are NEVER READ (no size decision,
  no binary sniff, no `fileSkipped`; the list face's matched/skipped
  counts are honest ZEROS — the content decisions belong to the OPEN,
  not to the list). `fileListed` fires ONLY in list mode: the I1 signal
  contract rides UNCHANGED, pinned both ways by the leg where the QUERY
  walk never emits it. The list root refusal lands SYNCHRONOUSLY inside
  `startList` — the connect-before-start law paid again at the pool's
  CTOR connections.
- THE QUICK-OPEN LAW (IDE side): the pool re-arms at the SAME project
  door the tree re-arms at; a mid-walk `openProject` takes the cancel→
  pending→restart-inside-`finished` seam (the engine retires `walk_`
  before the emit — its own sanctioned restart face), pinned by
  `poolReplacesOnProjectSwitchSeam`: two openProject calls with NO
  event-loop beat between, and the pool ends as project B's set, WHOLE
  and ONLY B's. The ranking law froze: empty needle = the POOL's walk
  order (the scorer is never called); otherwise fuzzy score DESC, ties
  by the displayed project-relative path CODEPOINT ASC — a total order.
  The scorer scores the DISPLAY string — what the user reads is what
  gets matched (the absolute path's shared root would dilute every
  boundary seam). The row cap `kQuickOpenMaxRows = 50` TRUNCATES
  VISIBLY (the summary spells the hidden count — the skip-honesty law),
  a still-filling pool is a VISIBLE face ("… ещё строится"), no project
  is a LOUD refusal, never a silent zero list. Activation rides the
  openFile truth whole (the one-tab law included): success closes the
  overlay; a FALSE keeps it open (another row may still be the truth)
  and the status bar carries the failure — the vanished-file leg pins
  false + popup-survives + "Не удалось" + the other rows still working.
- THE PALETTE LAW: the window's OWN registry, built ONCE in the ctor in
  a frozen order (quick-open, command-palette, find-in-files-focus,
  close-tab); empty needle = REGISTRY order; the filter is fuzzy over
  LABELS, score DESC, ties by REGISTRY ORDER (the tie law); commands
  run CLOSE-then-RUN, pinned by the ordering face — the quick-open
  command run FROM the palette leaves the palette hidden and quick-open
  UP (a post-run hide would have killed it); out-of-range run = false,
  NOTHING ran; the idempotence guard: re-triggering the ALREADY-open
  overlay (chord or command) is a NO-OP — a retriger never wipes the
  query being typed — while the OTHER popup still switches through the
  same close-first seam.
- SYMBOL QUICK-OPEN DECIDED (the stub's question): NOT shipped at I2.
  grep-style symbol quick-open is Find-in-Files in a hat (the I1 engine
  already answers text-symbol search through the pinned panel), and the
  GOOD face needs `LspHub::requestWorkspaceSymbol` — the ledger SEED
  that belongs to car I3's LSP-depth plan, where the door gets asked
  as part of that shelf widening. A half-face shipped now would be the
  workaround the ledger law refuses; the seed rides I3.
- THE CHORD-TABLE AUDIT (the stub's law, paid at this car): I2 adds
  exactly THREE window chords — Ctrl+P, Ctrl+Shift+P, Ctrl+W — and the
  VIEW's frozen keymap table contains NO Key_P and NO Key_W ever (its
  Ctrl set: A/C/V/X/Z/Y/D/Return + the nav set; Tab/BackTab; Escape;
  F7/Shift+F7 are the S1 diff-nav chords). The mask face is TRIPWIRED
  by `paletteChordsRideTheWindowNotTheView`: the chords reach the
  WINDOW while the editor keeps focus and the document stays byte-
  identical. Ctrl+F7/Alt+F7 stay free (the S1 masking policy rides);
  F7/Shift+F7 ride UNBOUND in the IDE (no diff mode there yet). The
  popup's Esc is a CHILD-scoped shortcut (`WidgetWithChildrenShortcut`)
  — the view's frozen Escape stays the editor's own while the EDITOR
  holds focus.
- TESTS: ctest GROWS to TEN entries (`fuzzy` GUITLESS — QtCore-only
  layer). `tst_fuzzy` 12 slots (the hand faces of the frozen law, the
  pair-bonus two-sided reading, the lex-earliest tie class, the ß seam,
  the astral legs, and the 40k-pair fixed-seed pair). `tst_search` 20
  slots (`listModeFaces`: the hand-pinned walk order, names-NEVER-
  content decisions, the budget/root-synchronous/cancel/reentry legs,
  and the BOTH-WAYS audit leg: the query walk never emits `fileListed`).
  `tst_ide` 19 slots (EIGHT new: the pool walk-order face with hidden/
  .git filtered OUT, the hand-computed score-then-path table WITH tie
  legs, the activation faces incl. the vanished-file leg, the loud no-
  project refusal, the truncation-VISIBLE face at the cap, the pool
  replacement seam, the palette registry/filter/run incl. the close→
  run order and out-of-range honesty, and the chord-mask tripwire with
  the child-scoped Esc). Shake: `search|ide|fuzzy` under
  `--repeat until-fail:10 -j8` + 10 standalone runs each — ZERO flakes.
- THE `tst_lsp` STARVATION HOLE, FOUND AND CLOSED AT THIS CLOSE (the
  1.14 fold-liveness precedent's shape, not an I2 mechanism — lsp was
  untouched by the car): the first 1.16.0 full ctest crashed `tst_lsp`
  ONCE (SEGFAULT) during the window where the container wheel build
  was oversubscribing the host; 10 solo + 10 ctest until-fail idle
  repeats were green. The INTENTIONAL oversubscription repro (8 busy
  loops on the 12-core box — the exact scenario the slot's own comment
  already warns about, a class recorded since before this car) failed
  `lspCapabilityRegistryAndApplyEditDoor` CLEANLY — not segfault — and
  that clean fail exposed the slot's OWN connect-order hole: the
  `hoverFlips` per-emission recorder connected AFTER the ready QTRY,
  while a starved batch can deliver the initialize response AND both
  registration rounds in ONE readyRead pass, so both flips land BEFORE
  the recorder exists (hoverFlips stayed 0 through the 30 s window);
  the fresh-registry pin ALSO cannot ride post-ready (by then
  hoverFlips was already 2). The fix is the repo's oldest connect law:
  the recorder connects BEFORE `start()`, and the fresh-registry face
  is pinned at the SYNCHRONOUS point right after `start()` RETURNS
  (no event loop has run — no frame can exist yet). Verified: TWO full
  `tst_lsp` runs (101 slots, exit 0) pass under the same 8-loop
  oversubscription, plus idle solo/ctest runs after. The SEGFAULT tail
  stayed unreproduced at 20+ idle repeats and stands recorded as-is;
  the known loaded-trigger surface this repro exposed is closed.

### Car I3 — LSP depth + outline (CLOSED at 1.17.0, 2026-11-28)

Rename (F2), references (land in the SAME results panel — the panel's
second user, promotion pressure noted but a WIDGET is not a library),
definition jump, code actions, formatting — ALL through the EXISTING
nine `request*` doors (the FeatureHandler shape is fine in C++; nothing
crosses to Python and the rejected-log diff must show ZERO new
drop lines from I3's app code). The outline dock needs the ledger's
`LspHub::requestDocumentSymbol` — the gate's first shelf widening:
additive, plain-Qt record list, fakeserver far-side leg in tst_lsp
(grows machine-by-machine, the inside-car rule), the three-copies +
rejected-log run BEFORE deciding whether it crosses the wheel NOW or
the door rides C++-only until a Python consumer asks (the honest
default: door exists, wheel crossing is a MINOR shelf bump, decided at
that car's close).

**I3 OPENED 2026-11-28 — the opening audit, decisions BEFORE code:**

- THE DOOR SHAPE (settled at opening, over the stub's sketch wording):
  `requestDocumentSymbol(editor, FeatureHandler)` is the TENTH sibling
  of the nine feature doors — raw-reply delivery, byte-identical idiom.
  The stub's "plain-Qt record list" phrase was SKETCH language; the
  deviation is told here, not quietly kept: the RECORDS land app-side
  (the results panel's row currency is the engine's own plain-Qt
  `FileMatch`/`LineMatch` — the panel's second producer after search —
  and the outline's rows are app-local), while the DOOR rides the
  sibling shape. Why raw is right here, mechanism over taste:
  `featureGate` already fires the handler with a LOCAL REFUSAL Reply
  (kRefusalNoServer / kRefusalNoProvider + the machine reason) — the
  FeatureHandler is the whole truth channel (success / server error /
  local refusal), and a decoded-payload handler type would LOSE the
  refusal reason the IDE's loud faces need. Decoded payload would also
  split the feature surface into two handler species for no wire gain.
  The hub keeps decoding where it already decodes (the auto-FEEDS —
  diagnostics/hints/folds/popups — and the apply* appliers); I3 adds
  only TWO app-side decodes (a locations list, a symbol tree) and the
  edit trees ride the EXISTING applier doors (`applyWorkspaceEdit`/
  `applyCodeAction`/`applyReplyEdit` — public glue, C++-only via the
  defaulted-client tail) — zero new glue decode sites, zero new glue
  records.
- THE WHEEL QUESTION ANSWERS ITSELF at the codegen run, not at the
  design table: a FeatureHandler (std::function) door DROPS BY TYPE
  ABSENCE like the nine before it — the tenth honest C++-only absence.
  No new record type crosses, the THREE COPIES are untouched, the SHELF
  LITERAL STAYS 1.2.0, and the close audit expects the rejected log to
  GROW exactly ONE new expected line (the new door, PRESENT in the log
  — a drop the log does NOT show would mean it crossed by accident) and
  ZERO lines from app code (the stub's law).
- `requestWorkspaceSymbol` DECIDED at opening (the seed moved from I2):
  NOT shipped at I3, and the reason is the FEATURE LIST, not the
  wire: no I3 feature consumes a workspace-wide symbol list — the
  outline is `documentSymbol` (per document), definition/references/
  rename ride a position, and grep-style symbol search is already
  Find-in-Files (pinned at I1). Shipping a door no shipped feature
  calls would be the ledger growing an UNUSED door. The seed is
  EXPLICITLY CARRIED (the ledger-rot law: an entry closes in a named
  car or is carried on the record — this paragraph is the carry): it
  rides to the car that actually ASKS (a symbol quick-open feature —
  Ctrl+T class — is its natural buyer), and the question gets asked
  AGAIN at the gate-close review.
- THE SPAWN-LAW EXTENSION (OWNER-GRANTED 2026-11-28, the opening
  question): `tst_ide` GROWS fakeserver-spawn legs — the RISK-4 law's
  own class ("spawn is legal only for CI-built far sides (dapfake
  class)"): the fakeserver via `$<TARGET_FILE:fakeserver>` (CI-built,
  deterministic, exit-code far-side oracle — exactly tst_demo's `--dap`
  /dapfake slot shape), pinning the SIX IDE features END-TO-END (real
  window + real wire). The clangd law STANDS UNTOUCHED: every slot
  WITHOUT an explicit spec pin still opens only UNCLAIMED languages —
  no PATH-dependent server is ever spawned by tst_ide, and
  probe_clangd.sh stays clangd's ritual. The AGENTS ide line is
  rewritten at the close to carry the grant's exact boundary.
- THE CHORD AUDIT PAID AT OPENING (the I2 precedent): I3 adds FOUR
  window chords — F12 (definition), Shift+F12 (references), F2 (rename),
  Shift+Alt+F (format) — and the view's frozen keymap binds NO Key_F2,
  NO Key_F12 and NO plain Key_F ever (its only function keys are
  F7/Shift+F7 since S1; Ctrl set A/C/V/X/Z/Y/D/Return, nav, Tab/
  BackTab, Escape, zoom Ctrl+/-/0). All four are mask-FREE; the tripwire
  rides at the close like I2's. NO Ctrl+click definition jump: the view
  has no click-supply door and an eventFilter over the view is the
  fragile sibling — chord-only v1, recorded.
- prepareRename is NOT written into the ledger (the audit names WHY):
  the single `requestRename` door + the honest answer faces ALREADY
  carry the refusal truth — a null answer ("cannot rename") and an
  error Reply reach the handler through the same truth channel, so the
  IDE's rename overlay shows the server's NO face LOUD; a prepare round
  trip would only move the question earlier, a UX-polish enrichment
  that is NOT a missing door. The overlay prefills from the view's
  selection/caret word through EXISTING view doors.
- THE OUTLINE REFRESH LAW (decided at the machine, sketched here): the
  dock re-pulls on tab-change + file-open + a document-change debounce
  (the editApplied/cursorMoved view signals, app-side timer — the
  search panel's paced-walk precedent's honesty, not the hub's feed
  machinery: I3 adds NO auto-feed to the hub) + a MANUAL refresh door +
  a palette command; an out-of-capability or refusal document empties
  the dock LOUD in the summary, never a stale tree posing as current.

**I3 CLOSED 2026-11-28 at 1.17.0 (single-car close per the rhythm) — what
actually ran, and the three things the drills taught:**

- THE SHELF DOOR LANDED AS DESIGNED (the opening record's shape held):
  `LspHub::requestDocumentSymbol` is the tenth `FeatureHandler` sibling,
  the `documentSymbolProvider` gate rides `featureGate`'s LOCAL refusal
  route, `initialize` now declares
  `textDocument.documentSymbol {hierarchicalDocumentSymbolSupport:true}`,
  flush-before-ask, car-D resolution through ANY live view. THE WHEEL
  ANSWER CAME BACK FROM THE CODEGEN RUN, NOT FROM THE TABLE: the 1.17.0
  rejected-function set is **1825 lines vs 1824 at 1.16.0 — ONE added
  line, and that line IS the tenth door** (`unmatched type
  'const qmn::glue::LspHub::FeatureHandler&' in parameter #2 "onReply"…
  Cannot find type entry for "std::function"`), ZERO lines from
  `src/app/`; the generated-file set is IDENTICAL (47 files both runs —
  no new bound type, the THREE COPIES untouched); the SHELF LITERAL
  STAYED 1.2.0 (additive but not Python-visible is neither a break nor a
  MINOR bump). Both directions of the audit read clean.
- FAR SIDES: the fakeserver grew the `documentsymbol`/`symflat` legs on a
  MARKER PROTOCOL the test controls line for line (`SYM <kind> <name>[ |
  <detail>]` opens, `END` closes the innermost, EOF closes the rest; a
  malformed marker is the feed's own bug, exit 2), an advertise block
  that READS THE CLIENT'S CLAIM BACK (no `documentSymbol` claim → exit 2;
  tree mode requires `hierarchicalDocumentSymbolSupport==true`; provider
  advertised as the OBJECT `{}` truthy form) and an answer-handler
  tripwire (an ask reaching a provider-less server is exit 2 — the
  foldingRange/inlayHint tripwire restated for the tenth sibling).
  `symflat` answers the FLAT `SymbolInformation[]` shape (containerName +
  a non-spec junk member) DESPITE the true claim — the sloppy-server
  class. `tst_lsp` grew three machines: the marker tree pinned as BYTES
  (both shapes), the flat answer arriving WHOLE (the door CARRIES, it
  does not filter), the flush-before-ask proof (markers MOVED by an edit
  come back MOVED), and the LOCAL refusal pair with the `reqCount`
  far-side witness that the OFF-provider wire stayed SILENT.
- THE IDE FEATURES (all six) RODE THE ALREADY-SHELF: five existing
  `request*` doors + this car's tenth, the `apply*` appliers
  (`applyReplyEdit` makes the rename ONE undo group per document;
  `applyCodeAction` reaches inside `command.arguments[0]` for the
  WorkspaceEdit a real server hides there (the shape this car's drill RUNS —
  the item's own `edit` shape is the applier's, pinned at the shelf in
  `tst_lsp`, and the row-order law keeps the pinned sequence drift-free by
  anchoring the two applied edits at the document's two ENDS); `applyTextEditList` takes the
  bare formatting shape), and I1's public `setSelection` for EVERY
  reveal. Reveal CARRIERS pinned as behavior: definition keeps the CARET
  where it was and SELECTS the token (caret at the SELECTION START); the
  references panel and the outline put the CARET at the row's END.
  `resultsProducer()` names who owns the shared panel (search vs
  references) — the panel's second producer, still a WIDGET not a
  library, the stub's promotion pressure left un-promised. A purely
  `command` or create-file code-action row stays honest VISIBLE and
  REFUSES THROUGH THE APPLIER: v1 never runs a server's arbitrary
  command. Chord count CORRECTED against the opening audit: FIVE chords
  (the opening paragraph counted four and forgot Ctrl+. when it wrote
  the audit sentence) — F12/Shift+F12/F2/Shift+Alt+F/Ctrl+., all five
  MASK-FREE (the view's frozen table binds no Key_F12/Key_F2/plain Key_F
  with modifiers/Ctrl+period), pinned by
  `i3NewChordsRideTheWindowNotTheViewAndRefuseLocally` (no hub: every
  door refuses LOUD+LOCAL, the view typed NOTHING through any of the
  five).
- THE OUTLINE'S POLICY IS THE APP'S, and its truth channel is its OWN
  label: refresh on open / tab switch / a 600 ms edit debounce (a
  window-side QTimer — NO view signal is named for it) / the dock button
  / the manual door / a palette command; a refusal clears the rows LOUD
  (a stale tree never poses as current) and a generation counter retires
  superseded pulls — its VISIBLE face (newest ask wins after a fast
  edit) is pinned; a genuinely OUT-OF-ORDER reply never happens on the
  ordered stdio transport, so the counter is a belt for TCP, and that is
  said here rather than implied by a test. A claimed document whose
  server is still handshaking gets a BOUNDED out-loud wait (10 tries)
  because at the hub's door a SLOW server and a DEAD spawn wear the same
  `-32002` face — the honest pair is the bounded wait plus the plain
  refusal after the cap, and the SECOND ask past the cap does NOT
  re-negotiate the wait. Both wire shapes decode app-side; the flat one
  REBUILDS from `containerName` by "the LAST earlier row of that name
  adopts" (preorder ⇒ that row is the innermost containing symbol) and
  the rebuild ADMITS itself in the summary.
- WHAT THE DRILLS ACTUALLY TAUGHT (three, all real behavior, none
  theoretical): (1) `addEditorTab`'s ORDER LAW — the session open lands
  BEFORE `tabs_->addTab()`, because addTab emits `currentChanged` and the
  outline's first ask used to reach the hub BEFORE the document was
  registered: a "not registered" refusal the retry law CANNOT tell apart
  from a real one (no syncer to wait on). (2) THE OUTLINE NEVER POSTS TO
  THE SHARED STATUS BAR — the I0 project-message pin caught the steal,
  the dock's own label is the face. (3) THE READINESS GATE IS THE
  WINDOW'S OWN ASK: polling a dozen feature summaries for "not sent yet"
  read the wire as RED when it was merely YOUNG; an outline ask cycle
  that FINISHED is the proof a server ANSWERED, so every depth drill
  gates on that (the tenth door is the gate exactly because it is the
  window's own ask, the arm advertising the tenth provider by default).
  THE NEGATIVE CONTROL RAN AND BITE: with the fake's advertise flag
  removed, the tenth door refused LOCALLY (-32601 capability
  "documentSymbolProvider" is not offered) and the outline drill FAILED
  — the far-side legs are load-bearing, not decorative.
- tst_ide is now 28 TEST slots (17 before + 11 depth slots — the QTest
  `Totals:` line reads 30 because initTestCase/cleanupTestCase ride it);
  the spawn grant's
  boundary is exactly PLAN's opening record and the AGENTS ide line
  carries it: explicit-spec slots spawn the CI-built fakeserver (armed
  UNDER THE BUILT-IN'S NAME — `armLspServer` takes the SPEC NAME and
  "clangd" replaced whole is the deterministic arm, so PATH clangd stays
  UNSPAWNED), the real-user `.qmn/lsp.json` fold overriding the built-in
  program is pinned end-to-end once, and every other slot keeps the I0
  law. ctest stays TEN entries (the fakeserver is a support target, now
  also a build dependency of tst_ide). The live clangd probe grew three
  legs (definition/references/documentSymbol — presence-shaped where
  versions drift, the hierarchical shape WE claimed is the pin):
  PROBE-OK, 14 steps, clangd 23.1.5.
- CARRIED, TOLD LOUD: `requestWorkspaceSymbol` STILL unshipped (no I3
  feature asked — the opening carry stands, riding to the symbol
  quick-open car and re-asked at gate-close review); no Ctrl+click jump
  (no view click-out door, the app never steals the view's mouse);
  code-action rows are the ANSWER'S SNAPSHOT — no app-side staleness
  guard when replaying a row against changed text (the applier's version
  guard covers `documentChanges` only), and the pinned sequence is
  drift-free BY CONSTRUCTION (the two applied edits anchor at the
  document's two ends) rather than by a guard; NO multi-file definition
  far-side leg (the shape is the SAME decode; rename's multi-file
  refusal face IS pinned); the IDE's reveal for a cross-file location
  OPENS the file (the focus law) rather than keeping a per-file caret
  ledger; a file the IDE already holds OPENED AND MODIFIED is refused for
  the outline ask (the syncer mirror is the answer's truth — the applier
  refuses stale-buffer writes too); no new VIEW API, and the I0
  forward-decl law stands (the app HEADER names no glue/lsp/search type;
  the app TU includes `lsp/PositionConverter.hpp` +
  `protocol/PositionEncoding.hpp` and reads `DocumentSyncer::mirrorText`
  + `LspClient::positionEncoding` — reachable through `qmn_glue`'s
  PUBLIC `qmn_lsp` link, and `src/app/` links `qmn_glue` PRIVATE, so the
  layering law is intact: an lsp TYPE never enters an app header). The
  artifact-level version of the wheel audit also ran: against the
  REPAIRED 1.17.0 wheel, `qmn.LspHub` is PRESENT and
  `hasattr(qmn.LspHub, "requestDocumentSymbol")` is FALSE — the tenth door
  is absent on the Python side exactly where the rejected log says it is.
- THE RITUAL (measured): the TWO version literals moved to 1.17.0
  (`CMakeLists.txt` + `pyproject.toml`), the SHELF literal STAYED 1.2.0
  (the counter-case: an additive door that drops by type absence is NOT
  Python-visible growth), the wheel rebuilt/repaired
  `qmn_native-1.17.0-cp310-abi3-manylinux_2_34_x86_64` with the binding
  smoke + qtmonaco parity green (28 `text_changed` announcements), the
  FOURTH literal (pydemo's wheel path-dep) moved with it and pydemo's
  headless smoke ran green twice, and the packaging smoke re-ran at the
  bumped literals (install → external `find_package(qmn)` +
  `find_package(qmnGlue)` consumer, both smokes green). ctest: TEN
  entries, 124.7 s, and the `ide` binary repeated standalone FIVE times
  because its slots pump real loops against real spawned servers.

### Car I4 — tasks + problem matcher (CLOSED at 1.18.0, 2026-11-28)

`.qmn/tasks.json` (label/command/cwd/problemMatcher) — rides the
ProjectSession config-fold precedent's file layout. The runner is app
QProcess; the OUTPUT panel tries the dogfood bet (an editor view as
the output pane IF the read-only surface exists — ledger otherwise).
The problem matcher parses compiler-shaped lines into the SAME
`FileMatch` records (the engine's third user — this is `src/search/`
earning its keep as a lib) fed as diagnostics through the M5 door.
`tools/` gets no new spawn rule: tst_ide drives one task against a
CI-built fake command (the dapfake spawn class), and the repo-building
itself is a MEASURED record (the ninja task run against this repo,
errors deliberately seeded in a scratch file).

**I4 OPENED 2026-11-28 — the opening audit, decisions BEFORE code (the
audit READS the shipped surface; every fact below was measured at the
source, not remembered):**

- THE STUB'S DOGFOOD BET IS **ON**, and the audit says why: the read-only
  surface EXISTS and it is the RIGHT shape for an output pane. M19's
  `readOnly` knob (options) + `CodeEditor::setReadOnly` refuse every USER
  edit gesture at the front door — typing/IME/Enter (6069), paste (1349),
  cut (1168), drop (dragEnter + the drop backstop), undo/redo (2025), the
  Ctrl word-delete variant (9000), find/replace ACTIONS (8380/8442), Tab
  indent (5901/5922) — while `setPlainText` (649) is NOT gated: it is a
  programmatic document replace, the same door the IDE uses to open a
  file, and it clears undo the way a log pane wants. `copy()` is NOT
  gated either (only cut/paste are), so a locked pane is still copy-able —
  which is the whole point of a build log. The reveal-to-bottom face is
  app-side arithmetic: `setPlainText` parks the caret at (0,0) (673), so
  the app writes `setSelection(end,end)` (the I1 public door) + `revealAt`
  and the pane follows its own tail. **Zero new view API, zero ledger
  entry for the pane.**
- **THE APPEND DOOR IS NOT TAKEN, and the measurement gate is written
  NOW so a later car cannot quietly take the workaround:** the pane's law
  is a whole-text replace (the log accumulates app-side; the pane is
  re-set on a paced flush + once at the end) with a HARD tail cap
  (`kOutputMaxLines`, the newest lines kept) and the hidden-line count
  VISIBLE in the dock label — the truncation-shows law I2 froze for
  quick-open. The cost question (a paced whole-text replace against a big
  real build log) is ANSWERED BY THE RITUAL MEASUREMENT at this car's
  close, not by taste: if the numbers say it hurts, the LEDGER ENTRY goes
  in (a programmatic append door that respects the lock) BEFORE any
  workaround is attempted — the ledger law, restated where it bites.
- **THE DIAGNOSTICS CHANNEL IS SHARED, and the shelf already shows how to
  share it:** `LspHub` paints the published set with a whole-list
  `setDiagnostics` (915/1185/1456/2813…), and `DapHub` READS
  `editor->diagnostics()`, writes a MERGED list (673) and RESTORES the
  kept subset when its own feed ends (957). The `Diagnostic` record
  carries an OPAQUE `source` label (the post-1.8.0 hover sliver), which
  is exactly a producer tag. So the app rides the SAME mechanism: its task
  problems carry `source = "qmn-tasks"` (plus the matcher's own code in
  the message), it merges over what it did NOT tag, and clearing a task's
  problems restores everything else. Both directions pinned (a
  hub-served document keeps its LSP marks AND gains task problems; a
  stopped/re-run task never erases the hub's list). Zero new API.
- **THE PANEL KEEPS ONE CURRENCY** — `qmn::search`'s own `FileMatch`/
  `LineMatch`/`MatchSpan` records, producers: search (I1), references
  (I3), **problems (this car, the third producer)** — and the problems'
  severity/message are NOT a reason to widen the search lib: they live in
  the app's own parallel row table (index-aligned with the panel's leaves,
  the I1 flattening already there). TWO additive app read doors ride the
  window: `searchResultTextAt(row)` (the row's OWN text — a preview for
  search, the line for references, the MESSAGE for problems; the meaning
  is producer-governed, documented at the declaration) and
  `problemSeverityAt(row)` (the problems producer's face; the honest
  empty face for the other two). `resultsProducer()` gains "problems".
  The search lib's records are NOT touched — no severity field, no
  message field, no new export.
- **ZERO GLUE SURFACE, again:** `ProjectSession::loadConfig` owns
  `.qmn/lsp.json` and nothing else; `.qmn/tasks.json` is read by APP code
  (the fold precedent is a LAYOUT precedent, not a door to reuse). The
  runner is `QProcess` in the app (QtCore — the app layer is where a
  process belongs). So the 1.18.0 `--codegen` audit expects a **ZERO
  delta** rejected log again (the I2 shape), and the shelf literal stays
  1.2.0 unless the car surprises us.
- **`qmn::fuzzy` gains its THIRD user** (quick-open, the palette, and the
  task PICKER, which is a third popup riding the I2 overlay law whole:
  child-scoped Esc, close-then-run, a retrigger never wiping the query,
  empty needle = registry/list order, fuzzy over LABELS with ties by
  list order). The picker's list is the CONFIGURED tasks in the config's
  own order. The I2 record's honest "TWO users" note gets an ADDENDUM at
  this close (history is not rewritten; the count moves).
- **THE MATCHER STAYS APP CODE — no new library, and the promotion
  question is answered at the door, not deferred:** one user (the IDE),
  and its test surface is already reachable — `tst_ide` links
  `qmn_ide_app`, so the parse faces ride the window's doors exactly like
  the I1 panel's rows did. The I1/I2 promotions each needed a LINKABLE
  face for a reference pair; this car's matcher has no reference pair to
  pair against (its truth is a hand-pinned shape table + a
  never-invent-a-file / never-crash fuzz, both drivable through the
  window). If a second consumer ever shows up, the promotion happens at a
  CAR boundary with its own record — never mid-car.
- **THE CONFIG SCHEMA (declared, VS Code-shaped but NOT VS Code's
  schema):** `.qmn/tasks.json` = `{"tasks": [{"label", "command", "args"?,
  "cwd"?, "problemMatcher"?, "default"?}]}`. `${WORKSPACE_ROOT}` expands
  in `cwd`/`args`/`command` (the lsp.json precedent's spelling; the hub's
  `expand()` is PRIVATE, so the runner has its own two-line expand — TWO
  homes today, recorded as a third-home promotion candidate, NOT
  refactored mid-car). `cwd` defaults to the workspace root;
  `problemMatcher` defaults to `"gcc"`; `"default": true` marks the
  Ctrl+Shift+B target and MORE THAN ONE default is a LOUD config
  refusal, never a silent first-wins. Declared deviations: no `group`, no
  `type`, no `dependsOn`, no `presentation`, no `env`, no `runOptions`,
  no per-task `problemMatcher` inline DEFINITIONS (the matcher is named,
  not configured) — a v1 scope, told at the door and pinned by a leg that
  reads an unknown key with a shrug-vs-refusal law frozen HERE: unknown
  top-level keys are IGNORED (forwards-compatible), unknown MATCHER
  NAMES are refused LOUDLY (a silent fallback to gcc would invent
  problems from a language it does not speak). Malformed JSON, a missing
  `label`/`command`, a non-list `args`, or a duplicate label = loud
  refusals naming the file and the index.
- **THE RUNNER'S LAWS (v1):** NEVER auto-run — a task runs only on an
  explicit act (chord, picker row, palette command, the CLI face); ONE
  running task at a time (a second run is a LOUD refusal, never a queue);
  a task survives a tab close but DIES at a project switch and at window
  close (the honest face, the pool-replacement seam's process sibling —
  pinned with the far side reporting it was killed [CLOSE ADDENDUM — a
  SIGKILL'd child has NO VOICE: the far side can witness only the
  `terminate()` step, so faketask catches SIGTERM and prints TERM-CAUGHT
  into the pane in arrival order (that leg carries the far-side witness),
  while the ESCALATED kill's witness is the app's OWN face
  (`kTaskExitCrashed` + "остановлена (пришлось убить)"), pinned AS such and
  never dressed up as the child's verdict. The switch/window-close legs pin
  the app's own faces plus the GENERATION law: nothing a dead run emits
  afterwards can speak]; STOP is `kill()`
  after a `terminate()` grace, and the stopped run's face is its own
  (never a fake exit code). **The runner is NOT a terminal** — the
  owner's NO-TERMINAL decision made concrete: one-shot, run-to-completion,
  stdout+stderr merged INTO THE PANE IN ARRIVAL ORDER with the stream
  kept as a per-line mark [CLOSE ADDENDUM — THIS CLAUSE DIED AT CODE: a
  per-line stream mark needs the two channels kept SEPARATE, and separate
  channels carry NO cross-stream ordering guarantee — which is exactly the
  law the clause serves. The machine's answer is `QProcess::MergedChannels`
  (what a real terminal does): ONE stream in true arrival order, and
  therefore NO stdout/stderr COUNT faces on the pane. The "a compiler on
  stderr is not an accident" half SURVIVES as an ORDER pin — faketask's
  `stderr` mode prints OUT-1/ERR-1/OUT-2 and the pane shows ERR-1 in the
  MIDDLE (tst_ide pins it byte-for-byte)], NO
  stdin every (a task that wants input hangs and STOP is its answer —
  said out loud in the pane's law, not discovered by the user), no PTY,
  no shell (`command` is EXECUTED, not run through `sh -c`; a shell
  string would be a second language and a quoting trap). Exit code +
  elapsed + killed/stopped/failed-to-start are all summary faces.
  No wall-clock pins in tests: the walk rides QProcess signals + the
  `waitUntil` idiom, and the far side's exit code is the oracle.
- **THE MATCHERS (v1, two + none):** `"gcc"` (the gcc/clang family —
  `path:line:col: error:|warning:|note:|fatal error: message`, plus the
  no-col shape, the `In file included from` noise SLID over, and a
  relative path resolved against the task's `cwd`) and `"msvc"`
  (`path(line,col): error C#### : message`). `"none"` names nothing (a
  run still shows output, just no problems). An ABSOLUTE path is honored;
  a path that does not exist on disk is a HONEST problem row (a compiler
  can name a deleted file) — but the REVEAL law is `openFile`'s truth, so
  a phantom file refuses LOUDLY and the row stays visible (the row is the
  answer, the reveal is a separate truth). Never invent a file from a
  non-path token (the fuzz's job), never claim a column past the line's
  length (the span is CLAMPED, the same clamping law the panel already
  pins), and the severity table maps to the view's `Severity` enum
  (`note` → Information... the mapping recorded at the door).
- **THE SPAWN LAW (the boundary the I3 grant set, reused exactly):** a
  NEW support binary `tests/faketask/` (the fakeserver/dapfake class —
  CI-built, deterministic, exit code is the far-side oracle) that PRINTS
  compiler-shaped text with flags for the legs (`fail` seeds a gcc error +
  a warning on a file IT writes into the fixture tree, `stderr`, `slow
  <ms>` for the STOP leg, `big <lines>` for the tail cap + flush legs,
  `cwd` prints its working dir for the cwd face, `exitcode N`). tst_ide
  gets `$<TARGET_FILE:faketask>` + `add_dependencies` (the fakeserver
  define's twin). [CLOSE ADDENDUM — the mode table AS BUILT, because the
  matcher needs both families plus a phantom to refuse: `gcc` writes its OWN
  subject file (`fake_src.cpp`) into the task cwd and prints three gcc-shaped
  rows (an error, a NO-COLUMN warning, a note) + the noise a real build
  prints + the msvc-shaped line this matcher must refuse + a `gone.cpp`
  FATAL row for a file it never writes (the phantom); exit 1. `msvc` the same
  file with the msvc family + one gcc-shaped line THIS matcher refuses + an
  stderr noise line with no path shape; exit 1. `stderr` = OUT-1/ERR-1/OUT-2
  (arrival order), `big N` (the PANE's tail cap), `many N` (THE PROBLEM CAPS —
  added AT the close so the two skip faces have a real child to blame),
  `slow MS`, `cwd` prints `CWD=<abs>` and
  `ARGS=<argv[2..] joined by '|'>` (so `${WORKSPACE_ROOT}` expansion is the
  CHILD's testimony, not our assertion), `hang` / `hang stubborn` = the
  terminate/kill pair (`hang` catches SIGTERM and prints TERM-CAUGHT), `exit
  C`. The define as built is `QMN_TEST_FAKE_TASK` — and the EXIT CODE is the
  far-side oracle in every mode, the fakeserver/dapfake law intact.] **NO PATH compiler is ever spawned by ctest** — the
  faketask's TEXT is what the matcher eats; the real-compiler story stays
  outside CI. The stub's repo-build story rides as a MEASURED LIVE
  RITUAL, never a ctest entry: the IDE's own new `--task LABEL` CLI face
  (with `--exit-after-ms`), run against a scratch CMake project with a
  seeded error, its measured numbers (lines, problems, duration) landing
  in the close record — the `bench_search`/probe precedent's shape, the
  app itself dogfooded.
- **THE CHORD AUDIT, PAID AT OPENING (the I2/I3 precedent):** I4 adds TWO
  window chords — **Ctrl+Shift+B** (run the default task) and
  **Ctrl+Shift+R** (the task picker) — and the view's table binds NEITHER
  Key_B NOR Key_R EVER. The table, read at the source: `QKeySequence`
  matches for Copy/Cut/Paste/Undo/Redo/Find/Replace/FindNext/FindPrevious
  (an EXACT modifier set — the view's own comment: "Ctrl+Alt+C stays
  free"), the Ctrl switch's {Home,End,Left,Right,Delete,Down,Up,A,D,
  Return,Enter} whose `default:` IGNORES the event (the exact mechanism
  that let I2's Ctrl+P/Ctrl+W and I3's Ctrl+. through), the fold pair
  Ctrl+Shift+[/] and Ctrl+Alt+[/], the zoom set Ctrl+(=|+|-|_|0|.), F7/
  Shift+F7 with Ctrl/Alt masked out, plus the unmodified navigation keys.
  Both new chords are MASK-FREE, and the tripwire GROWS TWO LEGS at the
  close (the chord reaches the window, the door answers, the document
  stays byte-identical, and the view typed NOTHING). Chord count carried
  honestly: the opening paragraph counts these TWO; if the machine adds
  another, the close corrects the count the way I3's close corrected FOUR
  → FIVE.
- **THE TEST-DRIVE DOORs the car adds (app-level, plain Qt, no protocol
  type in an app header — the I0 law):** `taskCount()/taskLabelAt(i)/
  taskSummary()` [CLOSE ADDENDUM — the machine shipped TWO summary faces,
  not one, because two truths need two channels: `taskConfigSummary()` (the
  CONFIG read — empty when nothing is configured, the refusal VERBATIM when it
  refused) and `taskRunSummary()` (the RUN: started / refused / stopped /
  exit). A refused config speaks through the RUN face VERBATIM too: an ask
  never paraphrases another door's answer]`, `runTask(label)`/`runDefaultTask()`/`stopTask()` (false +
  the truth already in the summary, the synchronous-refusal law the search
  engine and I3's feature doors both froze), `taskRunning()`,
  `taskExitCode()` (the honest sentinel while running), `taskOutput()`
  (the pane's VISIBLE text), `taskOutputHiddenLines()`, `problemCount()/
  problemSeverityAt(row)`, and the two panel doors above. tst_ide names no
  QProcess and no search type any more than it names glue today: the
  window's read doors carry every observation, and the spawn is the
  faketask the window itself was pointed at through its config.
- **LEDGER QUESTIONS, WRITTEN BEFORE THE CODE (the gate's ritual — each
  one either already answered by the surface or explicitly carried):**
  (a) output pane's read-only surface — ANSWERED, exists, bet ON;
  (b) programmatic append under the lock — NOT taken at opening, the
  paced replace + tail cap is v1, and the close MEASURES it before any
  door is asked (the measurement gate above);
  (c) severity/message on the panel row — ANSWERED app-side (the parallel
  table + two additive window doors), the search records stay untouched;
  (d) a task-config fold door in the shelf — NOT needed, app code reads
  its own file;
  (e) a diagnostics MERGE door in the view — NOT needed, the `source` tag
  + read/merge/restore (DapHub's own mechanism) covers it;
  (f) a "task ran while a document is DIRTY" policy — the IDE's own
  decision, and the honest one: a run NEVER saves buffers (a task that
  wants saved state is the user's call; the pane says NOTHING about it,
  and the problems that land on a dirty document are pinned against the
  SYNCER's mirror face — a column that no longer matches the buffer is
  the compiler's truth about the FILE, not the editor's). [CLOSE ADDENDUM —
  HALF OF THIS WAS WRONG, IN THE INFORMATIVE DIRECTION: a task never goes
  THROUGH the syncer (it is not a document edit — it is a process that writes
  the FILE), so there is NO mirror face to pin a task's coordinates against.
  What closed instead is the DIVERGENCE ITSELF, pinned as such: the buffer is
  never saved or reverted (the user's edit survives a run that rewrites the
  file underneath) and the reveal lands on the buffer's line of the SAME
  NUMBER, which after a one-line shift is different text. The honest wording
  is "the compiler's coordinates are a statement about the FILE", and the
  panel never re-maps them — a later car that wants re-mapping asks the
  syncer's owner for the door, on the document's side, not on the task's.]

**I4 CLOSED 2026-11-28 at 1.18.0 (single-car close per the rhythm) — what the
machine really is, the measurement that answered the door question, and the
three fixes the drills earned:**

- THE CONFIG LANDED AS ONE DOOR: `.qmn/tasks.json` is read by APP code at the
  `openProject` door, beside the tree root, the workspace root and `lsp.json` —
  ONE config fold, no shelf surface touched. The schema is the opening
  record's, and every loud refusal it promised has a face and a slot: a task
  without `label`/`command`, a duplicate label, TWO `"default": true` rows, an
  unknown `problemMatcher` name all refuse the WHOLE read (the config is one
  truth, never a partial list that pretends), and the refusal text rides
  `taskConfigSummary()` VERBATIM and the RUN face too. Unknown KEYS are ignored
  (a forward-compatible file beats a refused one); a missing file is silence
  with zero tasks, not an error.
- THE RUNNER IS NOT A TERMINAL, AND TWO CLAUSES OF THE OPENING RECORD DIED AT
  CODE (both addenda are inline there; the record of WHY): (1) the per-line
  STREAM MARK needs the channels kept separate, and separate channels carry no
  cross-stream ordering — the exact thing the law asks for — so the machine is
  `QProcess::MergedChannels` (what a terminal does): ONE stream in true arrival
  order, and NO stdout/stderr count faces; the surviving half is an ORDER pin
  (`stderr` mode prints OUT-1/ERR-1/OUT-2 and the pane must show ERR-1 in the
  MIDDLE). (2) "pinned with the far side reporting it was killed" is impossible
  for a SIGKILL'd child: faketask catches SIGTERM and prints `TERM-CAUGHT` into
  the pane (the terminate leg carries the child's own witness), while the
  ESCALATED kill's witness is the app's own face (`kTaskExitCrashed` + "остановлена
  (пришлось убить)"), pinned AS the app's verdict and never dressed up as the
  child's.
- THE PANE PAID THE DOGFOOD BET. The output pane is a real `CodeEditor` under
  the M19 read-only lock, reached through `options()->setReadOnly(true)` —
  `CodeEditor::setReadOnly` is PRIVATE and stays private, so the car added ZERO
  view API to get there. tst_ide pins the lock's exact face on that real
  editor: typing, undo and redo are refused; selection, copy and the
  programmatic `setPlainText` stay free; soft wrap is on (a build line is long).
  The tail-follow rides the I1 `setSelection` widening + `revealAt(…, Minimal)`
  (the view's own `ensureCaretVisible` is private, and this car did not widen
  the surface for a nicety the existing door covers).
- **THE MEASUREMENT GATE WAS ANSWERED BEFORE ANY DOOR WAS ASKED — and the
  answer is NO LEDGER ENTRY, NO APPEND DOOR.** A throwaway offscreen bench
  (`/tmp/opencode/bench_pane.cpp`, 200 paced replaces, mean over the run after
  20 warm-up bursts, ONE build, all sizes back to back) measured the whole-text
  replace the machine actually does:

  | lines kept | `setPlainText` | tail follow (`setSelection`+`revealAt`) | repaint call |
  |---|---|---|---|
  | 200 | 21.1 µs | 23.1 µs | 0.9 µs |
  | 500 | 47.0 | 25.5 | 0.9 |
  | 1000 | 93.8 | 31.6 | 1.0 |
  | **2000 (the cap)** | **183.0** | **42.1** | 1.0 |
  | 4000 | 382.4 | 66.9 | 1.2 |
  | 20000 | 2038.5 | 331.7 | 3.1 |
  | 60000 | 6378.5 | 1172.4 | 3.7 |

  At the cap ONE burst costs ≈225 µs against a 60 ms pace = **≈0.4 % of one
  core**, and the replace is LINEAR in the kept text (≈0.09 µs/line); the
  FOLLOW is the superlinear half (331 µs at 20 000, 1172 µs at 60 000) — which
  is the real argument for the tail cap. The repaint column is recorded as a
  FLOOR, not a number: under `offscreen` nothing is painted, so it measures the
  call, not a paint. An append door would buy microseconds per burst against
  this; the model's piece-table append is cheap, but the view's viewport/fold
  bookkeeping per append is the cost an append would move, and there is no
  measurement saying it matters. Carried forward honestly: if a later car
  WANTS a streaming pane (a terminal-shaped UI the owner has ruled out), it
  re-asks THIS with a number, not the same question cold.
- TWO CAPS BECAME CLASS CONSTANTS (the posture that lets a test NAME the cap it
  pins): `kOutputMaxLines` = 2000 (the pane's tail, opening record's),
  `kProblemMaxRows` = 500 (the results PANEL) and `kProblemFeedMax` = 2000 (the
  decoration feed). The skip-honesty law I2 froze for quick-open now rides both:
  the panel summary says "ещё N не показаны", the run summary says "(матчер
  пропустил N)", and the two caps are deliberately DIFFERENT — the gutter truth
  is NOT capped by the panel cap (pinned: 1200 rows in the feed AND in
  `editor->diagnostics()`, 500 in the panel, 700 shown as hidden).
  **NEGATIVE CONTROL, run and recorded:** raising `kProblemMaxRows` to 1200 makes
  the caps slot FAIL (the "ещё 700" face disappears) — the pin is load-bearing
  on the constant, not on the fixture's shape.
- THE MATCHER: two families (`gcc`, `msvc`) + `none`, and the CROSS-REFUSAL is
  REGEX ARITHMETIC, not a name table — the gcc pattern cannot match an msvc row
  and the msvc pattern cannot match a gcc row, so each matcher refuses the
  other family by construction and tst_ide pins both directions. The noise a
  real build prints stays TEXT (header/`In file included from`, caret lines,
  `collect2:`, `In function`/`At global scope` headers, an `ignoring unknown
  option` line with no path shape). The PHANTOM row (a compiler naming a file
  that does not exist) stays VISIBLE with `problemFileExistsAt(row)` false, and
  its reveal walks into `openFile`'s OWN loud refusal — the app never invents a
  buffer to make a row clickable.
- THE PANEL'S THIRD PRODUCER + THE DIAGNOSTICS FEED: problems land in the SAME
  results panel as find-in-files (I1) and references (I3) over the engine's own
  `FileMatch` currency, `resultsProducer()` now says "problems", and
  severity/message/file-exists live app-side in a parallel table addressed by
  `problemSeverityAt`/`problemFileExistsAt` while the MESSAGE rides the panel's
  own `searchResultTextAt` row text (the producer-governed face I3 froze) — the
  search records
  stay UNTOUCHED. In the editor they ride the M5 decoration feed tagged
  `source = "qmn-tasks"`, the DapHub merge/restore posture applied app-side: the
  pins say the app's rows MERGE over a hand-set foreign producer and RESTORE
  that producer's rows exactly on a clear. **THE COEXISTENCE LIMIT IS RECORDED,
  NOT PINNED AS A PASS:** `LspHub`'s `published` paint is a WHOLE-LIST replace,
  so on a hub-served document a later `publishDiagnostics` EVICTS the task rows
  (the next run or re-open puts them back — the catch-up on open is pinned). The
  comment at `mergeTaskDiagnostics` carries this; the app cannot fix it from its
  side without stealing the hub's paint, and the view has no per-producer
  replace door. NOT asked (the hub owns its own list); the door belongs to the
  car that needs LSP and task squiggles to coexist.
- THE PICKER IS `qmn::fuzzy`'S THIRD USER and the THIRD popup on the I2 overlay
  law (one overlay, one Esc owner). SIX palette commands APPEND after I2's four
  and I3's six (10 → 16) — the palette's tie law rides registry order, so the
  frozen rows are undisturbed and the old pins moved their count, not their
  content. TWO chords (Ctrl+Shift+B / Ctrl+Shift+R) are mask-FREE against the
  view's frozen table, which binds NO `Key_B` and NO `Key_R` ever.
  **NEGATIVE CONTROL, re-run at the close:** adding the picker's own second Esc
  QAction makes the shortcut map AMBIGUOUS — Qt matches NEITHER action and the
  QLineEdit eats the keypress, so the popup never closes; the leg FAILS with it
  re-added and passes when reverted. One Esc QAction per popup is now a law with
  a reproduced failure behind it.
- FAR SIDE: `tests/faketask/` joins the CI-built spawn family (fakeserver /
  dapfake's class) under `$<TARGET_FILE:faketask>` + `QMN_TEST_FAKE_TASK` and
  `add_dependencies(tst_ide fakeserver faketask)`. Its EXIT CODE is the oracle in
  every mode; its TEXT is the fixture the matcher eats (both families, the real
  noise, the phantom row, and an msvc row the gcc matcher must refuse — the
  symmetric cross-refusal with a real child); it WRITES the file its own
  diagnostics name (`fake_src.cpp`) so the reveal leg has a real buffer; `cwd`
  mode prints `CWD=<abs>` and `ARGS=<argv[2..] joined by '|'>` so
  `${WORKSPACE_ROOT}` expansion is the CHILD's testimony, not our assertion;
  `many N` crosses the two caps; `hang`/`hang stubborn` are the terminate/kill
  pair. **NO PATH COMPILER IS EVER SPAWNED BY CTEST** — a toolchain is no more a
  CI guarantee than clangd is, and the real-toolchain story is the live ritual.
- THE CLI FACE AND ITS EXIT-CODE LAW (decided AT the close, answering the
  honesty question the drills left open): `--task LABEL` / `--task-default` ask
  the runner explicitly (a task NEVER auto-runs, the CLI included), every
  refusal is LOUD on stderr + exit 1, and the run's `taskRunSummary()` prints to
  stderr when the run ENDS. The process's exit code IS the TASK'S: 0 → 0,
  1…255 → the child's code VERBATIM (the far-side oracle law), anything else
  (a signal death, a failed spawn, a code over 255) → 1, because the shell's
  exit slot cannot hold the truth — and the printed summary says WHICH kind.
  A wrapper that reports success for a failing build is a lie. Live legs run at
  the close: `exit 7` → CLI 7; `exit 200` → 200; a clean run → 0; a missing
  binary → 1 with "не удалось запустить — execve: No such file or directory";
  `gcc` mode (child code 1) → 1; unknown label → 1 with the configured labels
  listed. ctest pins none of this — `ide_main.cpp` is a thin main and
  `tst_ide` links the LIB (the qmn-demo law rides whole); the legs above are the
  record.
- TESTS AND TIME: tst_ide grew **28 → 44 slots** (16 new `i4*` slots) and ctest
  STAYS AT TEN entries — `faketask` is a support target, like fakeserver and
  dapfake. At the bumped literals: **ctest 10/10 green TWICE** (129.0 s
  mid-close, 127.8 s at the final tree: `lsp` ≈74, `dap` ≈19.5, `ide`
  17.5–17.7, `codeeditor` ~8, `demo` ~8.3 — only docs changed between the
  runs), and **tst_ide ran FIVE
  standalone repeats** (46 lines incl. init/cleanup, 17.4–17.7 s, exit 0 every
  time) because the I4 slots pump real event loops against real spawned
  children. One honest blemish in the close's own procedure: the first ctest
  invocation started against a MUTANT binary (the caps negative control had just
  raised `kProblemMaxRows`) and was KILLED before it finished; the tree was
  rebuilt and the suite re-ran clean, and that killed run's numbers are NOT in
  this record.
- THE ZERO-DELTA AUDITS READ BOTH WAYS (the log decides, not the intent):
  `--codegen` at the I4 tree against the ARCHIVED 1.17.0 artifacts — the
  rejected-FUNCTION sets are **BYTE-IDENTICAL when sorted** (1825 lines each,
  an empty `diff`), the GENERATED-FILE sets are IDENTICAL at **47 files** once
  the path prefix is normalized (no new bound type, the THREE copies untouched),
  ZERO lines mention `src/app/` or `IdeWindow`, 45 `qmn::glue::` drop lines, and
  the SHELF LITERAL STAYS 1.2.0. `git diff --name-only HEAD` touches NO file
  under `src/view/`, `src/glue/` or `bindings/` — ZERO glue, ZERO view API, ZERO
  binding copies, read off the DIFF rather than from intent. (An unnormalized
  comparison of the two generated lists differs only by the `/tmp/gen/_qmn/`
  prefix the newer run prints — recorded so a future close does not read that
  cosmetic delta as a change.)
- THE PACKAGE/WHEEL HALF (the ritual the 1.9.0 close forgot, run whole): both
  literals bumped to 1.18.0 (`CMakeLists.txt`, `pyproject.toml`); the wheel
  REBUILT — `qmn_native-1.18.0-cp310-abi3-manylinux_2_34_x86_64.whl`, smoke OK,
  qtmonaco parity OK (28 `text_changed` announcements), the whole `/libQt6*`
  delta EMPTY; the FOURTH literal (the `pydemo/pyproject.toml` wheel path-dep)
  bumped and the headless pydemo run green; the wheel-surface presence/absence
  pair re-read: `LspHub`/`DapHub`/`ProjectSession` present, `SearchSession`/
  `FuzzyMatch` ABSENT (no Python consumer asked — the I1/I2 records stand),
  `setSelection` still wrapped, and ZERO task/problem names on the module (the
  app layer never enters codegen at all).
- **THE LIVE RITUAL (never a ctest entry):** (a) REAL g++ over a seeded error:
  8 output lines, **2 problems**, the other 6 lines refused as noise — the
  never-invent law holds against a real compiler. (b) THE MATCHER CROSS-CHECK
  over the SAME real-toolchain text, run sequentially (an earlier attempt raced
  two scripts over the same build dirs and its numbers were garbage, which is
  recorded rather than quietly rerolled): side A, a plain pipe, 220 lines with
  **9 gcc-shaped rows** counted by a naive pass over the matcher's OWN pattern;
  side B, the IDE's own runner+matcher over an identical fresh build dir, 196
  lines / **9 problems** — the counts AGREE. The witness is COUNT-level plus
  side A's printed rows: the CLI face prints no per-row dump, so per-row
  identity on REAL text is not pinned, and byte-exact row identity is ctest's
  job (faketask), stated as such rather than claimed. (c) A fresh full
  repo-wide build through the IDE's own task: 196 lines / 9 problems / 191 s,
  and the 9 are the repo's REAL pre-existing warnings (the `LspHub.cpp:2448`
  narrowing, the `tst_codeeditor.cpp` deprecation rows and their `note:` lines)
  — which is why the two-file incremental leg reads 54 lines / 9 problems /
  41.6 s. (d) NO live leg ever met the pane's cap (196 ≪ 2000), so the tail-cap
  and hidden-count faces stay CTEST's (`big N`); an earlier mid-car repo-wide
  leg printed past the cap ("строк вывода: 2000 (скрыто 4958)"), its log was
  never archived, so it stands as an OBSERVATION in this record and not as a
  citable measurement.
- THREE REAL BEHAVIOR FIXES THE DRILLS EARNED: (1) ONE Esc QAction per popup
  (the picker's second made the map AMBIGUOUS — reproduced by re-adding it);
  (2) THE PROJECT-SWITCH RESET ORDER — retire the finished run's faces FIRST,
  then kill: a killed live run's own testimony (`kTaskExitCrashed` + the
  "прервана" face) was being erased by the switch it triggered, and
  `killRunningTask()` now returns whether something live was running so
  `taskRunLabel_` clears only when nothing live needed the face; (3) the paced
  replace resets the pane's selection, documented as v1's cost (the tail follow
  re-establishes the position the user cares about, the app never fights the
  view over the caret).
- THE DIRTY-BUFFER LAW, (f), CLOSED AT ITS DOOR WITH ITS DIVERGENCE PINNED: a
  run NEVER saves a document and NEVER reverts one. The new slot proves it on a
  dirty buffer (the user's Enter at the top survives a re-run that rewrites the
  file underneath), and proves the honest consequence: a task's coordinates are
  the COMPILER'S truth about the FILE, so the reveal lands on the buffer's line
  of the same NUMBER — after a one-line shift that is different text. The app
  never re-maps a task's coordinates (a task never went through the syncer, so
  there is no mirror face), and the pane says NOTHING about saving: the law is a
  refusal to touch, not a warning to read.
- LEDGER STATE AT THE CLOSE: (a) read-only pane — ANSWERED, exists, the bet PAID;
  (b) programmatic append — NOT taken, and the measurement above is the answer;
  (c) severity/message — ANSWERED app-side, records untouched; (d) a shelf
  task-config door — NOT needed, app code reads its own file; (e) a diagnostics
  MERGE door — NOT needed for the pin pair (merge over foreign, restore
  foreign), and the hub's whole-list paint is the RECORDED limit whose door (a
  per-producer replace) rides the car that needs it; (f) the dirty-buffer policy
  — DECIDED and pinned as above. NEW carries: other tool families (a real
  clang/cl or MSBuild shape) ride the car that asks; the CLI exit-code law is
  live-ritual-pinned, ctest-pinning it would need a main-linking test binary
  that no car has asked for; and NO TERMINAL stands — the runner is the whole
  interface, so a task that wants stdin has STOP as its answer, said out loud.


### Car I5 — git gutter (CLOSED at 1.19.0, 2026-11-29)

`git diff` SUBPROCESS (no libgit2 — the dependency bar stays what CI
already ships) → the hunks compared with the editor's ORIGINAL side
through `qmn::diff` (the layer earns a third user) → gutter stripes
through the decoration API after checking whether the five shipped
records already cover a line-stripe kind (ledger entry if not —
additive, and M5 records are view-nested so the three-copies question
fires immediately if it crosses). Git status colors in the file tree.
BLAME is OUT (its own future train if ever). Tests run against a
`QTemporaryDir` scratch repo (init/config/commit) — git IS
CI-safe-when-built class, but the no-guarantee law still rides: the
slot SKIPS honestly where git is absent, pinned skip, not a fake pass.

**I5 OPENED 2026-11-28 — the audit ran BEFORE the design, and the stub's one
ledger question answered DIFFERENTLY than the stub guessed:**

- **OWNER DECISIONS AT THE OPENING (asked before a line of code, the gate's
  ritual):** (a) **Design A — the BASE lives in the VIEW**: the app owns the
  git subprocess (a blob read + a status map, plain strings), the VIEW computes
  the changes for its own gutter with the diff layer it already PRIVATE-links;
  (b) the car's face set: the gutter stripes + the ruler bands (the core), the
  **git status colors in the project tree**, the **change navigation**, and the
  **revert-a-change-block-to-base** command. BLAME stays OUT (its own future
  train if ever).
- **THE LEDGER QUESTION, ANSWERED FROM THE CODE, NOT FROM THE SKETCH.** The M5
  header states its own intent (CodeEditor.hpp:344-352): "Three layers,
  matching the Gate-2 consumers that must be expressible WITHOUT new view
  primitives: (1) gutter glyph layer - breakpoint dots, diagnostic severity
  icons (fold triangles join in M13), (2) whole-line layer - highlighted-line
  bands, current-line band, (3) inline text layer - diagnostic wavy underlines,
  inlay hints. All APIs are batch replace-all." The five records
  (Diagnostic/InlayHint/MatchRange/FoldRange/HighlightSpan) plus the two band
  doors (`setHighlightedLines` = ONE inclusive band across the whole width,
  `setBreakpointLines` = a glyph in a reserved slot) carry NO per-line gutter
  stripe with a caller-chosen kind. So the answer is YES-IT-HURTS: a stripe is a
  new visual kind. Where the stub guessed a NEW FED RECORD for the app to push,
  Design A makes the marks DERIVED by the view from a base text — the app never
  asks for a stripe door, and the record that appears is on the READ side.
- **LEDGER CATCH #3 — WRITTEN AT THE OPENING, NOT FOUND MID-CAR: the diff layer
  is not on the exported surface.** `qmn::diff::LineDiff::compute`
  (src/diff/LineDiff.hpp:57) already returns exactly what a gutter needs —
  `Hunk{originalLine, originalCount, modifiedLine, modifiedCount}` (a pure
  insert/delete hunk carries a 0 count and its line number marks the anchor)
  plus `Result::budgetExhausted` — but the target is an INTERNAL seam:
  "internal, link-only target mirroring qmn::internal_tree_sitter — Consumers
  never link it themselves and **LineDiff.hpp is NOT installed** (same seam
  policy as HighlightEngine.hpp)" (src/diff/CMakeLists.txt:15-21). So an IDE
  that "lives ONLY on the exported surface" CANNOT ask the diff layer anything.
  The stub's wording ("the hunks compared … through `qmn::diff`, the layer
  earns a third user") would have pushed the car into either a private link (a
  dogfood violation) or a promotion (an API decision). THE CAR TAKES NEITHER:
  the layer's third user becomes the VIEW's gutter path (the users so far: the
  M10 diff view, M10b's inline pass), reached through a plain-Qt door on an
  already-bound class. PROMOTING `qmn::diff` TO A REAL EXPORT IS THE ALTERNATIVE
  THIS CAR REFUSES, and it is NAMED with its reason (M10's recorded seam policy:
  the header is deliberately not installed) — an external diff face is a
  gate-level decision with its own record, not an I5 side effect.
- **THE COST MEASUREMENT, RUN AT THE OPENING BEFORE ANY DOOR WAS SKETCHED (the
  I4 discipline, moved earlier this time).** A throwaway bench over the built
  archive (`/tmp/opencode/bench_gutter_diff.cpp`, best-of-3, ONE build,
  deterministic shapes): identical inputs (the hot path) 0.014 / 0.108 / 0.863 /
  3.1 ms at 1k / 10k / 50k / 200k lines — the prefix/suffix trim makes a
  no-change re-diff cheap; a REAL gutter shape (a few hundred scattered edits)
  0.17-3.9 ms at 1k, 1.2-5.9 ms at 10k, 12-18.6 ms at 50k, 75-93 ms at 200k; a
  HALF-FILE rewrite goes BUDGET-EXHAUSTED from ~10k lines up (18 ms at 10k,
  41 ms at 50k, 150 ms at 200k) and the result collapses to ONE coarse hunk with
  `budgetExhausted=true`. The compute is dominated by line interning at
  ~0.25-0.46 µs/line, so **the cap and the refresh policy are chosen FROM THESE
  NUMBERS, not guessed**: a live re-diff on an edit debounce is affordable where
  the compute stays single-digit ms (~<=20k lines on this curve); above the cap
  the marks refresh only at open / tab switch / save / the manual door, and THE
  FILE SAYS SO LOUD. `budgetExhausted` is not an internal detail — it rides out
  as the gutter's own face (a coarse stripe never poses as exact).
- **THE git FACES, MEASURED TOO** (the app pays these, and only at defined
  moments; 5 runs each, git 2.56.1, over a real 5604-file repo with a build
  dir): `git show HEAD:<path>` 2.7-4.3 ms, `git status --porcelain -z`
  3.7-5.0 ms, `git ls-files -c` 1.7-2.6 ms, `git rev-parse --show-toplevel`
  1.9-2.3 ms. Consequence, recorded up front: at most TWO spawns per file-open,
  ONE project-level status read at open / manual refresh / AFTER A TASK RUNS (a
  task can commit — the I4 runner is the reason the status map has that trigger),
  and **NEVER a per-keystroke spawn**: the base text is CACHED and the re-diff is
  local at the numbers above.
- **THE SURFACE THE CAR ADDS — all additive, the frozen surface widens only
  additively:**
  (1) **View**: `setBaseText(const QString&)` / `clearBaseText()` — the base is
  a STRING, not a document and not a VCS concept; the view computes its hunks
  with the layer it already PRIVATE-links, paints a stripe per changed line in
  the gutter's LEFT strip (inside the existing layout: `padding_`.., NOT a new
  zone) and a band in the overview ruler (the band helper exists —
  CodeEditor.cpp:7281 paints a breakpoint band per line through the same
  mechanism). **THE PIN THAT KEEPS THIS CAR INSIDE THE GEOMETRY LAW: a base
  NEVER MOVES ANYTHING — `gutterWidth()`, `contentLeft()`, `foldZoneLeft()` and
  the text's x are BYTE-IDENTICAL when a base is set or cleared.** No new
  mapping/geometry primitive, no new zone, no shift.
  (2) **View, the read side (the no-vision law demands it: the marks must be
  readable as numbers, not as pixels)**: one new view-nested record
  `BaseChange{ line, span, kind }` + `enum class BaseChangeKind { Insert,
  Delete, Modify }` + `QVector<BaseChange> baseChanges() const` + the honesty
  flags (a coarse/budget face and the over-cap face). **THE THREE-COPIES LAW
  FIRES HERE — the stub predicted "if it crosses", and under Design A it crosses
  because the record is plain-Qt-typed**: the typesystem entry, the
  `bindings/CMakeLists.txt` HEADERS + the `_generated` TU name, and the
  `build_in_container.sh --codegen` header list all grow, and the wheel smoke
  PINS the `QVector<record>` and the nested-enum crossings (never assumed; the
  m8 m5/m6 precedent). `qmn.Monaco` gets NO shim method: the audit of qtmonaco's
  public face (set_text / set_cursor / open_diffs / set_highlighted_lines /…)
  shows NO change-gutter API at all, so the honest absence stands — no silent
  no-op.
  (3) **Theme**: three new roles so the colors are THEME-ROUTED, not hardcoded
  (the Breakpoint comment "fixed red until M24 routed it" is the counter-example
  this car does not repeat).
  (4) **App**: the git face over QProcess in the I4 runner's shape (no shell —
  the args are EXECUTED, one call at a time, a hard SIZE cap on a blob read with
  a loud refusal, and the process NEVER auto-runs a mutation: this car's runner
  only READS); a status map feeding **a QStyledItemDelegate over Qt's own
  QFileSystemModel** (the tree stays Qt's; app code paints, zero view API); the
  change-navigation commands (chords chosen mask-free, the tripwire leg grows);
  and **revert-block through the ALREADY-PUBLIC `applyTextEdits`** (ONE undo
  group; and NO CHORD for a destructive act in v1 — door + palette command only,
  said out loud rather than discovered by a mistype).
- **DECIDED AT THE OPENING, each with its face, so no drill "discovers" one:**
  - **The gutter speaks about the BUFFER, not the disk file** — the marks move
    the moment the user types, because the diff is buffer-vs-base. This is the
    DELIBERATE OPPOSITE of I4's problems posture (a compiler's coordinates are
    the truth about the FILE and never re-map), and the PAIR is recorded: two
    faces of the same honesty, not an inconsistency.
  - **The base is HEAD** (`git show HEAD:<relpath>`). Staging, branch switches
    and a commit made in ANOTHER terminal leave the base STALE — v1's answer is
    the manual refresh door + a palette command + a status face, with NO file
    watcher and NO polling; that limit is CARRIED BY NAME.
  - **No base = no marks + a face**: outside a repo, in a nested repo v1 does
    not resolve, untracked (no HEAD blob), ignored, a binary blob, or a blob over
    the size cap. The tree's color is the companion face for the untracked /
    ignored pair, so "why is there no gutter here" is never a guess.
  - **A pure DELETE has no buffer line to stripe**: the stripe anchors at the
    buffer line below the removal with its own kind and `span 0`, pinned as a
    numeric face — nothing is drawn as if a line were there.
  - **Caps ride I2's skip-honesty law**: the live-re-diff line cap and
    `budgetExhausted` are both COUNTED AND SHOWN, never silently coarser.
  - **THE SPAWN BOUNDARY, restated for this car**: ctest spawns git ONLY over a
    scratch repo the test itself builds (init/config/commit in a QTemporaryDir),
    and the slot **SKIPS honestly where git is absent — a pinned skip, never a
    fake pass** (the stub's own law). The distinction from I4's "A PATH COMPILER
    IS NEVER SPAWNED BY CTEST" is WRITTEN, not blurred: a scratch repo's
    `git show` / `--porcelain` bytes are a documented, version-stable contract
    produced by THE TEST'S OWN FIXTURE, while a compiler's diagnostics are
    toolchain-dependent CONTENT the matcher eats. The deterministic far-side
    class (faketask/fakeserver/dapfake) is therefore NOT needed here, and the
    real-world story stays the live ritual.
  - Rename detection stays OUT: a moved path has no blob at the old path, so it
    is a "no base" face — recorded, not smoothed.
- **TESTS SHAPE (state/numeric, as always)**: `tst_codeeditor` pins the byte-
  identical geometry trio under a base, the mark list for hand-picked
  base/buffer pairs (insert / delete / modify / adjacency / a multi-line hunk),
  the debounce and cap faces, the coarse face, and the dirty-buffer posture
  (typing moves the marks with no save, no spawn). `tst_ide` pins the app's git
  face over a scratch repo — the refusal faces (not a repo / no blob / binary /
  over-cap), the status map and the tree colors as DATA (the delegate's role
  values, not pixels), the nav doors (wrap, no-change refusal), and revert-block
  through the applier as ONE undo group; the chord-mask tripwire grows with the
  new legs.
- **RISKS the car names up front**: the ruler already carries diagnostic /
  breakpoint / match bands, so the band set and its order must not make a
  squiggle unreadable (a face, not an accident); the ~20k cap's UX story; and the
  git-absent SKIP class, which is only honest when the SKIP ITSELF is pinned.

**I5 CLOSED 2026-11-29 at 1.19.0 — the change gutter shipped, Design A whole, and
the car's own TEST asked for a fourth door (ledger catch #4):**

- **THE VIEW HALF, exactly as the owner decided it at the opening.** In:
  `setBaseText(const QString&)` / `clearBaseText()` / `refreshBaseChanges()` (the
  manual recompute, the escape hatch). Out: `baseChanges()` →
  `QVector<BaseChange>{line, span, baseLine, baseSpan, kind}` +
  `baseChangesCoarse()` + `baseMarksStatus()` → `enum class BaseMarksStatus
  {NoBase, Live, Stale, TooLarge, DiffMode}`, with
  `enum class BaseChangeKind {Insert, Delete, Modify}` **read off the layer's own
  counts** (a 0 count on one side is what makes a hunk pure — the kind is never
  guessed). The record is the diff layer's `Hunk` PROJECTED VERBATIM (`line`/`span`
  on the BUFFER side, `baseLine`/`baseSpan` on the BASE side), so a consumer can
  slice its own base text and answer through the ALREADY-PUBLIC `applyTextEdits` —
  the view never mutates the document on its own behalf. THE TWO CAPS ARE CLASS
  CONSTANTS A TEST CAN NAME, chosen FROM THE OPENING MEASUREMENT and not guessed:
  `kBaseLiveMaxLines = 20000` (the DEBOUNCED per-burst recompute; the curve says
  single-digit ms up to about there), `kBaseMaxLines = 200000` (the pair's
  absolute bound, ~90 ms measured, past which NO marks exist), and
  `kBaseDebounceMs = 250` deliberately PRIVATE — an interval is a cost policy, not
  a number a test should chase. The pair is `max(buffer lines, base lines)` and
  the caps are ORTHOGONAL: over the live cap the marks STAY and the face is
  `Stale` (and every later burst refuses again — Stale is not a one-shot label);
  over the absolute cap the pair refuses up front as `TooLarge`, whose precedence
  over `Stale` is pinned because a face naming the smaller number would lie about
  what the compute costs. THE DIFF-MODE EXCLUSION is a face, not a race: entering
  diff mode with a base armed SUPPRESSES the marks and KEEPS the base
  (`hasBaseText()` stays true), `setBaseText` inside diff mode touches NOTHING
  (`DiffMode` IS the refusal's face) and `clearDiffDocuments()` brings the marks
  back SYNCHRONOUSLY.
- **LEDGER CATCH #4, and it was found by a test's NEED, not by a feature ask:
  `CodeEditor::baseMarksPending()` had to be ADDED (public).** The first draft of
  the debounce test slept past the 250 ms literal — i.e. it encoded a cost-policy
  detail in wall-clock, the class of pin ctest refuses to hold (I4's law, and the
  recorded timing-sensitive class). The door the test actually needs is the
  debounce's OWN FACE: "a recompute is in flight, so `baseChanges()` may still be
  the PREVIOUS table". `kBaseDebounceMs` never crosses the door; the moment
  `baseMarksPending()` reads false IS the settled moment, and the same face later
  became the app's REVERT GUARD — one door, two honest uses, no magic milliseconds
  anywhere in the suite. This is the car's THIRD `CodeEditor` widening under the
  Gate-4 ledger (after catch #1's `setSelection`), and it is a plain-Qt read door
  on an already-bound class: NO three-copies edit.
- **THE GEOMETRY PIN HELD, as a test rather than a promise.**
  `baseMarksNeverMoveGutterOrTextGeometry` reads `gutterWidth()`, `contentLeft()`,
  `foldZoneLeft()` and the text's x and demands them BYTE-IDENTICAL with a base
  armed, cleared, coarse, stale or refused; the stripe lives INSIDE the existing
  frame (the fold zone's own left-edge pixels while the gutter is On — its
  triangles sit at the zone's CENTER, so that strip is free chrome — and the
  widget's own left margin when the gutter is Off, with a budget that may never
  reach the text). ZERO new mapping or geometry primitive, ZERO new zone, ZERO
  shift, and the stripe's place/width come from ONE helper shared with the fold
  paint so the two sites cannot drift (m7's no-duplicate-math rule). The paint
  legs are numeric (the no-vision law): `baseStripePaintsInsideTheFoldZoneLeftStrip`
  and `baseStripeHidesWithFoldsAndGrowsWithWrapRuns` read the paint runs of a
  grabbed frame, `overviewRulerBaseBandPaintProbe` reads the ruler's lit column
  (and records that an exact-color compare does NOT survive the ruler's
  compositing — the band is pinned as presence, not as ink, there), and
  `eofDeleteMarkHangsAtTheLastLinesBottomEdge` pins the EOF-Delete hairline, the
  case where the record's `line` equals `lineCount()` and the view STILL does not
  clamp (the standing decoration law). The theme trio (`BaseChangeAdded` /
  `BaseChangeModified` / `BaseChangeDeleted`) is pinned so a role that exists only
  in the enum cannot hide: the ink pin rides a MODIFY hunk, which is exactly the
  shape that made one mutation control vacuous (below).
- **THE APP HALF: one new TU, `src/app/GitFace.{hpp,cpp}` (QtCore ONLY), THREE
  read-only subprocess calls — the whole dependency bar.** `rev-parse
  --show-toplevel`, `show HEAD:<relpath>`, `status --porcelain -z --ignored`.
  THE READ-ONLY LAW: it never runs `add`/`checkout`/`restore`/`stash`, and it
  never auto-runs — every call lands at a moment the WINDOW chooses. THE ENV PINS
  ARE LOAD-BEARING and named at the site: `LC_ALL=C` + `LANG=C` (every
  classification below reads git's English wording — without the pin the app
  would be classifying a localized user's git and the no-blob / no-repo wordings
  would simply never match) and `GIT_OPTIONAL_LOCKS=0` (a READ must never take an
  optional index lock in a tree the user may be working in). THE PARENT-PROCESS
  LAW, learned at the FIRST live drill and the reason the read loop is written the
  way it is: `QProcess` inherits the parent's signal dispositions, and an offscreen
  GUI process HAS `SIGCHLD` blocked at the moment of the spawn — a plain
  `waitForFinished()` there never reaps and burns a FULL core at 100 % (observed
  as 90 s of wall-clock for a command that costs 4 ms). `runGit` drives its own
  bounded loop, REAPS (`waitForFinished(0)` per pass), bounds BYTES and TIME, and
  both bounds are NAMES.
- **THE FACE VOCABULARY IS ELEVEN NAMES and the sentences are built in exactly
  ONE place** (`gitFaceSentence`, window-side; the NAMES are the currency tst_ide
  pins): `no-project`, `no-git`, `no-repo`, `no-blob`, `untracked`, `ignored`,
  `binary`, `too-large`, `outside-repo`, `timeout`, `failed`. Three rules the car
  wrote into the code and pinned as DATA: (1) **git's `"exists on disk, but not in
  'HEAD'"` is `no-blob`, NEVER `untracked`** — the same wording also covers a
  STAGED-NEW file, which git considers tracked, so only the status map's `??` may
  produce `untracked`; `"does not exist in 'HEAD'"` covers a path git cannot see
  at all (both wordings recorded, both classified, both pinned); (2) **THE
  COLLAPSED-DIRECTORY RULE** — with `-z` and default `-u normal` git lists a new
  directory ONCE (`newdir/`), so a file under it has no map key and the lookup
  INHERITS the directory's XY by a prefix walk, because that is exactly what git
  said, never a code invented for a file (the real-repo report caught the live
  defect in this lookup: the un-cleaned key made a tracked path's lookup fail —
  pinned from the map side now); (3) **THE IMPOSTOR FACE** — an exit-0 `rev-parse`
  whose answer is EMPTY is `failed`, NOT `no-repo`: real git prints a PATH for a
  repository and WORDS (exit 128) for a tree that is not one, so an empty exit-0
  answer is not a repository verdict at all, and naming it `no-repo` would be this
  car's forbidden invention — a statement about the user's tree bought with
  nothing. The car's own timeout fixture tripped this face BY ACCIDENT (its fake
  `git` exited at once with nothing) and the app reported a verdict it had never
  asked for; that is how the rule got written.
- **THE APP'S CAPS ARE CLASS CONSTANTS TOO** (I4's law, riding):
  `IdeWindow::kGitBlobMaxBytes` (4 MiB, a blob read), `kGitStatusMaxEntries`
  (20000), `kGitWaitTimeoutMs` (5000), `kGitRearmMaxTabs` (16). `GitFace::setLimits`
  RECEIVES them — the face keeps NO second set of numbers, because the WHEN and
  the HOW-MUCH belong with the moments the window chooses — and the public test
  door `setGitCapsForTest(blob, statusMax, waitMs)` re-hands SMALL numbers so a cap
  can be MADE to fire (the I4 shape). THE CAP DIVISION OF LABOR is pinned by its
  own leg: the app's cap is BYTES, the view's is LINES, and neither substitutes
  for the other. Both skip faces are COUNTED AND SHOWN (I2's law):
  `" (пропущено N)"` on the status map, `" · вкладок без перечитывания базы: N"` on
  the re-arm cap, and both sentences ride the same `gitSummary()` source.
- **THREE TRIGGERS AND NO FOURTH** — a project open, the manual door
  (`refreshGit()` + its palette row), and AFTER A TASK RUNS (the I4 runner is the
  reason: a task can commit, and `i5TaskRunIsTheThirdTrigger…` pins it end to end
  with a faketask that commits — the marks retire with no ask). NO FILE WATCHER,
  NO POLLING: the opening's carried limit stands and a commit made in another
  terminal is invisible until someone asks, CARRIED BY NAME. **Typing costs NO
  spawn**: the marks move on the buffer's own mutation, from the CACHED base string
  (`i5BaseArmsAtTheTabDoor…` pins "typing moves the marks, no disk change, no save,
  no spawn"). THE GUTTER SPEAKS ABOUT THE BUFFER while I4's problems speak about
  the FILE — the deliberate opposite pair, recorded as two faces of the same
  honesty. And the same slot pins THE CHROME LAW from I3, extended: **the git chrome
  never posts to the shared status bar** (the project dock's OWN label is its
  home, pinned from the bar's `currentMessage()`).
- **NAVIGATION AND REVERT — ZERO new view doors.** Alt+J / Alt+K (VS Code's own
  pair); the mask audit read the view's frozen keymap and **it binds NO `Key_J` and
  NO `Key_K` EVER**, and the chord slot runs its NEGATIVE CONTROL AS A LEG, not a
  comment (an unmodified `j` MUST type, or "the view typed nothing" is vacuous —
  I4's lesson re-run whole). The palette GREW FOUR rows (16 nav, 17 nav, 18 revert,
  19 the manual git refresh), `commandRowCount()` is now **20**, the older rows never
  move (the registry-order tie law), and **THE REVERT HAS NO CHORD — pinned as
  DATA**: `commandShortcutAt(18)` and `(19)` are empty strings, because a
  destructive act in v1 is a door + a palette row, said out loud rather than
  discovered by a mistype. The nav walk is app-side over `baseChanges()` +
  `setSelection` + `revealAt(…, Minimal)` — catch #1's widening carrying yet another
  reveal, exactly as designed — and `i5NavigationWalksTheBlocks…` pins the cycle
  both ways plus the no-change refusal (never an oscillation). THE REVERT GUARD
  CHAIN is the car's honesty leg: it REFUSES (and names why through
  `gitBaseSummary()`) when the base is not CACHED — inventing one would write text
  the repository never held — when `baseMarksPending()` is true, when the status is
  anything but `Live` (a Stale table describes text that is no longer current:
  eating the wrong lines is damage), and when the record does not fit either side
  (the view does not clamp; the app refuses). The write goes through
  `applyTextEdits` as ONE undo group per shape and the undo-back-to-base leg is
  pinned per shape. THE LINE LENGTHS ride the DOCUMENT
  (`document()->lineText(line).size()`), because `CodeEditor::lineLength` is
  PRIVATE and the exported-surface law is the reason the app did not just reach
  for it (car I3's precedent).
- **THE TREE COLOR IS A DELEGATE, NOT A THEME ROLE.** A file-local
  `GitStatusDelegate` (deliberately NO `Q_OBJECT` — a nested QObject in
  `IdeWindow.cpp` would want the TU in its own moc list) over Qt's OWN
  `QFileSystemModel`: the tree stays Qt's, app code paints, ZERO view API. The
  wired-up face is `projectTreeDelegateName()` (a `dynamic_cast` answering
  `"qmn.git.status"` or `"qt.default"`) precisely because the delegate is
  anonymous — a name for a nameless class. It is APP CHROME and deliberately NOT a
  `CodeEditorTheme` role (a view role would promise Python users an editor color
  for a tree row). The table is pinned as data: modified `#d7a55a`, staged/untracked
  `#8fbf6e`, deleted `#c97070`, conflicted `#e05c5c`, ignored `#8a8f98`, and
  clean/unknown = an INVALID `QColor` (paint nothing, keep Qt's own ink) — the
  last leg is why the tree cannot start lying about clean files.
- **THE TEST HALF.** `tst_codeeditor` grew **12** legs, and the binary reads
  **305 passed, 0 failed, 2 skipped** (the 2 skips are the pre-existing
  X11-primary-selection pair, unchanged by this car). Standalone, ELEVEN of the
  twelve new legs (the twelfth, `eofDeleteMarkHangsAtTheLastLinesBottomEdge`, does
  not match the `base|stripe` name filter) plus three pre-existing
  base/font/theme legs run as a 14-leg group in **1.578 s at the doc-final tree**
  (`i5-view-legs-run.log`; an earlier group run read 3.5 s — the wall-clock class
  again). `tst_ide` grew **15** `i5*` slots — 44 slots before the car, **59**
  now — and reads **61 passed, 0 failed, 0 skipped** (59 slots + `initTestCase` +
  `cleanupTestCase`, ~21 s), and **ctest is 10/10 green at the final tree:
  SIX runs of one final binary tree (`ninja: no work to do` between them) read
  138.47 s, 136.98 s, 133.76 s, 134.13 s, 133.59 s and 133.61 s
  (`lsp` 74–75, `dap` 19–23, `ide` 21.0–21.6, `codeeditor` 9.7–12.4, `demo`
  8.4–8.8, the four guiless entries under 0.4 s each), with the mid-close run at an
  EARLIER tree reading 134.32 s** — still TEN entries, because the car added no
  test binary.
  The seconds are the wall-clock class I4 recorded: the COUNT and the pass face
  are what this car pins, never the seconds. THE GIT SPAWN LAW,
  restated and pinned: ctest spawns git ONLY over a scratch repo the slot itself
  builds (`git init` + `-c user.name/-c user.email` + a commit, in a
  `QTemporaryDir`), NEVER at this repository and NEVER at a user tree; and a
  slot's expectation ADAPTS HONESTLY where git is absent (`no-repo` becomes
  `no-git`, both NAMES — never a fake pass, and a `QSKIP` only where a leg truly
  cannot run, pinned as a skip rather than claimed). THE FIXTURE LAWS the drills
  wrote down: a cap leg's fixture must be COMMITTED before the ask (an unknown
  path answers `no-blob` before the view ever sees the pair — the first version of
  the cap leg failed on exactly this, and it was the TEST that was wrong, not the
  app); and a PATH-swapped fixture's own PATH is its own enemy — the stuck-`git`
  script must call `/usr/bin/sleep` ABSOLUTELY, because the slot swaps PATH to a
  directory holding ONLY the fake `git`, so a bare `sleep` is unfindable, the
  script exits at once with an EMPTY answer, and the leg silently pins the
  IMPOSTOR face instead of the timeout it claims (the shell's "sleep: command not
  found" lands on stderr, which the app never sees because the channels are
  SEPARATE — the car's own read shape hiding its own fixture's mistake). That leg
  now pins BOTH ends of the wait: `elapsed < 75 × cap` (NO HANG — the child is
  killed, not awaited) AND `elapsed >= cap/2` (it actually WAITED: a refusal that
  arrives at once is a fixture that never stuck). A PATH COMPILER IS STILL NEVER
  SPAWNED BY CTEST, and the pathological faces (`timeout`, `failed`) are produced
  by fake tools on PATH, never by a real repository's slowness.
- **SEVENTEEN C++ MUTATION CONTROLS WITH TEETH AT THIS TREE, TWO RETIRED AS
  VACUOUS** — plus the THREE wheel-side controls of the paragraph above, all three
  with teeth (the C++ count and the Python count are reported separately because
  they bite different mechanisms: a rebuilt binary vs an installed wheel). The
  witnesses are archived (`/tmp/opencode/i5-view-controls.log`)
  and the failures are listed at the pins themselves (a comment block at the end of
  each test file), so the record is findable where the pins are. App side, 10 with
  teeth: the arm door without the line-ending fold (the CRLF slot fails — the base
  would stripe a file whose only difference is CRLF); `setItemDelegateForColumn`
  removed (the delegate face reads `"qt.default"`); `finishTask` without the
  post-run trigger (the commit-as-a-task leg never sees the marks retire); the
  re-arm cap made inert (`gitRearmSkipped` 0 vs 3 and the counted/shown skip face
  goes empty); `headBlob` without the byte cap (**the failure is A LIE**: the base
  comes back ARMED where the app must refuse); `refreshStatus` without `--ignored`
  (TWO slots fail — git's `!!` face never reaches the map, so the gray leg cannot
  exist); `refreshStatus` without the CLEANED map key (the live defect the
  real-repo report caught, pinned from the map side); the project switch without
  its `clearBaseText` loop (fails ONLY through the past-cap tabs — under the cap the
  re-arm's own refusal path clears every tab it reaches); the impostor probe
  classified as `no-repo` (the slot fails at exactly that leg);
  `gitBaseFaceForPath` without the project-face-FIRST ordering (the per-path door
  answers the absent
  reading `no-blob` — a claim about a HEAD the app never reached — instead of the
  repository's own `failed`). View side, 7 with teeth: `gutterWidth()` grown by 6
  when a base is armed (the geometry pin fails with FOUR separate reports — every
  one of the four reads moves); `baseStripeLeft()` pushed into the numbers (the
  in-strip paint probe finds no ink); the live-cap branch made inert (`Stale` never
  arrives); the absolute pair cap made inert (`TooLarge` never arrives); the kind
  collapsed to `Modify` (the kind list differs at index 0); the role map's Modify
  fallback moved (the ink override stops moving the stripe — the colors are
  theme-routed, not painted by a literal); the ruler's base band suppressed (the
  band probe fails). **THE TWO RETIRED, RECORDED BECAUSE AN UNREPORTED VACUOUS
  CONTROL IS WORSE THAN THE GAP IT WAS MEANT TO CLOSE:** dropping the project
  switch's base-face MAP clear alone (nothing observable changed — the re-arm then
  re-answers those tabs anyway, which is what forced the sharper past-cap pin), and
  remapping ONLY the `Insert` kind's role (the ink pin rides a MODIFY hunk, so
  nothing moved; the replacement control that does move is listed above). One
  further run is recorded as a PROCEDURAL blemish: the first attempt at the
  impostor control PATCHED AWAY A CLOSING BRACE, the compile failed, and the slot
  that then "passed" was running a STALE binary — the control was re-run whole
  after a clean build, and this record cites only the re-run.
- **FIVE REAL BEHAVIOR FIXES THE DRILLS EARNED** (each now pinned by a control
  with teeth, and each one a face the code was telling WRONG): (1) `gitProbeFace()`
  answered `""` for an UNOPENED project, and `""` means "a repository is live" — the
  door was lying before any spawn had been asked (now: `no-project`); (2) `headBlob`
  classified only ONE of git's two no-blob wordings, so a new/staged-new file came
  back `failed` (now: both strings, pinned); (3) the project-dock label was seeded
  with a LITERAL while the `gitSummary()` door stayed empty — two sources for one
  truth (now the ctor calls `rebuildGitSummary(); refreshGitChrome();`); (4) THE
  IMPOSTOR PROBE (above): an empty exit-0 toplevel is `failed`, not `no-repo`; (5)
  `gitBaseFaceForPath` consulted the per-path map FIRST, so a stale or absent entry
  OUTRANKED the repository's own answer — the project-level face now answers first
  when the repository QUESTION itself has a face, because no per-path answer can
  be truer than it. Plus the two fixes the FIRST live drill caught before any test
  existed: the `runGit` read loop (the parent-process law) and the collapsed-
  directory trailing-slash key.
- **THE ZERO-DELTA AUDITS, READ BOTH WAYS.** `--codegen` at the I5 tree, and
  RE-RAN once more at the doc-final tree (`codegen-1.19.0-final.log`, exit 0):
  the rejected-FUNCTION set is **IDENTICAL to the archived 1.18.0 set — 1825
  lines each, `comm` empty in BOTH directions**, and the point of the audit is what the
  log does NOT show: none of the SEVEN new view doors nor the new record
  appears there,
  because they CROSSED. Confirmed in the generated wrapper, not assumed:
  `baseChanges` marshals `QList<BaseChange>`, `baseMarksStatus` marshals the
  nested enum, `setBaseText`/`clearBaseText`/`refreshBaseChanges`/
  `baseChangesCoarse`/`baseMarksPending` are in the method table AND in the
  signature strings, and the record's FIVE fields are a `PyGetSetDef` list with
  `kind` typed as `_qmn.qmn.view.CodeEditor.BaseChangeKind`. The GENERATED-FILE
  list grows by EXACTLY TWO names — `qmn_view_codeeditor_basechange_wrapper.cpp` +
  its `.h` (47 → 49 — a generated-file list INCLUDING the five Shiboken log
  files, and the comm against the archived 1.18.0 list is EXACTLY those two names
  in one direction and EMPTY in the other — RE-CONFIRMED at the doc-final tree,
  where the ONLY deltas were exactly those two names and the generated list read
  49 again). A TRAP the re-run caught and records: the raw `--codegen` stdout
  carries Shiboken's OWN section furniture — 4 headers (`Generation disabled by
  type system`, `Unmatched argument type` …) plus dividers and blanks, 19 lines —
  so a raw-to-normalized `comm` invents a +19 delta. The archived sets are the
  FUNCTION-EVIDENCE lines only (I4's record already normalized the path prefix
  the same way); normalize BOTH sides and the set is byte-identical at 1825.
  The two nested ENUMS produce NO file
  of their own, and the shape is read off the wrapper, not from a Shiboken manual:
  the CodeEditor TU carries the `qRegisterMetaType<…BaseChangeKind>` trio (three
  name variants), the smart-enum entries `BaseChangeKind:IntEnum` /
  `BaseMarksStatus:IntEnum`, and the two VALUE TABLES — `Insert`/`Delete`/`Modify`
  and `NoBase`/`Live`/`Stale`/`TooLarge`/`DiffMode` — while the MODULE TU declares
  `init_qmn_view_CodeEditor_BaseChange(PyObject *enclosing)` (the record is
  NESTED, not a module-root type) and lists `{nullptr,
  "_qmn.qmn.view.CodeEditor.BaseChangeKind"}` + the `…BaseMarksStatus` sibling in
  its type table. The record's `kind` field is a `PyGetSetDef` entry typed
  `"_qmn.qmn.view.CodeEditor.BaseChangeKind"`, and the list face is a real
  `QList<qmn::view::CodeEditor::BaseChange>` marshal with a
  `_QList_…_CppToPython_PyList` helper in the module TU — the crossing pinned from
  the generated code AND from Python, both witnesses archived
  (`codegen-wrapper-proof-1.19.0.log`, `codegen-enum-proof-1.19.0.log`). The TU
  name was PREDICTED
  from the pattern and CONFIRMED against the file list BEFORE compiling — the
  ritual that killed the 1.6.1 and 1.7.0 drifts. **THE THREE COPIES, and the
  third one needed NO EDIT**: the typesystem GREW (`<value-type name="BaseChange"/>`
  + two `<enum-type>` siblings), the `_generated` TU list GREW by one, and the
  header list in `build_in_container.sh --codegen` was ALREADY correct because the
  record lives in `CodeEditor.hpp`. That is the 1.6.1 drift shape IN REVERSE and
  belongs on the record: a type whose header is NOT listed errors at generation, a
  type inside an ALREADY-listed header needs no listing, and the rejected log read
  both ways is what PROVES which case you are in. ZERO log lines mention
  `src/app/`, `IdeWindow` or `GitFace` (the app layer never enters codegen), and
  `QMN_GLUE_VERSION` **STAYS 1.2.0** — the codegen log, not the intent, decides the
  class, and this car's new surface is a VIEW-nested record on an already-bound
  class, not glue.
- **THE WHEEL HALF, RUN WHOLE (the wheel crossing the opening said would be needed
  was TAKEN).** Both literals bumped to **1.19.0** (`CMakeLists.txt`,
  `pyproject.toml`); the wheel REBUILT —
  `qmn_native-1.19.0-cp310-abi3-manylinux_2_34_x86_64.whl`, smoke OK, qtmonaco
  parity OK (28 `text_changed` announcements), the whole `/libQt6*` delta EMPTY,
  one QtCore, one QtNetwork; the FOURTH literal (the pydemo wheel path-dep) bumped
  and the headless `uv run main.py --exit-after-ms 1200` run green (exit 0) — RE-RUN
  at the doc-final tree (exit 0 again) against `dist/repaired/`, which holds ONLY
  the 1.19.0 wheel, the 1.9.0 close's stale-wheel drift not repeated. THE
  NEW PYTHON PINS (in `bindings/tests/_smoke_checks.py`, run against the REPAIRED
  wheel with the repo off `sys.path`, plus a control run that proves they have
  teeth — the three controls below) pin from Python: `baseChanges()` returns a
  Python LIST of
  `qmn.CodeEditor.BaseChange` whose four ints read as ints and whose `kind`
  compares against the nested `BaseChangeKind`; the exact record for a hand-picked
  pair — `[(2, 0, 2, 1, Delete)]`, the pure-delete shape with `span 0` on the
  buffer side and the removed line on the base side; both nested enums with their
  five and three members; `refreshBaseChanges()` FALSE with NO base armed (the door
  names itself) and TRUE as the manual escape; `baseMarksPending()` TRUE after an
  edit with the marks still the PREVIOUS table (the debounce face, out of C++ and
  into Python — the reason catch #4 exists); the record's DEFAULT (`BaseChange()`
  is `Modify`, a defaulted record is not a zeroed one) and `operator==` crossing as
  `__eq__`; and the whole DIFF-MODE SUPPRESSION-AND-RETURN block, four legs, through the
  wheel (suppressed-not-dropped, the in-diff-mode ask touches nothing, the return
  is synchronous, and clearing leaves `NoBase`).
  THE PARITY TEST got the honest-absence PAIR: `qmn.Monaco` has NO `set_base_text`
  / `clear_base_text` / `base_changes` / `next_change` / `previous_change` /
  `revert_change` at all (qtmonaco's audited face has no change-gutter API, so an
  invented snake_case name would be a fake parity hook), while the raw
  `qmn.CodeEditor` DOES carry the record type, both enums and all seven doors — the
  pair pinned BOTH ways so neither a fake parity hook nor an accidental crossing
  can hide. `BaseChange` is NESTED like every other record (the module root still
  carries `TextPosition` and nothing else of the kind).
  **THE THREE WHEEL-SIDE CONTROLS RAN AND ALL THREE FAILED WHERE THEY HAD TO**
  (archived as `wheel-smoke-parity-i5-1.19.0.log`, the repaired 1.19.0 wheel
  installed into a scratch prefix, `cwd=/tmp`, the repo off `sys.path`): (A)
  flipping the expected `kind` from `Delete` to `Modify` in the smoke checks dies AT
  that assert and PRINTS the real table — `[(2, 0, 2, 1, <BaseChangeKind.Delete: 1>)]`
  — so the record face is load-bearing, not decorative; (B) INJECTING a
  `set_base_text` attribute on the shim makes the honest-absence loop shout
  `AssertionError: set_base_text`, which is the mechanism that catches an invented
  parity hook; (C) typo'ing `setBaseText` in the raw-presence loop makes THAT loop
  shout, so the presence half has teeth too — and the UNMUTATED parity copy went
  green again right afterwards, so the failures are the mutations and not the
  environment. **ONE PROCEDURAL BLEMISH OF THIS HALF IS WRITTEN DOWN because it is
  exactly the vacuous-pass class this car spent its life refusing:** the first
  re-run invoked `bindings/tests/_smoke_checks.py` AS A SCRIPT and read `exit 0` —
  but that module has NO `__main__` guard, it only DEFINES `run_checks()`, so the
  run executed NOTHING and its greenness meant NOTHING. `smoke_wheel.py` is the
  runner (`from _smoke_checks import run_checks; sys.exit(run_checks())`), and the
  control that then failed INSIDE `run_checks`, at the I5 assert, is the proof that
  the legs really execute in the green run. A check file is not a test binary;
  invoking it is not running it.
- **THE PACKAGE HALF RE-RAN AT THE BUMPED LITERALS**: `cmake --install` into a
  fresh prefix, then the EXTERNAL `examples/consumer` project configured and built
  against it over `find_package(qmn)` + `find_package(qmnGlue)` — "qmn consumer
  smoke OK (installed package, 41 units, 9 spans)" and "qmn glue consumer smoke
  OK (installed shelf, no server and no adapter spawned)". The shelf literal is
  confirmed IN THE ARTIFACT, not in a file: the installed `qmnConfigVersion` reads
  `PACKAGE_VERSION "1.19.0"` against `qmnGlueConfigVersion`'s `"1.2.0"`.
- **THE LIVE RITUAL, never a ctest entry: `--git-report <dir>`, whose exit code is
  the door's truth** (0 = the report RAN, because a reported face — "this is not a
  repository", "this blob is over the cap" — is the truth, not a failure; 1 = the
  ask was impossible). Two archived witnesses over THIS repository, one mid-car
  and one at the DOC-FINAL tree, and the difference between them is the car's own
  diff growing the tree, not the arithmetic changing: **30 status entries**
  mid-car (15 `modified` / 3 `untracked` / 12 `ignored`) and **36** at the final
  tree (21 / 3 / 12), the `untracked` set including `GitFace.cpp`/`GitFace.hpp`
  themselves and the `ignored` set arriving in git's COLLAPSED-directory form —
  which is exactly the face the map-key mutation control pins from the ctest side.
  The report's OWN caps (50 status rows / 12 files opened for the mark table / 8
  mark rows per file) PRINT their excess rather than hiding it:
  "`записей статуса: 36 — капка репорта 12`", "`строк разметки пропущено: 4`"
  (`AGENTS.md` has 12 blocks, 8 shown) and "`… : 1`" (`README.md` 9 blocks, 8
  shown) at the final tree; "`пропущено: 9`" / "`… : 3`" mid-car, where the armed
  twelve included `IdeWindow.cpp` 17 blocks, `CodeEditor.cpp` 11, `IdeWindow.hpp`
  6, `ide_main.cpp` 3, `CodeEditorTheme.cpp` 3. The same walk — probe + status
  read + twelve blob reads + twelve `openFile`s — read 1.40 s of process
  wall-clock mid-car and 213 ms at the final tree, and NEITHER number is a pin:
  that is the wall-clock class again, the faces and the counts are what the ritual
  answers. The faces print as NAMES next to their colors
  ("`лицо='ignored' ink=#8a8f98`"), the vocabulary law visible in a human face as
  well as in a test. **THE EXIT-CODE LAW RE-RAN AT THE FINAL TREE, BOTH ENDS**: a
  reported refusal — a real directory that is not a repository, printing
  `git: это не git-репозиторий` — exits **0**, because that sentence is exactly
  what the door was asked for; an IMPOSSIBLE ask (a path that is not a directory)
  exits **1**
  with `the project must be a DIRECTORY … run --help`. A door that goes nonzero on
  a TRUE answer teaches the next script to ignore the face.
- **LEDGER STATE AT THE CLOSE.** Catch #3 (the diff layer is internal, link-only)
  — UNCHANGED and still NAMED: the car's third user of `qmn::diff` is the VIEW's
  gutter path, and promoting the layer to a real export stays a GATE-level decision
  with its own record. Catch #4 (`baseMarksPending`) — ANSWERED the additive way.
  THE SURFACE THIS CAR ADDED, in one list: view doors `setBaseText` /
  `clearBaseText` / `refreshBaseChanges` / `baseChanges` / `baseChangesCoarse` /
  `baseMarksStatus` / `baseMarksPending`, one view record `BaseChange` with two
  nested enums, three theme roles, and ZERO glue doors, ZERO new library, ZERO new
  mapping or geometry primitive. NEW CARRIES, each with its reason: BLAME stays OUT
  (the owner's exclusion); RENAME DETECTION stays OUT (a moved path has no blob at
  the old path → `no-blob`, pinned as a face); NO WATCHER / NO POLLING (the manual
  door + the task trigger are the only refreshes); a file CREATED after the last
  status read answers `no-blob` rather than `untracked` and its tree color arrives
  at the next refresh — pinned AS the divergence, not smoothed; a tab past the
  re-arm cap keeps its base and its marks and its face door answers the ABSENT
  reading `no-blob` rather than the sharper `outside-repo` a re-armed tab gets; a
  file the resolved repository does not CONTAIN answers `outside-repo` (the
  lexical test first, then the canonical one through `QFileInfo`'s own resolution —
  `QFileDevice::canonicalFilePath()` is private, so the app resolves through
  `QFileInfo`, and the app NEVER calls `QFile::exists`, because a symlink pointing
  OUT of the repository still exists and the repository must not be redefined
  silently); `qmn::search` and `qmn::fuzzy` STILL CROSS NO WHEEL (no Python
  consumer has asked, and car I5's own crossing shows what a real consumer buys:
  the typesystem + TU-list edits, the Python pins and the three wheel-side
  controls); and `qmn::diff`'s export face, `requestWorkspaceSymbol`, the
  per-producer diagnostics replace and other toolchain matchers all ride the cars
  that ask. THE OWNER'S I5 FACE SET (stripes + ruler bands + tree colors +
  navigation + revert-block, BLAME out) shipped COMPLETE.

- **THE ARCHIVED WITNESSES, so this record stays checkable**: under
  `/tmp/opencode/` — `ctest-i5-final-1.log` … `-final-6.log` (the six 10/10 runs
  of one binary tree) and `ctest-i5-app-6.log` (the mid-close 134.3 s run);
  `i5-view-suite-2.log` (the 305/0/2 whole-binary face) and
  `i5-view-legs-run.log` (the 14-leg standalone group, 1.578 s);
  `i5-view-controls.log` (the view-side mutation controls, failures printed);
  `codegen-1.19.0-dev.log` and `codegen-1.19.0-final.log` (the codegen at the car
  tree and its RE-RUN at the doc-final tree, exit 0, with the extracted sets
  `genfiles-codegen-1.19.0-final.set` — 49 names — and
  `rejfn-codegen-1.19.0-final.clean.set` — 1825 normalized function lines),
  against the archived 1.18.0 pair `rejfn-codegen-1.18.0.set` +
  `genfiles-codegen-1.18.0.set` (the comm material), `codegen-wrapper-proof-1.19.0.log` and
  `codegen-enum-proof-1.19.0.log` (the wrapper-side crossings, read off the
  generated code); `wheel-1.19.0.log` (the build/repair/smoke/parity pipeline,
  exit 0) and `wheel-smoke-parity-i5-1.19.0.log` (the I5 Python legs over the
  installed wheel, the three controls with teeth, and the vacuous-runner face);
  `install-1.19.0.log` + `consumer-cfg.log` (the packaging half);
  `pydemo-1.19.0-final.log` (the fourth literal's headless run); and the live
  ritual three times over — `i5-live-ritual-3.log`, `-4.log`, `-5.log`. The
  exit-code re-run at both ends (a real non-repository directory exiting 0 with
  the refusal sentence, a non-directory exiting 1 with the CLI refusal) is quoted
  in this record, not archived as its own file. THE SIXTH ctest run exists
  because a COMMENT-ONLY edit (the door-name correction in `tst_ide.cpp`'s control
  pointer) rebuilt the test binary after the fifth run, and `ninja: no work to do`
  between that rebuild and the run proves the run faced the tree this close ships.

### Car I6 — diff-export (OPENED and CLOSED 2026-11-29, at 1.20.0 — the gate's LAST car, on the owner's answer at the I5 close)

THE OWNER'S ANSWER TO THE I5-CLOSE QUESTION: the gate grows ONE more car, and it
answers the ledger's ONLY still-open API hole at the level the ledger named it —
**`qmn::diff` crosses from internal, link-only to a real export**, with a real
app-side consumer and a real Python consumer behind it. CATCH #3 THUS MOVES FROM
"OPEN AND NAMED" TO "OPENED, THE CAR IS HERE": the promotion is a GATE-level
decision and the gate made it; the car's job is to execute it in the `qmn::search`
/ `qmn::fuzzy` shape and to CLOSE the catch with its own record.

**THE OPENING AUDIT (ran BEFORE any design, as always). The facts:**
- The layer's shipped arithmetic is ALREADY sufficient for the consumer this car
  names: `LineDiff::Result` carries maximal hunks (`originalLine/Count`,
  `modifiedLine/Count`) and the alignment rows; **the line-level edit distance is
  derivable, not a new face — `D = Σ(originalCount + modifiedCount)` over the
  hunks is exactly insertions + deletions**, and the minimality law ("the edit
  count is minimal when `budgetExhausted == false`") is pinned in `tst_diff`
  against a naive LCS DP. Git's rename ratio `1 − D / max(n_old, n_new)` is
  therefore pure app-side arithmetic over ALREADY-SHIPPED records. **NO new kernel
  and NO new face in `src/diff/` unless a consumer of THIS car asks for it** — a
  similarity SCORE door is app-side policy (threshold + caps + refusals are ours),
  not the layer's business.
- The seam today: `src/diff/CMakeLists.txt` sets `EXPORT_NAME internal_diff`, the
  headers are NOT installed, and the only consumer is `qmn_view` (PRIVATE link;
  `#include "diff/LineDiff.hpp"` lives INSIDE `CodeEditor.cpp`, never in a public
  view header). Promotion shape = the `qmn::search` precedent verbatim: `EXPORT_NAME
  diff` + `install(FILES LineDiff.hpp WordDiff.hpp …)`; the export set stays the
  SINGLE `qmnTargets` + `qmnConfig.cmake` (only the glue shelf has its own Config),
  and `qmn_view`'s `$<INSTALL_INTERFACE:qmn::internal_diff>` line re-names to
  `qmn::diff`. `tst_diff` ALREADY is a ctest entry ⇒ **ctest stays TEN**.
- The layer has THREE compute sites inside the view today (M10 diff mode, M10b
  inline word wash, I5 base marks) — all keep working through the same link; the
  promotion changes PACKAGING, not callers.

**A NEW LEDGER CATCH THE OPENING AUDIT FOUND — catch #5, OPENED at the OPENING
(before any code, which is exactly what the ledger rule is for): the PYTHON
crossing has NO link home for the extension.** The `_qmn` extension links
`qmn_view`/`qmn_glue`; since 1.19.0 `qmn_view` PRIVATE-links the diff layer, and
CMake DROPS a PRIVATE archive from a STATIC export, so at wheel-import a Shiboken
wrapper for `LineDiff::compute` would meet `undefined symbol: …LineDiff7computeEP…`
— the 1.7.0 drift class again, this time on the LINK side rather than the TU-list
side. `pyproject.toml` compiles the project from source, so the fix is a wheel-build
link entry; the honest ORDER is a codegen + import PROBE FIRST (machine J3's first
leg), so the crossing's shape is read off the generator before anyone writes a
wrapper by hand.

**OWNER DECISIONS AT THE OPENING (asked before a line of code, the gate's ritual):**
- (a) **The consumer is rename-aware arming, and its visual face is ONE thing**:
  a renamed file's gutter. The tree stays EXACTLY as I5 shipped it (red `D` +
  green `??` pair, the recorded divergence NOT touched), `GitStatusDelegate` and
  the ink table `gitTreeColorFor` are NOT edited, and NO new tree face appears.
  What changes: for a deleted/added PAIR that the app's similarity arithmetic
  calls a rename, the app reads `git show HEAD:<OLD path>` (STILL the same three
  calls — no fourth git call is invented) and arms the open tab's base from the
  OLD blob, so the view paints marks instead of the `no-blob` refusal face. THE
  LAYERING LAW OF I5 RIDES UNTOUCHED: the view learns NOTHING about renames — its
  marks are still VCS-blind, the word "rename" never enters a view type, and the
  arming stays a plain string handed through `setBaseText`.
- (b) **The wheel crossing IS TAKEN, and its consumer-ask is named**: raw
  `qmn.LineDiff` / `qmn.WordDiff` for Python code that wants hunks WITHOUT a
  widget (`Monaco.open_diffs` already exists and is the VIEW's two-column mode —
  it was never an answer to "give me hunks"). THE BIGGEST CROSSING YET: two
  owner classes + SIX nested records (`Hunk`, `Row`, `Result`, `Token`, `Span`,
  `Result`) = EIGHT new bound types, all plain-Qt-typed, none a QObject. THE SHIM
  GETS NOTHING — qtmonaco's audited face carries NO diff arithmetic, so an
  invented `Monaco.diff_lines` would be the fake parity hook the parity test
  exists to refuse; the honest-absence PAIR (shim absent, raw present) is pinned
  BOTH ways, exactly as I5's `set_base_text` pair was.
- (c) **blame STAYS OUT** (the I5 owner-exclusion not lifted): this car's record
  writes that the exported layer is the PREPARATION a future blame train would
  stand on (provenance by composing hunks across successive blob pairs), and stops
  there — no history reads, no annotation surface, no blame face.
- (d) NO watcher/poll (I5's cost decision not revisited), NO staged-vs-HEAD base
  door, NO app-side diff panel (the view's diff mode owns two-column UI).

**MACHINES:**
- **J1 — the promotion (packaging, not arithmetic).** `EXPORT_NAME diff` +
  installed headers; `qmn_view`'s INSTALL_INTERFACE line re-named; the packaging
  smoke's target audit reads the installed `qmnTargets` BOTH ways — `qmn::diff`
  PRESENT, `qmn::internal_diff` GONE (the promotion's own face); an external
  `examples/consumer` leg (a THIRD smoke TU) drives `LineDiff::compute` + a
  `WordDiff::compute` span over the INSTALLED package and pins the `D = Σ counts`
  identity against the expected hunks (the derivation the app will lean on, pinned
  OUTSIDE this repository). `tst_diff` rides unchanged plus the D-identity leg.
- **J2 — the app-side rename arithmetic + arming.** `GitFace` keeps its THREE
  calls and adds NO fourth: the status map's `D`-rows and the untracked/added rows
  are the CANDIDATES, and the app's pairing runs the layer over blob pairs it has
  already read. EVERY LIMIT IS A NAMED CLASS CONSTANT A TEST CAN NAME (the I4/I5
  posture): a minimum-similarity threshold — **ANSWERED AT J2'S OPENING
  (2026-11-29, the owner decides, the car does not borrow): 0.70, named
  `kRenameMinSimilarity`, over the measure `similarity = 1 − D /
  max(lines(a), lines(b))` with `D = Σ(originalCount + modifiedCount)` (the J1
  derivation, pinned outside the repository for exactly this arithmetic)** — the
  VALUE being deliberately STRICTER than git's 50 % rename default because a
  WRONGLY armed base is a story about another file, the exact invention this gate
  refuses, with the ambiguity refusal sitting underneath it rather than being
  tuned away; a candidates-per-refresh cap, a pair-size cap reusing the existing blob-bytes cap
  (the `binary` face refuses BEFORE any compute — `headBlob`'s NUL-bytes test at
  GitFace.cpp:408 is the gatekeeper, so a binary pair never reaches the layer), and
  an ambiguous-candidate refusal (two plausible old paths for one new path = NO
  rename face, said by NAME; a rename the app is not sure about stays the honest
  I5 divergence). The arm door: `openFile`/tab arming consults the rename pair map
  BEFORE answering `no-blob`, and `gitBaseFaceForPath` for a renamed path answers
  the ARMED face ("" = a base IS armed) while `gitBaseSummary()` carries the
  from-path truth — the sentence stays made in ONE place. Pins in `tst_ide` over
  the scratch-repo law (git spawned only at a test-built `QTemporaryDir`): a real
  `git mv` + an edit ⇒ the gutter marks arrive, the old path's `no-blob` pair
  stays visible in the tree, an over-cap or binary pair refuses BY NAME, an
  ambiguous pair refuses, and the view's type set is grepped for the VCS-blindness
  law. Mutation controls with teeth, named in the pointer blocks as I5's are.
  THE OPENING NAMED THE THRESHOLD `kRenameMinSimilarity`; **THE SHIPPED NAME AND
  MEASURE, recorded at the close so the opening does not mislead a later car:
  `IdeWindow::kRenameMinSimilarityPermille` = 700 over INTEGER PERMILLE
  `1000 × (denom − D) / denom` with `denom = max(lines(old), lines(new))` — the
  same ratio read in permille, because a pin has to NAME the number a threshold
  compares (the J2 record carries the reason).**
- **J3 — the wheel crossing.** FIRST LEG = the codegen+import PROBE (catch #5's
  shape read off the generator before any hand-written line): the THREE copies all
  grow for once (typesystem entries for the EIGHT types, `bindings/CMakeLists.txt`
  HEADERS + `_generated` TU names, AND `build_in_container.sh --codegen`'s header
  list — the first car since G3 to touch the third copy, and the audit reads it
  BOTH ways: the expected TU names PRESENT, the rejected set DELTA-EXPECTED — the
  plain-Qt statics CROSS, and any record the log says is REJECTED becomes an
  honest absence WITH A REASON, never a silent hole); the extension's link gains
  the diff library (the catch-#5 fix, proven by an IMPORT that resolves, not by an
  assertion); smoke pins from Python: `LineDiff.compute(a, b).hunks` as a list of
  records with the four ints, the same `D = Σ` identity recomputed IN PYTHON as an
  independent witness, `budgetExhausted` as a bool, `WordDiff.compute` spans +
  `changedTokens`, and `tokenize` as a returned list; THREE controls with teeth
  (flip an expected hunk boundary; INJECT a name on the shim so the honest-absence
  loop shouts; typo a raw door so the presence loop shouts), each followed by the
  UNMUTATED copy going green; the parity test's honest-absence PAIR for
  `qmn.Monaco` (NO `diff_lines`/`diff_words`/any invented snake_case) pinned both
  ways. THE RUNNER LAW rides (a check FILE with no `__main__` guard is NOT a run —
  I5's recorded blemish).


- **CLOSE.** Two package literals 1.19.0 → 1.20.0 (CMakeLists + pyproject) + the
  FOURTH literal (pydemo's wheel path-dep) + wheel rebuild → smoke + parity + the
  new controls against the REPAIRED wheel, cwd=/tmp, repo off `sys.path`; the
  `--codegen` zero-delta audit vs the archived 1.19.0 sets (the FUNCTION set moves
  only by what the crossing REJECTS — expected and named in advance); the
  packaging smoke with its new diff leg; ctest TEN entries (J1/J2 add no binary);
  the live ritual face — `--git-report` gains a rename line? NO: the report is a
  READ face of the git side, and the rename arithmetic is app-side, so the live
  ritual over THIS repo re-runs as the face I5 shipped plus a rename section —
  **ANSWERED AT J2'S OPENING (2026-11-29): YES, `--git-report` GROWS THE RENAME
  FACE** (the candidate pairs and the named refusals, the caps COUNTED AND SHOWN),
  because the report is the only face that shows the pairing arithmetic over a
  REAL tree, and over THIS repository the honest answer is ZERO candidates — a
  reported refusal is the truth, never a failure; the
  four close records; and **catch #3 recorded CLOSED** — the layer's export face,
  its installed headers and its external consumer leg all standing, with J3's
  crossing as the FIRST real Python consumer the promotion ever had.

**J1 BUILT 2026-11-29 — the promotion is real because a project OUTSIDE this
repository asks the layer and gets an answer, not because a CMake line changed.**

- **THE PACKAGING FACE (four files, no arithmetic touched).** `src/diff/CMakeLists.txt`:
  `EXPORT_NAME internal_diff` → **`diff`**, and a NEW `install(FILES LineDiff.hpp
  WordDiff.hpp DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/qmn/diff)` — both public faces
  installed src-relative like every real layer. `MyersCore.hpp` STAYS uninstalled:
  it is the two shipped classes' shared kernel, and the reason is written at the
  install site, not left to inference. `src/view/CMakeLists.txt`: the link SHAPE is
  UNCHANGED — `PRIVATE qmn_ts qmn_diff` in the build tree, and the exported edge
  re-named by `$<INSTALL_INTERFACE:qmn::diff>` — because the view is a consumer of
  the archive, not of the library's public face, and the I1 `qmn::search` precedent
  says an app that wants the layer links it DIRECTLY instead of leaning on a
  transitive edge. `qmnTargets` (ONE export set) and `qmnConfig.cmake` UNTOUCHED —
  the glue shelf is still the only member with its own Config, and the comment
  blocks in both files keep the M10 record readable BEFORE the J1 record so a
  reader sees both shapes; the same both-shapes wording was corrected in the three
  places that described the old shape as current (`src/protocol/CMakeLists.txt`,
  `src/search/CMakeLists.txt`, `src/search/SearchEngine.hpp`, and the base-mark
  block of `CodeEditor.hpp`, whose catch-#3 paragraph now says what changed since —
  the layer is a real export — and what did NOT: the view still gets a plain STRING
  base, still never spawns, and its marks still carry no VCS concept).
- **THE AUDIT READ BOTH WAYS, in the ARTIFACT.** A fresh `cmake --install` into
  `/tmp/opencode/prefix-j1` lists `qmn::core qmn::dap qmn::diff qmn::fuzzy
  qmn::internal_tree_sitter qmn::lsp qmn::protocol qmn::search qmn::view`:
  **`qmn::diff` PRESENT, `qmn::internal_diff` GONE (0 hits)**, and
  `include/qmn/diff/` = `LineDiff.hpp WordDiff.hpp` and nothing else. The archived
  1.19.0 prefix is the BEFORE witness in the same directory pair: 5 `internal_diff`
  hits, no `include/qmn/diff` at all. `qmn::view` carries
  `…;qmn::diff;$<LINK_ONLY:qmn::diff>` — its PRIVATE link made reachable for a
  consumer, which is the point of the INSTALL_INTERFACE line and NOT a promotion of
  the view into a diff-typed header (the view's public headers still name ZERO diff
  types, and the whole diff library sits BEHIND the view's own include dir).
- **THE EXTERNAL CONSUMER LEG — a THIRD smoke TU, `examples/consumer/diff_smoke.cpp`
  + `qmn-consumer-diff-smoke`, linking `qmn::diff` and NOTHING else** (plus
  `Qt6::Core`, which `find_package(qmn)` brings). It never links `qmn::view`, so the
  link is the C++ analogue of catch #5's problem: if the export name, the archive or
  the installed headers were wrong, this TU meets a missing face at CONFIGURE, at
  COMPILE or an undefined symbol at LINK — and the in-repo `tst_diff`, which links
  the target in the BUILD TREE, could never see any of it. QtCore-only, so it needs
  no `QT_QPA_PLATFORM`; and the leg ACTUALLY RUNS in CI — `.github/workflows/ci.yml`'s
  packaging step gained the binary in BOTH jobs, so the promotion is not a target
  that merely builds. The TU's `static_assert`s pin `LineDiff::kAutoEditBudget ==
  2048` and `WordDiff::kAutoEditBudget == 256` (a consumer sizing a compute READS
  those numbers, so their values are installed contract, and a rename cannot hide),
  and `#include "diff/MyersCore.hpp"` sits in the file as a COMMENT — the build of
  this TU against the prefix is the proof that the kernel seam stayed shut from the
  outside.
- **THE GROUND-TRUTH LESSON, written because the first draft of that TU was WRONG
  FIVE TIMES and the shipped code was right.** The hand-guessed expectations were
  rewritten to what the layer actually answers, and the corrected numbers are the
  ones J2's ratio math will divide by: adding ONE line is **ONE edit** (hunk
  `[2+0 / 2+1]`, `rows` 6, Σ=1) — not two, because a pure hunk carries a 0 on one
  side; the reversed pair answers `[2+1 / 2+0]`, Σ=1 (the same distance — the PAIR's,
  not one side's); a two-line insert is `[1+0 / 1+2]` Σ=2 and the delete shape
  `[1+2 / 1+0]` Σ=2; empty→b is one hunk `[0+0 / 0+6]` Σ=6; equal documents give ZERO
  hunks, `rows.size() == a.size()` and Σ=0. **THE FACT J2 NEEDS AND THAT NO PIN
  STATED BEFORE:** with the `k1 m1 m2 k2` / `k1 n1 n2 k2` fixture, `compute(x, y, 0)`
  answers `budgetExhausted` with ONE hunk `[1+2 / 1+2]` and Σ=4 — and the AUTO
  `compute(x, y)` is **ALSO `budgetExhausted`** with the SAME hunk and the SAME Σ=4,
  because for that pair the true D equals the coarse cost (the middle regions share
  no line, so 2 deletes + 2 inserts is the answer either way). **An exhausted result
  does NOT lie about COST — it says what it is through `budgetExhausted`.** So J2's
  similarity ratio may read Σ from a coarse result, but it must READ the flag rather
  than assume minimality; the flag is the face, and the number stays honest. On the
  word side: `tokenize` TILES the line (the token widths sum to the line length,
  edges meet exactly, 5 tokens for `foo bar baz`); ONE changed word is **TWO token
  edits** (`changedTokens == 2`, a delete plus an insert) with spans `[4,7)` on BOTH
  sides; a pure word DELETION leaves `modifiedSpans` EMPTY while `changedTokens`
  stays 2 (the one-sided shape a consumer must not read as "no change"); and the
  budget-0 word pair answers `exhausted` with one whole-line span per side and
  `changedTokens == tokenize(a).size() + tokenize(b).size()`.
- **`tst_diff` GREW BY TWO SLOTS, and the honest reason is one sentence: `Result`
  carries NO edit distance, so the identity the app is about to lean on had ONE
  hand-picked pin and NO symmetry law.** The machine text said "tst_diff rides
  unchanged plus the D-identity leg"; what that needed to become is the pair law the
  exported face now promises. NEW: `hunkCountsSumToThePairSymmetricEditDistance`
  (every pair of an 8-case hand table — the two `pureInsertion`/`pureDeletion`
  fixtures against EACH OTHER, both single-sided shapes against the empty document,
  the equal pair, and the two `budgetExhausted` cases (the hand fixture and a
  600-vs-500-line seed pair `0xC0FFEE`) — each direction asserts the SAME Σ AND that
  the hunks are ordered, in bounds, non-empty and side-non-empty, using the file's
  OWN `verifyCommonInvariants` rather than a weaker copy; plus 200 random pairs from
  the `randomProjections` shape) and `wordChangedTokenCountIsPairSymmetric` (6 hand
  pairs + 150 seeded pairs, each asserting Σ symmetry, spans tiled, spans ordered and
  every span sitting on token edges of its own side). `tst_diff` is 25 → **27 slots**,
  `Totals: 27 passed, 0 failed`, and **ctest STAYS TEN entries** (J1 adds no binary —
  the new consumer TU is a packaging-smoke target, not a ctest test).
- **FIVE MUTATION CONTROLS RAN: FOUR WITH TEETH, ONE RETIRED AS VACUOUS AND NAMED**
  (all five archived in `/tmp/opencode/i6-j1-controls.md` with the exact injection,
  the exact failure text and the log paths). **C1** the promotion NOT taken
  (`EXPORT_NAME internal_diff` + the view's re-name back): the installed package
  ships `qmn::internal_diff` and NO `qmn::diff`, and the consumer **CONFIGURE fails,
  exit 1** — `Target "qmn-consumer-diff-smoke" links to: qmn::diff but the target was
  not found`; no binary exists, so no OK can print (checked with `ls`). **C2** the
  header install deleted (name stays promoted): install succeeds, `include/qmn/diff`
  is ABSENT — catch #3's literal face restored — the consumer configures, and the
  BUILD fails `fatal error: diff/LineDiff.hpp: No such file or directory`. **C3** a
  table-legal, NON-minimal answer (one extra delete hunk on the longer side only,
  `Hunk{original.size()-1, 1, 0, 0}` appended after the hunk walk, `rows` untouched):
  the consumer FAILS 3 checks (`rev.hunks.size() == 1`, `editsOf(rev) == edits`, the
  two-line delete shape) and the new in-repo slot fails at
  `'totalEdits(ba) == totalEdits(ab)' … reversed sum 5 != forward sum 4`, with
  `minimalityVsNaiveLcs` naming NON-MINIMALITY outright and `randomProjections` /
  `emptyAndSingleSided` / `pureDeletion` / `repeatedLines` failing too. THE FIRST
  ATTEMPT AT C3 IS ALSO WRITTEN DOWN: the obvious coordinates `Hunk{0, 1, 0, 0}`
  landed INSIDE the common prefix the walk had already consumed and **CORRUPTED the
  run** (`27 passed, 2 failed, 6 CRASHED`) — the invariants leg caught a structurally
  illegal hunk before the Σ law ever saw it, which is exactly what the invariants leg
  is for, but it makes that injection a failed APPROACH, not a control. **C4**
  `WordDiff::changedTokens` counting only the ORIGINAL side: the consumer FAILS
  `w.changedTokens == 2` and BOTH word legs fail
  (`wordChangedTokenCountIsPairSymmetric`, `wordChangedTokenCountMatchesNaiveLcs`).
  **C5 — RETIRED AS VACUOUS AND NAMED:** deleting the `$<INSTALL_INTERFACE:qmn::diff>`
  entry from `qmn_view`'s link leaves the consumer build GREEN, because CMake ALREADY
  exports a STATIC library's PRIVATE dependencies as `$<LINK_ONLY:…>` — the mutated
  prefix's `qmnTargets.cmake` still carries `$<LINK_ONLY:qmn::diff>` and
  `build.ninja` still puts `libqmn_diff.a` on every view-consuming link line. So that
  explicit line is NOT the load-bearing mechanism the M10 comment's wording leaned
  on; the line stays (its comment names the reason — the archive made reachable for a
  `qmn::view` consumer, exactly like the vendored tree-sitter edge) but the record
  says plainly that a control failed to give it teeth.
- **AN HONESTY EVENT THIS MACHINE PRODUCED BY ACCIDENT, WRITTEN INSTEAD OF HIDDEN.**
  While reverting C1 the shell ran `git checkout src/diff/CMakeLists.txt
  src/view/CMakeLists.txt` — and those two files carry J1's own UNCOMMITTED work, so
  the checkout WIPED the machine's promotion edits (the very next install read
  `qmn::internal_diff` again). Both CMake blocks were re-applied from their own
  comment records and the machine's verification was then RE-RUN FROM SCRATCH —
  fresh prefix, fresh consumer project, all three consumer legs, `tst_diff`, and the
  full `ctest` — rather than trusted from an earlier run. LAW FOR THE REST OF THE
  CAR: **a mutation control reverts with a targeted patch of the injected text, NEVER
  with `git checkout <path>`, while that path carries the car's uncommitted work**
  (the same family of mistake as `git add -A` with `pydemo/diff_live.py` in the tree).
- **THE MACHINE'S NUMBERS, re-taken on the FINAL J1 tree** (after every control
  revert, every comment correction and the CI addition — the artifact verification
  was re-run from scratch rather than trusted from the pre-control runs: fresh
  `cmake --install` into a clean prefix, fresh consumer project, fresh `ctest`).
  Full `ctest`: **10/10 passed, Total Test time (real) = 132.90 s and 133.02 s in
  two runs** (`diff` 0.17 s), inside the I5 range (133.6–138.5 s), and it is a
  wall-clock reading, never a budget. `tst_diff` standalone: **27 passed, 0
  failed**. The consumer project against the honest prefix:
  `qmn consumer smoke OK (installed package, 41 units, 9 spans)`, `qmn glue consumer
  smoke OK (installed shelf, no server and no adapter spawned)`, `qmn diff consumer
  smoke OK (installed package: D=1 pure insert, D=1 reversed pair, 4 coarse edits
  pinned honest, 2 token edits for one changed word, no kernel header)` — all exit 0.
- **WHAT J1 DID NOT DO.** ZERO arithmetic change in `src/diff/` (the promotion asked
  for no new face and got none — `D = Σ(originalCount + modifiedCount)` stays
  DERIVED, and J1 is the machine that proves a consumer can derive it correctly from
  the installed headers alone); no app-side rename face (that is J2, which asks the
  owner its threshold before it computes); no wheel or binding work (that is J3,
  whose first leg is the codegen+import probe); no second CMake Config; no new ctest
  entry. **Catch #3 STAYS OPEN at this machine** — it records CLOSED at the CAR's
  close, when the wheel's link face (catch #5) and the Python consumer exist too; the
  AGENTS/README/CHANGELOG wording about the export moves at that close, not now.


**J2 OPENED 2026-11-29 — the measurement and a scratch-repo PROBE ran before the
  design, and the probe found a face the stub's wording blurred.**

- **THE COST CURVE (the caps' authority, the I5 posture).** A bench over REAL
  repository text with rename-style mutations (delete/change/insert a fraction of
  lines, deterministic, no RNG), linked against the built `qmn_diff`, one
  `LineDiff::compute` per pair: 432-line pair ≈ 0 ms, 777/777 ≈ 0 ms, 4 146-line
  heavy-mutation pair 2 ms, 7 212 lines 5 ms, **10 950 lines 14 ms**; and the
  pair-LOOP cost, heaviest 4k leg repeated — **10 pairs 27 ms, 25 pairs 65 ms, 50
  pairs 135 ms, 100 pairs 272 ms** (each iteration also re-reads and re-mutates,
  so those are upper bounds on the compute alone). Every `similarity` in that run
  sits between 0.86 and 0.99 and NO leg exhausted the 2048-edit auto budget, i.e.
  the arithmetic answers MINIMAL at repository sizes — the regime the 0.70
  threshold lives in. So the pairing is cheap for ordinary files and the risk is a
  MULTIPLICATION of pairs, not one big pair: hence a cap on PAIRS, and the pair's
  own size bounded by the caps that already exist (the 4 MiB blob cap refuses a
  huge pair before any compute). Wall-clock again — a run class, never a budget.
- **THE PROBE, a scratch repo in `/tmp/opencode/renametest`, and what it CHANGED
  about the design.** `git status --porcelain -z` reports TWO different shapes for
  what a user calls "I renamed a file", and only ONE of them needs this car's
  arithmetic: a STAGED rename arrives as git's OWN pair — `R  sub_rename_me.txt`
  followed by the NUL-separated ORIGINAL path `old.txt` — while a rename the user
  made in the working tree and never staged arrives as an UNRELATED PAIR OF ROWS:
  ` D x.txt` (worktree-side delete) and `?? x2.txt` (untracked new file), with
  NOTHING linking them. The stub's sentence ("the status map's `D`-rows and the
  untracked/added rows are the CANDIDATES") describes the second case only, and it
  would have THROWN AWAY the first: the parser at `GitFace.cpp:236-283` reads a
  rename entry, then `++i` SKIPS the original path on purpose ("the map keys on
  the path the user sees now") — the truth git already paid for is discarded. J2
  reads it back into a `renameOrigin(absPath)`-shaped door INSTEAD of re-deriving
  it, and **a git-declared rename gets NO threshold and NO arithmetic at all** —
  git named the pair, so the app repeats it, and the 0.70 constant is only ever
  consulted where git stayed silent. Inventing a similarity for a pair git already
  named is the same invention this gate refuses, wearing a number.
- **THE CAPS, NAMED, each with a counted-and-shown skip face:** **THE OWNER ANSWERED
  THE NUMBERS AT J2'S OPENING (2026-11-29), FROM THE CURVE ABOVE: 20 candidates PER
  SIDE (`kRenameCandidateMax`) and 100 pair COMPUTES per pass (`kRenamePairMax`)** —
  the curve puts 100 heavy 4k-pairs at ~0.3 s and the 11k-line single pair at 14 ms,
  so the cap bounds the MULTIPLICATION at a cost a trigger can pay; a candidates-per-
  side cap (the D-rows and the added-rows each bounded), a PAIR-COMPUTE cap (the
  multiplication the measurement above bounds — 100 pair computes, which the bench
  puts at ~0.14 s for 4k-line pairs and ~0.7 s for the 11k-line leg at the worst
  mutation strength, at ONE of the three defined triggers and never on a
  keystroke), and the pair's SIZE gate which REUSES the existing 4 MiB blob cap on
  the HEAD side and adds the SAME two gates (byte cap + the NUL-bytes binary test)
  on the WORKING side, because today only `headBlob` refuses a binary and an
  untracked new file is read from disk, not from git — an ungated disk side would
  make the "binary refuses BEFORE any compute" pin half-true. THE CAP DIVISION
  STAYS THREE CURRENCIES AND STAYS PINNED: bytes at the git face, LINES at the
  view's marks, PAIRS at the pairing.
- **THE LAYERING READ, stated before the first line of J2 code:** the arithmetic
  lives in the APP (the window/pair-map TU), which now links `qmn::diff` DIRECTLY,
  and `GitFace` STAYS what I5 shipped — a client of NO qmn layer, three read-only
  calls, plain strings in and out. The pairing needs the NEW side's text, and that
  text comes from the WORKING FILE on disk (the same read the tab does), not from
  git: no fourth git call, no new kind of call, and the OLD side reuses
  `headBlob`. And the arming law rides whole: the view gets a plain STRING through
  `setBaseText`, the word "rename" never enters a view type, and the pin for that
  is a GREP over the view's own public headers asserting the absence — a law pinned
  as DATA, not a promise in a comment.

**OPEN QUESTIONS this car owes the owner (asked at the machine that asks, never
answered by the car itself): J2'S TWO ARE ANSWERED — asked at J1's close on
2026-11-29 and decided by the owner before a line of J2 code: the rename
threshold VALUE is 0.70 (git's 50 % is a borrowed default and the car does not
borrow it) and `--git-report` DOES grow the rename face with the caps counted and
shown.** J3'S QUESTION IS ANSWERED AT ITS OWN OPENING (2026-11-29): **YES, `pydemo`
GROWS THE HUNK LEG** — the crossing's consumer-ask gets a face (the I5 lesson: a
crossing with a real consumer is a crossing with a face), and the full decision sits
at the J3 OPENED block below. No car question stands open now.

**J2 CLOSED 2026-11-29 — the rename arithmetic is app code, its face is the moved
file's gutter, and every refusal in the vocabulary names itself.**

- **WHAT SHIPPED (five files touched, one TU born).** `src/app/RenameMap.{hpp,cpp}`
  — the pairing, QtCore-only, the ONLY TU in the app that includes `diff/` (a pin,
  not a hope: control C13 shows a second consumer shouting). `GitFace` stays a
  client of NO qmn layer and grows four read doors plus `statusPathsAbsolute()`
  and `blobMaxBytes()` — and one parser change that is the whole opening's find:
  the `R ` row's NUL-separated original path is KEPT, not skipped, and exposed as
  `renameOrigin`/`renameNewPaths`/`renameOldPaths`; `forgetRepo()` clears the
  pairs with the rest of the repository face. `IdeWindow` grows `rebuildRenameMap()`
  called ONLY at the three defined triggers (project open / the manual door /
  after a task run — NO watcher, NO polling, the I5 limit carried by NAME), the
  ARM DOOR NOW PAIR-FIRST (the base for a moved file comes from the OLD path's
  blob; asking `headBlob` about the new path answers `no-blob`, true of the path
  and false of the file), the old-side blob reads MEMOIZED per pass, the
  `rename-` vocabulary, three sentence-makers (one each: the from-path truth,
  NAME→sentence, the counted summary line — the drift car I5 recorded is what
  that law prevents), `renameArmedFrom_` for the tab's truth line, and
  `setRenameCapsForTest` (the `setGitCapsForTest` precedent). The caps and the
  threshold are class constants a test can NAME: `kRenameMinSimilarityPermille`
  700 over `1000×(denom−D)/denom`, `denom = max(lines(old), lines(new))`,
  `D = Σ hunk(originalCount+modifiedCount)` — the Σ identity machine J1 pinned
  from the INSTALLED headers, used here for the first time — plus
  `kRenameCandidateMax` 20 (PER SIDE) and `kRenamePairMax` 100, both owner-chosen
  at the opening from the curve. `LineDiff::kAutoEditBudget` is READ back
  (`RenameMap::autoEditBudget()`) — no second copy of the layer's number lives in
  the app, and control C9 proves the same law on the window's own disk-side cap.
- **THE TWO-FACES FACT, as the opening found it and the code now honours it:** a
  git-declared pair is READ BACK with NO threshold and NO arithmetic — the witness
  is the live report's own line over a scratch repo: `пара: renamed.txt <-
  old.txt (1000‰, git)` with **сравнено пар 0**, zero computes, while the
  working-tree case (` D x` + `?? x2`, nothing linking them) runs the arithmetic:
  the same report over a heavier worktree fixture answers `875‰` for the accepted
  pair and `rename-dissimilar` for a 10-scattered-change near-miss. The arithmetic
  never touches a pair git already named — repeating a truth git paid for is not
  a guess, and inventing a similarity for it is the invention this gate refuses.
- **EVERY REFUSAL HAS A WITNESS (the live `--git-report`, NEVER a ctest entry;
  logs archived at `/tmp/opencode/i6-j2-report-scratch.log` and
  `i6-j2-report-thisrepo.log`):** `rename-ambiguous` forward (one new file, two
  deleted twins that BOTH clear the bar: 1 refusal) and reverse (one deleted file,
  two new files that both look like it — a split — 2 refusals, the likelier real
  case); `rename-coarse` where `budgetExhausted` is TRUE and the sentence names
  the layer's own budget ("бюджет 2048 правок") — the live face needs a
  1200×1200 fully-disjoint pair, a 400×400 random pair does NOT exhaust and
  answers `rename-dissimilar` (measured, recorded); `rename-binary` and
  `rename-too-large` on the DISK side (the opening's new gates: the 4 MiB cap +
  the NUL-bytes test, applied to the working file too, because only `headBlob`
  refused a binary before this car); `rename-cap` counted and shown on both sides
  ("капка: не смотрели 300 пар", "20 …из 25…"); `rename-no-candidate`,
  `rename-unreadable`, `rename-empty-pair`. **Over THIS repository the honest
  answer is ZERO rename candidates** — the report at the car's own tree reads
  `пар 0 · сравнено пар 0` and prints `rename-no-candidate (3)` for exactly the
  three untracked files the car itself is adding, exit 0: a reported refusal is
  the truth, never a failure. The report's OWN caps are named too
  (`kReportRenamePairsMax` 12 / `kReportRenameRefuseMax` 12) and their excess
  prints.
- **THE HONEST ABSENCE THE CAR FOUND — the `rename-unseen` face.** The first
  `faceFor` answered `""` for a path the pass never considered, which is the SAME
  face a STANDING PAIR answers: a door that cannot tell "the app vouches for this
  pair" from "the app never looked" lies by silence. The name
  `rename-unseen` joined the vocabulary, the arm door now reads `oldPathFor`
  directly instead of inferring a pair from an empty face, and the tab's truth
  line prints only a REFUSAL sentence (an ordinary tracked file gets silence —
  nothing was asked of it, nothing to explain). This is the car's own
  face-foundation lesson, and it is pinned as data: `keep.txt` answers
  `rename-unseen` in the ambiguity slot.
- **THE SPEND, MEASURED TWICE (wall-clock, never a budget).** The cost curve
  re-ran on the final tree (`/tmp/opencode/i6-j2-costcurve.log`): the 10 950-line
  single pair 14 ms, the 4 519-line pair 1–3 ms, 100 heavy pairs 300 ms. And the
  finding the pairing's shape turns on: at these sizes the ARITHMETIC IS NOT THE
  COST — a blob read is a `git show` spawn at 2.7–4.3 ms (car I5's measured
  pair), so up to 20 old-side reads per pass ≈ 50–90 ms of SPAWN against ≤ 300 ms
  of arithmetic AT the cap and typically ~1 ms below it. Hence the memoization
  (each old path's blob read once per pass) and the candidate cap: the caps bound
  the spawn multiplication, which is the only way this work gets expensive.
- **THE CONTROLS: 17 RUNS, 16 WITH TEETH, 1 RETIRED AS VACUOUS AND NAMED**
  (witness `/tmp/opencode/i6-j2-controls.md` + `i6-j2-controls-b.md`; every
  revert is a TARGETED PATCH of the injected text — never `git checkout <path>`
  while that path carries the car's work, the machine-J1 law — and after every
  revert the UNPATCHED slot went GREEN again, so the failures are the mutations):
  C1 the arm door keeps the pair but throws its answer away → the moved file
  answers `no-blob` and gets no gutter at all (the lie, visible); C2 the parser
  back to skipping the `R ` original path → pair count 0, and the arithmetic
  cannot rescue it because an `R ` row is EXCLUDED from the candidate pools by
  construction; C3 Σ spelled as the hunk COUNT instead of the counts' sum → the
  cross-witness pair dies (the slot that compares the app's Σ against the VIEW's
  marks is what catches it; the coarse slot did NOT react — recorded plainly);
  C4 the `budgetExhausted` flag ignored → the face turns into a MEASURED
  similarity the layer refused to finish; C5 the reverse-ambiguity check removed
  → two tabs armed from the SAME old blob, favorites with nothing named; C6/C7
  each cap removed → the counted-and-shown numbers lie (kept answers 4 where the
  cap claims 2; computes answers 4 where the cap cut the 4th); C8 the disk-side
  byte cap + NUL test removed, and C8b ONLY the NUL test removed → the half-true
  sentence the opening named, made visible as `rename-dissimilar` where
  `rename-too-large`/`rename-binary` must answer; C9 the disk reader keeps its OWN
  copy of the cap constant → the test door moves one side and not the other —
  the second set of numbers the cap law forbids, FOUND BY THE PIN that lowers the
  cap; C10 the pairing pass moved into the tab door (a watcher in disguise) → the
  stale-number leg dies, one spawn per file open forever; C11 the project switch
  without the empty pairing rebuild → a pair table answering paths from a tree the
  window no longer owns; **C12 FIRST RUN VACUOUS AND NAMED** — the grep-as-data
  scan used a word-boundary regex, `int renameHack() const;` sailed through
  GREEN because a boundary never sees a word fused into an identifier — THE PIN
  WAS THEN REPAIRED to IDENTIFIER PIECES (the camelCase/`_` seams), which is the
  only reading that both catches `renameHack` and stays silent over the view's own
  honest vocabulary (`GutterDigits` is "dig-GIT-s", `captureName` is
  "capt-REName", both shouters under a plain substring scan: 9 false hits);
  re-run with teeth, plus C12b (`repoRootFor`, piece "repo") and C15 (`int
  git() const; int untracked() const;`) — both FAIL the pin naming the header;
  C13 the diff layer `#include`d by a SECOND app TU → the consumer-count leg names
  both files; C14 the refusal removed from the tab's truth line → the
  `rename-ambiguous` and `rename-dissimilar` files collapse into ONE untracked
  sentence (which is also how the truth-line pin gets teeth WITHOUT quoting
  prose: two files, same base face, different pairing answer, different line).
- **THE FIXTURE DEFECTS THE DRILLS CAUGHT, recorded because the next car's
  fixture inherits the lesson** (each pinned NOTHING-ELES before it was fixed):
  F1 `QByteArray::replace` MUTATES — the first `i6Lines` helper returned 40 copies
  of the SAME line, and a diff over duplicated lines is a tie-break lottery; the
  failing pin named "insert vs modify" and the LAYER was innocent, the FIXTURE
  was not; F2 `QByteArray("A\0B\0C\n")` from a char* is strlen-truncated — the
  HEAD-side binary fixture committed TEXT and pinned nothing, the size form
  `QByteArray("A\0B\0C\0D\n", 9)` is used now; F3 an uncommitted
  `.qmn/tasks.json` inside a scratch git repo is itself an added CANDIDATE row —
  the config is written AND COMMITTED; F4 a line-0 edit is a tie-break, not the
  user's story (no anchor above it, the layer may answer insert+delete for the
  same Σ) — kind pins live at INTERIOR edits; F5 an UNOPENED path answers the
  ABSENT reading `no-blob` at the base door (car I5's law) — an `untracked` pin
  must open the tab first; F6 the `rename-unseen` face above. And a real
  one-line app defect the live report caught BEFORE any test: a backslash-`%%` in
  the dissimilar sentence — GCC swallowed it as an unknown escape and the face
  printed "70%%"; the sentence names the constant now ("ниже 700‰").
- **THE INCIDENT THIS CAR OWNS, and the law that came out of it:** a scripted
  region edit on `tests/tst_ide.cpp` COPIED ~65 000 characters of the file (a
  python `index()` pair evaluated in the wrong order), which the compiler shouted
  about as a wall of "cannot be overloaded" errors — and the control script's own
  C8/C9/C10 anchors matched the COPIED region, so a control that appeared to
  target the tab door actually hit the re-arm loop. The repair was deleting the
  copied region and was PROVEN with a diff against HEAD: 842 added lines, ZERO
  deleted. The law: any scripted text surgery on a file that carries the car's
  uncommitted work is followed by a diff-vs-HEAD add/delete count — and never by
  a checkout.
- **THE GEOMETRY/VIEW LAW HELD AS DATA, not as a promise:** slot
  `i6ViewHeadersCarryNoVcsWordAndOneAppTuConsumesTheDiffLayer` scans every public
  view header's LINES OF CODE (comments excluded — the view's headers STATE the
  law out loud on purpose) for VCS pieces in identifier names, and asserts ZERO
  `#include "diff/` lines; then it runs the SAME scan over `src/app/GitFace.hpp`
  as an INLINE CONTROL — the zero over the view headers means nothing if the scan
  sees nothing anywhere. `qmn_ide_app` now links `qmn_diff` PRIVATE (the I1
  `qmn::search` precedent: the app IS the consumer); the view's link stays
  PRIVATE-in-build-tree with ZERO diff types in its public headers, and the tree
  chrome (`GitStatusDelegate`, `gitTreeColorFor`) was NOT touched — the `RM` row
  answers car I5's `modified` face exactly as before, pinned at the tab slot.
  NO new view API, NO new chord, NO new ctest entry, no tree-face change.
- **THE FAR SIDE AND THE COUNTS:** tst_ide grew 59 → 70 lines (9 `i6…` slots: the
  git-named arm with ZERO arithmetic + the user-mark table byte-pinned (ONE modify
  block at lines 3–4, ONE insert at 12), the worktree pair as the CROSS-WITNESS
  (the app's Σ and the view's marks over the same pair, plus the threshold's
  both-sides refusal), ambiguity both directions, the caps seen-vs-kept in BOTH
  directions, the coarse pair never a verdict, the disk/HEAD binary + oversize
  legs refusing BEFORE any compute, the trigger law with the stale-number leg and
  the tab door as a non-trigger, and the project-switch retirement); `tests/
  CMakeLists.txt` hands the test `QMN_TEST_SRC_DIR` for the grep-as-data leg.
  **ctest STAYS TEN entries at 10/10** (the pairing adds no binary — last full
  run 134.63 s, wall-clock, never a budget). The live ritual over THIS repo and
  six scratch repos ran green on the final tree (logs above), and the cost curve
  re-ran green. **Catch #3 STILL OPEN** — the wheel's link home for the library is
  J3, and the car's close is where a catch records CLOSED. **J3 IS THE OPEN
  MACHINE**: probe-first codegen+import (catch #5 is REAL since 1.19.0 and the
  probe is its FIRST leg), the three codegen copies, the eight bound types (two
  owner classes + six nested records), the shim gets NOTHING (qtmonaco has no diff
  arithmetic — an invented `Monaco.diff_lines` would be a fake parity hook), and
  the pydemo question answered at the opening.

**RISKS:** Shiboken's binding of STATIC-ONLY, non-QObject classes is untested
territory for this project — J3's probe-first order exists for that risk; the
wheel-link shape (catch #5) can fail at import rather than at build, which is the
1.7.0 class of failure and why the probe is a LEG, not a hope; a rename PAIR that
is WRONG arms a wrong base — the marks would be a story about another file, the
exact invention this gate refuses, hence the ambiguity refusal + the threshold
being a NAMED constant with a mutation control, never a tuned number; and the
layering trap: the promotion tempts an app-side `#include` of the diff layer INTO
the view's headers — the view's link stays PRIVATE-in-build-tree, its public
headers keep ZERO diff types, and "the view may talk to git" (I5) stays a
violation.

**J3 OPENED 2026-11-29 — read before any code, and its OPENING AUDIT came back with
a FINDING, not a fix: the hole catch #5 predicted has NO FACE on the shipping
artifact.**

- **THE WITNESS, from the wheel itself (the artifact, not a theory).** The
  `dist/repaired/` 1.19.0 wheel's `_qmn.abi3.so` carries **ZERO undefined
  `qmn::diff` symbols**, and all three of the layer's shipped entry points are
  DEFINED *inside* the extension: `nm -DC` reads `T qmn::diff::LineDiff::compute
  (QList<QString> const&, QList<QString> const&, int)`,
  `T qmn::diff::WordDiff::compute(QString const&, QString const&, int)` and
  `T qmn::diff::WordDiff::tokenize(QString const&)` — the G3 static-absorption
  posture (the shelf rides INTO the one `.so`), already true at 1.19.0. And that
  same 1.19.0 wheel's smoke ran the I5 legs GREEN, `refreshBaseChanges()` among
  them — a door whose every recompute goes through `LineDiff::compute` — which an
  import with an unresolved symbol could never have done.
- **THE MECHANISM, now read out of the build system rather than assumed:** CMake
  exports a STATIC library's PRIVATE dependencies as `$<LINK_ONLY:…>` in its
  INTERFACE_LINK_LIBRARIES, and that propagates TRANSITIVELY to an in-project
  consumer. Two local witnesses: `tst_codeeditor` links ONLY `qmn_view Qt6::Test`
  and `tst_glue` links ONLY `qmn_glue Qt6::Test`, yet `build/build.ninja` puts
  `src/diff/libqmn_diff.a` on BOTH link lines; and machine J1's control C5 (retired
  as VACUOUS and NAMED) showed the same fact from the installed side — deleting
  `qmn_view`'s `$<INSTALL_INTERFACE:qmn::diff>` line left the installed package
  UNCHANGED. The `_qmn` extension is an IN-PROJECT target (`pyproject.toml` compiles
  the project from source, then `_qmn` links `qmn_glue` PRIVATE), so it never
  consumes the exported package: **catch #5's sentence — "CMake drops a PRIVATE
  archive from a STATIC export ⇒ undefined symbol at WHEEL IMPORT" — is true of a
  C++ CONSUMER of the package and UNREACHABLE for the wheel**, because the dropping
  happens in a package file the wheel build never reads. The diff layer has ridden
  `qmn_view`'s PRIVATE list since M10, so EVERY wheel this project ever shipped
  already absorbed it.
- **WHAT THAT DOES AND DOES NOT CHANGE.** It does NOT retire the probe — a probe is
  how a prediction gets paid for, and J3's import leg now runs with EIGHT new bound
  types whose wrappers CALL those entry points FROM PYTHON (a stronger witness than
  the 1.19.0 wheel, where the only diff callers were C++ inside the view). It does
  NOT add a link entry either: a line whose necessity this audit disproved would be
  J1's C5 wearing a fix, and the close record names which controls gave each claim
  teeth. Catch #5 records CLOSED at the CAR's close carrying THIS evidence plus the
  J3 import leg, and the ledger keeps the shape of the finding: an opening audit that
  predicts a LINK hole must read the ARTIFACT and the PROPAGATION mechanism, not
  only the export line.
- **THE CROSSING'S SHAPE, read off the shipped layer before any typesystem line:**
  `LineDiff`/`WordDiff` are plain non-QObject classes with STATIC-ONLY doors
  (`compute`, `tokenize`) and SIX nested plain records (`Hunk`, `Row`, `Result`,
  `Token`, `Span`, `Result`) whose members are ints, bools and `QVector`s of those
  records — shapes the binding already carries (`TextPosition` proves a non-QObject
  owner class wraps; the nine nested records + I5's `BaseChange` prove nested
  value-types and `QVector<record>` ↔ `list`). THE genuinely NEW face is a bound
  owner class with NO user-declared constructor at all: C++'s implicit default ctor
  will surface as a Python no-op, and whether to REMOVE it is decided off the
  codegen log at the wheel leg, not guessed now. THE SHIM GETS NOTHING (the
  opening's decision (b)), pinned as the honest-absence PAIR both ways.
- **THE OWNER ANSWERED J3'S PYDEMO QUESTION AT THE OPENING (2026-11-29): YES,
  `pydemo` GROWS THE HUNK LEG.** The crossing's consumer-ask gets a FACE, per the I5
  lesson that a crossing with a real consumer is a crossing with a face: the demo
  grows a small door that reads TWO FILES and walks the layer's hunks IN PYTHON —
  `LineDiff.compute(a, b).hunks` as records, the `D = Σ(originalCount +
  modifiedCount)` identity RECOMPUTED in Python as an INDEPENDENT witness to the one
  J1 pinned from the installed C++ headers and the one the app's ratio math spends,
  and the `WordDiff` spans for one changed pair of lines. It rides pydemo's existing
  headless close smoke (the fourth literal + the `uv run` ritual already belong to
  every wheel-shipping close), and it is a LIVE demo face, never a ctest entry — the
  same posture as `--git-report` and `tools/probe_dap.sh`.

**J3 CLOSED 2026-11-29 — the crossing is real because PYTHON asks the layer and gets
an answer, and the machine's most valuable output is a FACE ABOUT THE ENGINE that no
C++ test had pinned before.**

- **THE PROBE RAN FIRST, AND ALL THREE COPIES GREW (the first car since G3 to touch
  the third copy, exactly as the opening said).** `bindings/typesystem_qmn.xml` gained
  a `<namespace-type name="diff">` with the two owner classes as value-types and their
  six nested records; `bindings/CMakeLists.txt` grew the two `HEADERS` entries
  (`src/diff/LineDiff.hpp`, `src/diff/WordDiff.hpp`) and NINE predicted `_generated`
  TU names (`qmn_diff_wrapper` + `qmn_diff_linediff_{,_hunk,_row,_result}_wrapper` +
  `qmn_diff_worddiff_{,_token,_span,_result}_wrapper`); and `build_in_container.sh
  --codegen`'s hand-reproduced CLI grew the same two headers. **THE PREDICTIONS WERE
  MADE FROM THE PATTERN AND CONFIRMED AGAINST THE GENERATOR'S OWN FILE LIST BEFORE
  ANYTHING COMPILED** — the 1.6.1/1.7.0 ritual. What the run printed
  (`/tmp/opencode/codegen-1.20.0-j3.log`, exit 0): the generated set moves **44 → 62**,
  the delta is **EXACTLY 18 new files = the 9 predicted `.cpp`/`.h` pairs**, and ZERO
  files went away; the summary line is unchanged (`Done, (qmn) … 3 warnings (49 known
  issues)`); and **the rejected-FUNCTION set is BYTE-IDENTICAL to the archived 1.19.0
  set (1825 lines each, `comm` empty in both directions) with ZERO `qmn::diff` lines in
  it** — read BOTH ways, that is the audit saying every door the layer ships CROSSED,
  not that the log is blind (control C18 below gives that reading its teeth).
- **CATCH #5 ANSWERED FROM THE ARTIFACT, AND NO LINK LINE WAS ADDED.** The 1.20.0
  wheel's `_qmn.abi3.so` still carries **ZERO undefined `qmn::diff` symbols** and now
  also **TEN defined `init_qmn_diff*` symbols** (`nm -DC`: the eight type
  initialisers — `LineDiff`, `LineDiff_Hunk/_Row/_Result`, `WordDiff`,
  `WordDiff_Token/_Span/_Result` — plus the two `…StaticFields` helpers). The import
  resolves FROM PYTHON and the wrappers CALL the layer's entry points: the smoke
  COMPUTES hunks through them, which is a stronger witness than the 1.19.0 wheel,
  where the only diff callers were C++ inside the view. So the opening audit's finding
  STANDS as the close record: **a line this audit disproved would be J1's C5 wearing a
  fix.** Catch #5 records CLOSED at the car's close carrying both halves — the
  `$<LINK_ONLY:…>` propagation witnesses (`build.ninja` puts `src/diff/libqmn_diff.a`
  on the `tst_codeeditor` and `tst_glue` link lines although those targets name only
  `qmn_view`/`qmn_glue`) and this import leg.
- **THE WHEEL CAUGHT A REAL HOLE IN THE LAYER, AND THE LAYER PAID FOR IT: the six
  nested records had NO `operator==`.** Every OTHER bound record in this binding
  crosses with `operator==` and Shiboken turns it into `__eq__` (the I5 `BaseChange`
  smoke pin reads it that way); these six had none, so **a Python comparison of two
  NON-EMPTY hunk lists fell back to identity — any such pin was VACUOUS and the wheel's
  own smoke was the thing that proved it** (`assert h1 == h2` failed on the first
  wheel run). The operators are additive and touch NO arithmetic, and they land under
  the clause the car's opening allowed for this layer: a new face only when a CONSUMER
  OF THIS CAR asks — the wheel leg asked. All six records now carry
  `bool operator==(…) const = default` (the same shape the view's nine records use),
  and the operators get a C++ witness so the wheel's `__eq__` pins have a library-face
  leg under them: `tst_diff::boundRecordFacesCarryValueEquality` pins five
  single-field flips per record kind (a defaulted compare that skipped a field would
  fail here, not at import), the -1 blank cells of `Row` as ORDINARY members, and
  record-of-records equality (`Result` compares its `QVector` members — which is what
  makes a Python list comparison mean anything). Control **C19**: remove
  `WordDiff::Result`'s operator → the test COMPILES NO MORE
  (`no match for 'operator=='` + `operator!=`, named at the two lines), TEETH, reverted
  by a TARGETED PATCH and rebuilt green. **A defaulted record is not a zeroed one, in
  either language:** `LineDiff.Row().originalLine == -1` from Python and
  `blank.originalLine == -1` in C++.
- **THE FACE THE WHEEL FOUND ABOUT THE BUDGET FLAG — a REFINEMENT of machine J1's
  sentence, paid for by a probe rather than by a hope.** J1 pinned "an exhausted result
  does not lie about COST" from ONE fixture (the `k1 m1 m2 k2` pair: budget 0 and the
  AUTO compute answer the same Σ=4). J3's Python legs probed FURTHER and J1's sentence
  is HALF the face, so both halves are now pinned at the library in
  `tst_diff::exhaustedFlagIsAboutTheSearchNotTheShape`:
  **(1) the flag is a claim about the SEARCH, not about the ANSWER** — that same pair at
  budget 3 answers THE SAME hunks AND THE SAME rows and the same Σ=4, and only
  `budgetExhausted` moves; "exhausted" therefore never means "the shape came out
  coarse", it means "no minimality guarantee". **(2) ONCE THE FLAG IS SET, Σ IS AN
  UPPER BOUND AND IT CAN OVERSTATE** — for a pair whose true script is TWO separate
  single-line edits, the fallback answers ONE merged block `[1+3/1+3]` whose Σ (6) is
  BIGGER than the true distance (4). J1's leg stands (its fixture really does agree on
  Σ); what changed is that no consumer may infer minimality — or a matching cost — from
  the number alone. **This is exactly the law J2 shipped without knowing it:** the IDE's
  rename arithmetic refuses a coarse pair BY NAME (`rename-coarse`, pinned in `tst_ide`)
  instead of feeding Σ to the similarity ratio, so nothing in this project divides by a
  Σ the flag should have disqualified. The budget BOUNDARY legs ride the same probe
  (the `k1…k2` pair: 3 exhausted / 4 clean; an 8-line disjoint pair: 15 exhausted / 16
  clean, pinned from Python) — pinned as FACES through the door, never as the layer's
  constant (next bullet).
- **`kAutoEditBudget` DOES NOT CROSS, and the ABSENCE is pinned rather than assumed
  present.** `dir()` on the INSTALLED wheel reads `qmn.LineDiff` →
  `['Hunk', 'Result', 'Row', 'compute']` and `qmn.WordDiff` →
  `['Result', 'Span', 'Token', 'compute', 'tokenize']`: a `static constexpr` member
  surfaces as NO Python attribute, on either class. That is the honest face — a limit
  is C++'s cost policy, and the Python caller commands the budget through the DOOR —
  `kBaseDebounceMs` kept PRIVATE in the view is the same law, and `RenameMap::
  autoEditBudget()` is the C++ read-back the app already uses. The smoke asserts the
  absence BY NAME on both classes so a future Shiboken that starts exposing constants
  shouts instead of quietly changing the story.
- **THE PINS THAT ALMOST WEREN'T — three of my own, all caught by running, and the law
  that came out.** (a) I first pinned that the budget-0 fallback answers a COARSER shape
  than the exact compute; the real layer answered with the SAME single hunk, and the
  wheel run FAILED on my assumption. (b) I then pinned that a budget EQUAL to the true
  distance (3 for a D of 4) is enough; my own C++ probe table said 3 is exhausted, and
  the second wheel run failed on THAT. (c) A guard I wrote to keep (a) honest
  (`tight.hunks != a.hunks or …`) was vacuous in the other direction. The fix is
  structural: **read the layer BEFORE pinning it** — `/tmp/opencode/probe_budget.cpp`
  and `probe_word.cpp` printed the answers, then `/tmp/opencode/probe_pins.cpp` mirrored
  EVERY expectation of the wheel block as C++ asserts against the built archive
  ("PIN PROBE: all expectations hold") — and only then did the wheel run get spent.
  The law for the next wheel car: **a wheel pin gets mirrored at the library face
  FIRST, then paid for by the wheel run.**
- **THE THREE WHEEL CONTROLS, ALL WITH TEETH, on COPIES against the REPAIRED wheel,
  cwd=/tmp, the repo off `sys.path` (`/tmp/opencode/i6-j3-wheel-controls.md`):**
  **W1** flip one expected hunk boundary (`(1,1,1,0)` → `(1,1,2,0)`) → exit 1 and the
  AssertionError PRINTED the real table `[(1, 1, 1, 0)]`; **W2** INJECT
  `qmn.Monaco.diff_lines = …` on the SHIM → the honest-absence loop shouted
  `diff_lines`; **W3** TYPO a raw door (`tokenize` → `tokenizeX`) in the raw-presence
  loop → it shouted `tokenizeX`. Each control is followed in the same log by the
  UNMUTATED copy going GREEN (exit 0), and the log opens with the BASELINE both runners
  green — so the failures are the mutations, not the machine.
- **TWO CONTROL-HARNESS FAILURES, RECORDED BECAUSE THEY ARE THE CLASS OF NOTHING THIS
  CAR REFUSES.** The first harness (bash, `/tmp/opencode/j3_wheel_controls.sh`) died on
  SHELL QUOTING — `syntax error near unexpected token (` — and produced NO verdicts.
  Its replacement (`/tmp/opencode/j3_controls.py`'s wheel section) ran but the injector
  never matched (`AssertionError: ('anchor', 0)` inside the container), the run
  CONTINUED WITH AN UNMUTATED COPY, and the harness reported **W2/W3 as VACUOUS — a
  verdict about its own quoting, not about the pins** — while its "clean baseline" died
  at exit 2 on a missing scratch dir, so that green witness never existed either.
  The third harness hands the WHOLE driver to the container over STDIN (no `-c` nesting,
  no quote layers), mutates with plain python heredocs ON COPIES, and makes the
  injector's anchor assertion **FAIL THE LEG LOUDLY** instead of falling through. All
  three controls then had teeth. The law: **a mutation harness must fail its mutation,
  never report through it.**
- **THE CODEGEN AUDIT READ BOTH WAYS, with two controls (C17, C18) that REPRODUCE THE
  DRIFT SHAPES the three-copies law exists to catch:** **C17** removes the typesystem
  entry `<value-type name="Row"/>` → the generator's file list drops **EXACTLY**
  `qmn_diff_linediff_row_wrapper.cpp` + `.h` (62 → 60) while `bindings/CMakeLists.txt`
  STILL lists that TU — the 1.7.0 drift shape (typesystem no, TU list yes), which
  configures CLEANLY and silently compiles nothing for the type; **C18** injects a door
  the generator CANNOT translate (`probeUnwrappable(std::function<void(int)>)`, include
  added so it really parses) → the rejected log grows by EXACTLY ONE line naming the
  door (1825 → 1826) and the generated list is UNCHANGED (the door drops, the types
  stay). C18 is the control that makes "ZERO `qmn::diff` lines in the rejected log
  means everything CROSSED" a claim with teeth: without it, an empty log could mean
  the log is blind. Both reverts are TARGETED PATCHES with the injected text's hit-count
  asserted, and the unmutated re-run restored the baseline EXACTLY (62 files,
  1825 rejected lines, both sets equal). **THE C18 RESIDUE LESSON:** the first attempt's
  revert tripped on a unicode em-dash inside my OWN comment text and the injected door
  stayed in `src/diff/LineDiff.hpp` — a harness that mutates and does not revert is
  worse than no harness — so the residue was removed by a targeted patch and its
  absence verified by grepping the tree for `probeUnwrappable` (zero hits) before any
  further claim.
- **THE SHIM: the OWNER CLASSES are mirrored, the records are NOT (the I5 shape).**
  `qmn/__init__.py` exports `LineDiff` and `WordDiff`; `__all__` is now TEN names; the
  six nested records arrive as ATTRIBUTES of the classes, never as separate shim names,
  and the smoke pins `_qmn.qmn.diff.LineDiff is qmn.LineDiff` and
  `_qmn.qmn.diff.WordDiff is qmn.WordDiff` — BOTH directions, which is the audit that
  tells a shim alias from a real bound type. `qmn.Monaco` **GETS NOTHING** (the
  opening's decision (b), because qtmonaco's audited face carries no diff arithmetic at
  all — its `open_diffs` is the two-column VIEW mode and was never an answer to "give me
  hunks"), pinned as the honest-absence PAIR in `parity_monaco.py`: EIGHT invented
  snake_case names (`diff_lines`, `diff_words`, `compute_diff`, `diff_hunks`,
  `line_diff`, `word_diff`, `tokenize`, `set_diff`) absent from BOTH the instance and
  the class, SEVEN names absent from the module root (`LineDiffResult`, `Hunk`, `Row`,
  `Token`, `Span`, `diff_lines`, `diff_words`), and the raw presence loops — four names
  on `qmn.LineDiff`, five on `qmn.WordDiff` — all asserted, plus the negative half
  (`qmn.LineDiff` has no `diff_lines`, `qmn.WordDiff` has no `diff_words`). Control W2
  above is that loop's teeth; W3 is the presence loop's.
- **THE PYDEMO HUNK LEG, the owner's answer, RUNS on the shipped wheel
  (`/tmp/opencode/pydemo-i6-1.20.0.log`):** `main.py --diff-hunks A B`, handled BEFORE
  any `QApplication` because the door touches no widget — that is the whole consumer-ask
  the crossing exists for. It walks `result.hunks` as records, recomputes
  **D = Σ(originalCount + modifiedCount) IN PYTHON** (the THIRD independent witness:
  J1's from the installed C++ headers, the app's ratio math, and here a Python
  re-derivation from the returned records), counts the alignment rows and their -1 blank
  cells, feeds the FIRST modify-hunk's line pair to `WordDiff` (and prints the honest
  absence when the pair has none), and shows `tokenize` tiling the first line. Exit
  codes ride the I4 task-runner law: **0 = the walk RAN** (a zero-hunk pair prints
  "изменений нет (истина, а не отказ)" and is the TRUTH, not a failure — the
  `--git-report` posture), **1 = the ask was impossible** (a file unreadable). Its one
  cap (20 hunk rows) is a named constant with the excess COUNTED AND SHOWN — the I4/I5
  skip law's face in its fourth home. Over a hand-made 4-vs-5-line pair it printed
  `hunks 2 · Σ=3`, `[1+1/1+1]` + `[4+0/4+1]`, 5 rows with one blank, words
  `changedTokens=2` + inserted `[5;14)`, tokenize 1 token covering 5 of 5 units —
  **and every printed number was cross-checked against the same pair computed through
  the C++ library (`/tmp/opencode/probe_pydemo.cpp`), not just displayed.** pydemo's
  headless GUI smoke is still green (exit 0), and the door is NEVER a ctest entry.
- **THE DEFAULT-CTOR FACE THE OPENING LEFT OPEN, closed off the generated layer rather
  than by a guess:** the diff classes' implicit default ctors are NOT removed — the
  wheel does not hide what C++ hands out (a public implicit default ctor is part of the
  class), and the instance carries NOTHING, so the smoke pins the trivial fact
  (`isinstance(qmn.LineDiff(), qmn.LineDiff)` and the same for `Result`/`Token`)
  instead of inventing a refusal. A `remove="all"` on a ctor this project never
  declared would be the binding hiding the library — different from the honest-absence
  decisions the view's editor-owned ctors made, where a garbage-collected owner would
  decide car D's lifetime contract badly.
- **WHAT DID NOT CHANGE:** the VIEW never sees a diff type (the crossing adds NO view
  API, NO geometry, NO VCS concept — the Python consumer gets hunks WITHOUT a widget,
  which is the whole ask); ctest STAYS TEN entries (the crossing adds no binary —
  `tst_diff` was already an entry, and it grew **25 → 27 slots**, i.e. 27 → 29 in the
  binary's `Totals:` line, the reading J1's record used:
  `boundRecordFacesCarryValueEquality` + `exhaustedFlagIsAboutTheSearchNotTheShape`);
  NO new chord, NO new app surface, and `qmnGlueConfigVersion` still reads 1.2.0 — this
  car's surface is a LIBRARY crossing, not shelf surface. **THE VERSION-LITERAL
  DEVIATION, recorded at the site:** the two package literals (and pydemo's fourth)
  moved 1.19.0 → 1.20.0 AT J3 rather than at the car's close, because the crossing needs
  a WHEEL to probe and a wheel whose version never ships is the artifact ambiguity the
  1.8.0/1.9.0 drift records were made of; both literals still moved TOGETHER, which is
  the law the 1.9.0 audit actually pinned.

**CAR I6 CLOSED 2026-11-29 at 1.20.0 — the ordered train I0…I6 is complete as
ordered, and BOTH remaining ledger catches record CLOSED carrying their evidence.**

- **THE THREE MACHINES, all landed, each with its own record above**: J1 (the promotion
  into the installed artifact + the external consumer TU), J2 (the rename arithmetic as
  app code, `src/app/RenameMap`, threshold 0.70 in integer permille, every refusal
  wearing a `rename-` name), J3 (the wheel's biggest crossing + the pydemo hunk face).
  No machine needed a fourth, and no machine grew a ctest entry.
- **LEDGER CATCH #3 CLOSED (opened at car I5's opening).** The promotion's evidence at
  the close: the installed `qmnTargets` carries **ZERO `internal_diff` hits** (the
  archived 1.19.0 prefix is the BEFORE witness with 5), `LineDiff.hpp` + `WordDiff.hpp`
  install src-relative while `MyersCore.hpp` stays the uninstalled internal kernel with
  the reason written at the install site, and `examples/consumer` runs THREE smoke TUs
  against a fresh `cmake --install` of this tree — `qmn-consumer-diff-smoke` links
  `qmn::diff` and NOTHING ELSE and prints
  `D=1 pure insert, D=1 reversed pair, 4 coarse edits pinned honest, 2 token edits for
  one changed word, no kernel header` (exit 0). What closed the catch was never the
  CMake line: it is a project OUTSIDE the repository asking the layer and getting an
  answer, twice over — once in C++ (the consumer) and once in Python (the wheel).
- **LEDGER CATCH #5 CLOSED (opened at car I6's opening, by its own audit).** The
  predicted link hole has NO FACE on the artifact: `nm -DC` on the shipped 1.19.0 and
  1.20.0 `_qmn.abi3.so` reads ZERO undefined `qmn::diff` symbols (the entry points are
  DEFINED inside — G3 static absorption, true of every wheel this project shipped,
  because CMake propagates a STATIC library's PRIVATE deps as `$<LINK_ONLY:…>`
  transitively to an IN-PROJECT consumer, and the wheel builds in-project), and 1.20.0
  adds TEN defined `init_qmn_diff*` symbols whose wrappers call those entry points FROM
  PYTHON and ANSWER. **NO link entry was added** — a line the audit disproved would be
  J1's C5 wearing a fix. The ledger keeps the SHAPE of the finding: an opening audit
  that predicts a LINK hole must read the ARTIFACT and the PROPAGATION MECHANISM, not
  only the export line. **Catches #1 (`setSelection`), #2 (`startList`/`fileListed`),
  #4 (`baseMarksPending`) were closed in their own cars, so NO ledger entry is open at
  this close.**
- **THE CLOSE RITUAL, run and measured (wall-clock, never a budget):** the two package
  literals + pydemo's fourth at 1.20.0; the wheel rebuilt through
  `./bindings/build_in_container.sh --wheel` to
  `dist/repaired/qmn_native-1.20.0-cp310-abi3-manylinux_2_34_x86_64.whl`; smoke and
  parity green against the REPAIRED wheel with the repo off `sys.path` and cwd=/tmp
  (`/tmp/opencode/wheel-1.20.0-j3-r3.log`, and the copies-only witness
  `/tmp/opencode/wheel-smoke-parity-i6-1.20.0.log`, which also reads the shim's
  `__all__` (TEN names), the raw module paths, and one `compute` off the INSTALLED
  artifact); the `--codegen` audit vs the archived 1.19.0 sets (rejected set
  byte-identical at 1825, generated set 44 → 62 by EXACTLY the nine predicted pairs);
  the packaging smoke with its diff leg (`cmake --install` →
  `/tmp/opencode/prefix-j3`, three consumer TUs configure + build + run, all exit 0);
  **ctest TEN entries at 10/10** — the code-tree run 134.43 s
  (`/tmp/opencode/i6-close-ctest.log`), then 135.15 s and 138.14 s on runs taken
  while the close's doc edits were landing (`/tmp/opencode/i6-close-ctest-final.log`,
  `/tmp/opencode/i6-close-ctest-docs.log`); the only edits after those runs are
  markdown, which no ctest binary reads. The wall-clock is the run class, never a
  pinned number; and the pydemo close smoke on the
  1.20.0 wheel (`/tmp/opencode/pydemo-i6-1.20.0.log`: the GUI headless run exit 0 AND the
  `--diff-hunks` door's three faces — pair-with-hunks exit 0, identical pair exit 0
  with the zero-hunk truth printed, unreadable file exit 1).
- **THE LIVE RITUAL, re-run at the close's OWN tree** (`/tmp/opencode/i6-close-gitreport.log`,
  exit 0): over this repository the report read 28 status entries, armed 12 files
  (its own 12-file cap counted and shown), and its rename section printed
  **пар 0 · сравнено пар 0 · кандидатов: удалённых 0, новых 1** with the car's one
  untracked scratch file — `pydemo/diff_live.py`, a probe written while building the
  pydemo door, deliberately NEVER committed and since DELETED — refusing as
  `rename-no-candidate`: the honest answer this car shipped at J2, unchanged here, and
  the tracked-modified files still answer `rename-unseen` (the pairing never
  considered them, and the face says so). **Re-run once that probe was deleted and J3
  was committed** (`/tmp/opencode/i6-close-gitreport-clean.log`, exit 0): 16 status
  entries (4 modified docs + 12 ignored), 5 files armed, **кандидатов: удалённых 0,
  новых 0** — the same truth one row smaller, no candidate at all; and the CHANGELOG
  entry is visible to the gutter as `insert буфер:5+255`, with the report's own
  8-rows-per-file cap counting and showing the five rows it hid.
- **WHAT THIS CAR DID NOT DO, stated as data:** NO new view API (the I5 `setBaseText`
  trio and `setSelection` carried everything), NO new chord, NO new ctest entry, NO
  shim `Monaco` name, NO tree-face change (J2), NO glue surface and NO shelf bump
  (`qmnGlueConfigVersion` still 1.2.0 — the codegen log, not intent, decides the class,
  and this car's surface is a library crossing), NO watcher and NO polling, blame STILL
  OUT by owner exclusion (the record says only that the exported diff layer is what a
  future blame train would stand on), and the view stays VCS-BLIND with ZERO `diff/`
  includes in its public headers (control C13's pin with teeth).
- **THE GATE 4 QUESTION IS NOW THE OWNER'S, ASKED AT THE CLOSE (2026-11-29):** the
  ordered train I0…I6 is COMPLETE as ordered, the ledger has no open entry, and the
  gate's stated deliverables — the API-hole ledger with five catches found/closed, the
  headless seams it earned (`src/search/`, `src/fuzzy/`, and now the promoted
  `qmn::diff`), and the IDE that dogfoods only the exported surface — all stand. So the
  question is the same one the I5 close asked, one car later: **does GATE 4 close, or
  does it grow a car I7?** No car is open until the owner answers.

- **THE OWNER ANSWERED THE SAME DAY (2026-11-29): GATE 4 CLOSES — NO CAR I7.** The tag
  is `v1.20.0` and the push is authorized. The answer changed nothing about the
  numbers above: the close ritual had already been run and re-run at this tree
  (ctest 10/10 four times across the close — 134.43 s at the code close, 135.15 s and
  138.14 s while the close's docs were landing, 139.23 s at the committed I6-close
  tree; wall-clock, never a budget).

**GATE 4 CLOSED 2026-11-29 at tag `v1.20.0` — the owner ANSWERED the question the I6
close asked: the gate CLOSES, no car I7 is opened, and the ordered train I0…I6 is the
gate's whole shape. The tag and the push are the owner's act; this record says only
what the runs said.**

WHAT THE GATE DELIVERED, read off its own seven cars in six versions:
- **THE LEDGER, and it paid five fares, all of them closed and all of them written
  down BEFORE a workaround.** #1 `CodeEditor::setSelection` — no public programmatic
  selection door; found by a real reveal ask, closed the SAME car additively, the
  a11y-channel workaround NOT taken. #2 `SearchSession::startList` + the `fileListed`
  signal — no file-pool enumeration face for quick-open; the impossible-query trick
  NOT taken, the engine grew the LIST face (contents never read). #3 the diff layer
  being internal, link-only, `LineDiff.hpp` uninstalled — answered AT the level the
  hole was named at, because a promotion is a gate decision and the gate made it (car
  I6 machine J1). #4 `CodeEditor::baseMarksPending()` — found by a TEST's need: a
  debounce is waited on through its OWN face, never through a magic 250 ms. #5 the
  wheel's missing LINK HOME for the diff library — found by the car's OWN opening
  audit and closed CARRYING THE `nm`/IMPORT WITNESSES, because the predicted hole has
  no face on the artifact. Three closed in the car that found them; the two the gate
  had to think about closed at the last car.
- **THE HEADLESS SEAMS the dogfood earned — three library faces, each born from an app
  ask, never promoted on a theory.** `src/search/` (I1: the real export `qmn::search`,
  the paced walk over signals, the naive-reference property pair on a fixed seed);
  `src/fuzzy/` (I2: the score law frozen at the header, pinned by a 40 000-pair fuzz
  against a brute-force full-enumeration reference); `src/diff/` (I6: promoted from
  internal, link-only to the real export `qmn::diff`, its `D = Σ(originalCount +
  modifiedCount)` identity now pinned by an external consumer TU AND recomputed in
  Python by the wheel's own consumer).
- **THE IDE THAT ONLY TOUCHES THE EXPORTED SURFACE**: `qmn-ide-demo` (the
  `qmn_ide_app` static lib + a thin `ide_main.cpp`, driven offscreen by `tst_ide`),
  ONE project door, the one-tab-per-path FOCUS law, then find-in-files, quick-open and
  the palette, LSP depth and the outline, tasks and the problem matcher over a REAL
  read-only editor pane, the git change gutter, and the rename pairing — with its VCS
  face split the honest way: `src/app/GitFace` (QtCore-only, three read-only calls,
  eleven refusal NAMES) plus `src/app/RenameMap` (the only `diff/` includer) handing
  the view TEXT. THE VIEW STAYED VCS-BLIND FOR THE WHOLE GATE: zero diff types in a
  public view header, zero spawns, and the identifier-piece grep is a PIN WITH TEETH,
  not a hope.
- **ctest grew by EXACTLY THREE ENTRIES across the gate — 7 → 10 — and stopped
  there**: `ide` (I0, offscreen), `search` (I1) and `fuzzy` (I2), the last two guiless
  like `textbuffer` and `diff`; every other car rode an existing binary, and the far-side family (`fakeserver`, `dapfake`,
  `faketask`) is support-target turf. `tst_ide` grew 11 → 70 slots, `tst_codeeditor`
  to 305 passed / 0 failed / 2 skipped, `tst_diff` to 27 slots, `tst_search` to 19
  legs, and the suite read 10/10 at every one of the gate's six close rituals. (The count's first reading of this sentence, written from memory, said "exactly twice" and forgot the `ide` entry I0 brought — corrected against `tests/CMakeLists.txt` at `v1.14.0` vs `HEAD`, which is the witness.)
- **THE CULTURE THE GATE FROZE.** The frozen surface widened only additively and the
  gate's three widenings all arrived as LEDGER CATCHES, never as feature
  conveniences; every cap is a class constant a test can NAME with the skip COUNTED
  AND SHOWN (I2's skip law rode into I4's pane, I5's git caps and I6's pair caps);
  wall-clock is a run class, never a budget; every car ran mutation controls and the
  vacuous ones were NAMED, not hidden — car I6 alone ran 28 (26 with teeth, two
  retired, one of them RETIRED BY REPAIRING THE PIN); honest absence is a NAME
  (`rename-unseen`, `DiffMode`, the parity module's absence loops); and the
  three-copies wheel law grew a FOURTH shape while both of its drift shapes are now
  PINNED by controls (C17/C18) instead of remembered.

WHAT THE GATE DECLINED, stated as data so a later train cannot read it as an
oversight: **NO TERMINAL** (owner decision — the runner is one-shot, no shell, no PTY,
no stdin, and a task that wants input has STOP as its answer); **NO BLAME** (owner
exclusion — the record notes only that the exported diff layer is what a future blame
train would stand on); **NO grapheme segmentation** (owner-excluded, its own future
train); NO watcher and NO polling in the git chrome; NO auto-run tasks; NO re-mapping
of a task's coordinates onto a dirty buffer (that question belongs to the syncer's
owner); NO per-producer replace door in the view — the LspHub whole-list `published`
paint evicting `qmn-tasks` rows is a RECORDED COEXISTENCE LIMIT with the door NAMED
BUT NOT TAKEN; NO `requestWorkspaceSymbol` and no symbol quick-open (the seed rode
I3→I6 without a car asking for it); NO staleness guard on code-action rows (the
applier's version guard covers `documentChanges` only); and NO ctest entry for any
live ritual (the clangd probe, the dapfake ritual, the real-g++ matcher legs,
`--tour`, `--git-report`, `pydemo --diff-hunks`).

CARRIED OUT OF THE GATE as seeds the records already name — and **NO CAR IS OPEN**:
symbol quick-open behind `LspHub::requestWorkspaceSymbol`; the per-producer
diagnostics replace (the coexistence limit's door); the grapheme train; a blame train
standing on `qmn::diff`; the GATE 3 deferrals still deferred (S2's showcase mirror,
Py's PyPI half — the container pipeline keeps shipping the manylinux wheel either
way); and the two library faces the wheel deliberately does NOT cross
(`qmn::search`/`qmn::fuzzy` have no Python consumer ask). If a train opens next, its
opening record gets written before its first line of code, as every car here did.

THE VERSION STORY: six versions, 1.15.0 → 1.20.0; the two package literals and
pydemo's fourth moved TOGETHER at every close except car I6 machine J3, where the
crossing needed a wheel whose version actually ships — that deviation is recorded at
both sites. `qmnGlueConfigVersion` rode the whole gate at 1.2.0: the shelf grew ONE
door (I3's `requestDocumentSymbol`, an honest C++-only absence by type) and the semver
call is made by the codegen log, never by intent.

### Gate 4 risks

1. **Scope creep toward 'real VS Code'** — the train's product is the
   library's honesty, not feature parity; anything that would BREAK a
   frozen door stops at the door (the ledger grows; nothing else).
2. **Mid-car promotion surgery** — the second-user temptation attacks
   DURING a car (the results panel, the settings dialog, the tree);
   promotions land only at car boundaries with their own record.
3. **Search perf cliffs** — the walk caps/skips are ENGINE CONTRACT,
   tested; wall-clock is a bench tool + a measured record, never a
   flaky ctest pin (the recorded timing class).
4. **ctest creep** — tst_ide must not quietly become a second
   tst_glue-with-servers; spawn is legal only for CI-built far sides
   (dapfake class), clangd/live adapters stay out.
5. **UI without vision** — every IDE pin is state/numeric (the No-
   vision law); 'looks right' is never a DoD.
6. **Ledger rot** — an entry opened must close in a named car or be
   explicitly carried; a hole found and not written down is worse than
   the hole.

# GATE 5 — the USE train (opened 2026-11-30, owner decision)

**GATE 5 CLOSED 2027-01-01 AT v1.22.0 — OWNER DECISION, answered the day car U2
closed.** The scorecard: U0 CLOSED at 1.21.0; U1 DEFERRED at its own opening
(2026-11-30, zero code); U2 CLOSED at 1.22.0 (U2-1..U2-4, LEDGER catch #6 closed
with it). **U3 (the diff TAB) and U4 (blame) were NOT opened and are demoted to
SEEDS** — what they will stand on is already built and recorded (the exported
`qmn::diff`, the view's diff mode, the `--diff` trio in `qmn-demo`, the
alignment rows); they join the carried seeds (symbol quick-open behind
`LspHub::requestWorkspaceSymbol`, per-producer diagnostics, the S2/Py deferral).
The gate's records above stay WHOLE — read them for what the layers actually do,
not as orders of battle.

**THREE OWNER DECISIONS STAMPED AT THIS CLOSE (2027-01-01, in answer to the
re-plan questions — these GOVERN from here; every older ceremony law quoted in
the gate records below is HISTORY of how closed cars ran, not a rule any more):**

1. **«Закрыть GATE 5 сейчас»** — the gate closes with U3/U4 unopened (above).
2. **«Тотальный минимум» — the close ritual is now: a clean build + a green
   full ctest. That is the gate.** Mutation controls, the RECORD blocks, the
   four-literal bump + wheel rebuild + codegen audit + packaging smoke + the
   live clangd/`--git-report` rituals become TOOLS AT DISCRETION, spent where
   the change touches what they watch (a wheel crossing still needs a wheel; a
   public-surface change still needs eyes on it), never a mandated batch. Close
   records: facts + numbers + traps, a paragraph, not pages. (What the heavy
   ritual historically caught is recorded honestly in the gate records —
   vacuous pins, impostor faces — and the owner read that price before cutting
   it; if a class of defect starts biting again, the tool is still there.)
3. **«Заморозить только wheel-лицо»** — THE FREEZE MOVES FROM THE C++ API TO
   THE WHEEL: what is frozen and additive-only is the WHEEL-BOUND surface (the
   bound types/doors + the `qmn.Monaco` shim — Python consumers hold a
   contract). The C++ `qmn::core`/`qmn::view`/`qmn::diff`/`qmn::glue`/… APIs
   MAY change BREAKING-STYLE, with a MAJOR package bump and the
   `examples/consumer` smokes fixed at the break. The wrappability rules bind
   only doors that GO TO THE WHEEL; a C++-only door is free again — which is
   exactly what un-blocks the grapheme train's new mapping primitives (the
   freeze was strangling it; see the U1 record and the README not-implemented
   record). Version literals: bump on release; the wheel/pydemo pair only when
   a wheel ships.

**GATE 6 IS THE OWNER'S TO NAME** — the direction came out of the owner's three
drift diagnoses (the process heavier than the product; the project drove into
the IDE instead of the widget; the freezes were choking the product): a
WIDGET-focused train. Its opening record (ordered cars + semantics questions to
the owner, in the owner's language) is written BEFORE any code for it, per the
standing law — and per decision 2 it will be short.

**OPENING RECORD, written before the first line of code** (the law every gate
here obeyed; GATE 4's close froze the ledger with NO open entry, and this
opening already earned its first catch — see the LEDGER section — so the rule
"catches are written before any workaround" started paying on day one).

**WHAT THE OWNER NAMED:** the train is **USE**. Four feature asks plus two
fixes, all dogfooded exactly where GATE 4 left the surface — `qmn-ide-demo`
living ONLY on the exported/public doors:

1. a **diff view in a separate tab**, triggered by a user action;
2. **blame as a mode toggle** (per-tab — owner answer);
3. **project settings** overriding app settings, applied to all open editors;
4. a **project session** — open editors + dock layout restored at open;
5. fix: **inlay hints overlay text** (the reported symptom);
6. fix: **no display setting for inlay hints** (off / always / while Ctrl held).

**TWO OWNER EXCLUSIONS LIFTED at this opening** (owner answer, 2026-11-29):
blame — excluded at GATE 4 I5/I6 ("a blame train would stand on the exported
`qmn::diff`"; the export shipped at I6 machine J1, now this train stands on it);
and I6's recorded decline of an app-side two-column diff panel (p.(d)) — the
diff TAB is exactly that panel, now accepted. The grapheme train STAYS excluded
(no answer lifted it); no terminal; ctest stays TEN entries (a car that adds a
support binary adds no ctest entry — the I4/I5/I6 precedent).

**CONSTANTS (never in question, inherited whole from GATE 4):** the frozen
surface widens only additively; every new public door speaks Shiboken-wrappable
plain Qt types; a leg that cannot run prints as a skip, never a pass; ctest is
the far-side oracle where a far side exists (fakeserver/dapfake/faketask class;
clangd and live adapters NEVER in ctest; the GIT SPAWN LAW rides blame whole —
ctest spawns git only over a scratch repo the slot builds, NEVER this repo and
NEVER a user tree); no vision — every face pinned by state/numbers; caps and
thresholds are NAMED class constants a test can name, chosen FROM the opening
measurement (this section carries the measurements), NEVER borrowed; every skip
face COUNTED AND SHOWN; wall-clock is a run class, never a budget; a live ritual
is never a ctest entry; the opening record of each car is written before that
car's first line of code; car boundaries only, never mid-car surgery.

**RECORD PLACEMENT (new gate-level law, decided at this opening):** GATE 1/1.5/2/3
live in `PLAN-archive.md` (moved WHOLE at the 2026-11-30 split, md5 table at the
archive header); GATE 4 is CLOSED and its text is FROZEN — the record of a closed
gate is never edited (the one exception is a WRONG FACT inside a close record —
the ctest-count fix at the GATE 4 close is the precedent — and the fix rides a
commit, never a silent rewrite). New laws ride NEW openings. If PLAN.md outgrows
~500 KB again, the same split move repeats for the oldest closed gate.

## THE LEDGER rule continues (GATE 4's five catches all closed; this gate starts at #6)

The rule is unchanged: when the app living only on the exported surface needs a
door that does not exist, the HOLE is written here before any workaround, and it
closes additively in a car — never by a trick that hides the hole.

- **CATCH #6 (found by the USE opening probes, 2026-11-30): THE IDE HAS NO SAVE
  FACE, AND EVERY TAB OPENS DIRTY.** Measured, not feared: 12/12 real tabs of this
  repository report `isModified() == true` right after `openFile`; the chain is
  `IdeWindow::addEditorTab` → `CodeEditor::setPlainText` → the replace bracket
  closes through `CodeDocument::emitEditTrio`, which sets `modified_ = true` and
  emits `modificationChanged(true)`; `markSaved()` (already PUBLIC on
  `CodeDocument`) is called by NOTHING in `src/app/` (grep empty), and there is no
  save chord, no palette row, no `saveFile` door anywhere in the IDE. Why it
  BLOCKS this train: the diff tab's "unsaved (disk↔view)" face would be TRUE
  forever, and the session's dirty flag is meaningless. Resolution rides **U2**
  (the session car — the car whose face cannot exist without it): call
  `markSaved()` right after the load, add the save door + a palette row (chord:
  an opening question at U2, the mask audit decides). BEFORE the fix, tst_ide
  pins the defect honestly (all-open-dirty as a named face); AFTER, the same slot
  flips to all-open-clean, and the flip is the tripwire.

## Measurements this opening consumes (probe witnesses; the scratch tools live in
`/tmp/opencode/`, are NEVER committed, and the gate's law says these numbers —
not memory, not a borrowed default — pick the caps)

**Inlay (live clangd 23.1.5 through `LspHub`, real repo files; logs
`use-inlay-1/2/3/5.log`):** all hint kinds: 314–1 050 hints, 93% of anchors ON
TEXT, 0% at EOL; the "paint only at whitespace/EOL" policy paints **0 of 1 050
(0.0%)**; gap-left placement: 0 too (mean gap 1.04 cells, mean label 6.8–13.2).
clangd 23.1.5 FACE (measured, load-bearing): NO CLI inlay flags (`--help`: none),
`initializeOptions.InlayHints` via `initializeTemplate` changes NOTHING (the
314-with-same-mix BEFORE witness is logged) — the ONLY kind lever is the project
`.clangd` file (`InlayHints:` block: `Enabled/ParameterNames/DeducedTypes/
Designators/BlockEnd/DefaultArguments/TypeNameLimit`). With the subset config
(`ParameterNames/Designators/DefaultArguments` off): **60 hints, 0 on-text
anchors, 26.3% of ink over code (was 82.5%), policy paints 38 of 60 (63.3%)**;
22 type-trail hints at 1-cell whitespace runs STAY unpainted — the skipped-counter
face prints. Hub laws read back: `kInlayHintRangeLines=2000`,
`kMaxLspInlayHints=500`, `kHintRefreshMs=300`. Ctrl face (log
`probe_ctrl_offscreen.log`): a bare Ctrl press REACHES an ordinary widget's
`keyPressEvent` (`Key_Control` is unclaimed in the view's table); offscreen
`queryKeyboardModifiers()` LIES after release (stale `ControlModifier`) — the view
keeps its OWN counter and resets on focus-out; autoRepeat repeats presses; a bare
Ctrl fires NO window chord; detect by KEY, not by `modifiers()==ControlModifier`.

**Blame (live ritual over this repo, `use-blame-1/2/3.log`; 118 commits, 263 tracked
files):** `git blame --porcelain` 5.4–6.2 ms (119 lines) → 63–70 ms (CodeEditor.cpp
10 951) → 81–88 ms (13 811) → 195–220 ms (530 369; wire 46.8 MB / 1 060 746 lines);
`--line-porcelain` ≈50× worse at scale (11–23 s at 530k; 250 ms at 11k; 328 ms at
13.8k); `-M -C -C` up to 250× (125 s at 530k, and even 1.4 s on a 119-line header —
it searches the tree) → **the blame face NEVER asks `-M -C -C`**; eight files in a
row: 514 ms, 64 ms/file. These curves, not a guess, set U4's caps as named constants.

**Session (`use-session-1/2.log`, real `IdeWindow` offscreen, 12 tabs of this repo):**
`QMainWindow::saveState()` = **184 bytes raw / 248 base64** for the four docks; the
full 12-tab payload (paths+caret+dirty+docks) = **1 446 bytes compact**; one file
write ≈ **13 µs** (300 writes = 3.9 ms) — the argument is tree-noise, not cost.
Churn faces: 26 typed chars = 26 `cursorMoved` + 26 `textChanged`; 100 Left presses
= 100 `cursorMoved`; closing 10 tabs = 1.6 ms. HONEST ABSENCE found: `documentUri()`
is EMPTY on a plain IDE tab (the hub mints a uri only for a claimed language) — the
path home is the tab bar's own `tabData(i)` (the same value `openFile` matches for
the one-tab-per-path law), so the session file stores THAT path.

**Disk face for the diff tab (log `use-cost-1.log`):** working-tree read with the
loader's newline fold: 262 files / 15.9 MiB in 89.9 ms; p50 = 35 µs, p95 = 655 µs,
max = 17.9 ms (3.8 MiB); `setPlainText` over the ten largest 20–1 076 µs;
`LineDiff::compute` on 120k-line pairs 5–10 ms (arithmetic is NOT the cost — the
delivery is, car I6's finding again); the view's arm door on the same pairs 23–32 ms;
`document()->lineText()` ≈0.1–0.2 µs/line. A re-read AT THE ASK is sub-millisecond —
so the "unsaved" face follows I5's trigger discipline: read on demand, NO watcher,
NO polling (the no-watcher decision is NOT silently revisited).

## Train ordering (DECIDED at this opening, owner-confirmed shape; re-order allowed
only at a car boundary, never mid-car)

**U0 → U1 → U2 → U3 → U4**, closing version rhythm per the single/pair-close
precedents (each close bumps the TWO package literals + the wheel half + pydemo's
fourth — the full close ritual GATE 4 froze):

- **U0 — inlay display mode + the paint policy** (the two fixes, one car; bumps
  package to 1.21.0). View: `CodeEditorOptions` grows the 15th knob, an
  `InlayHintsMode{Off,Always,WhileCtrl}` enum + its 15th signal — WHEEL NOTE
  pinned up front — WITH A CORRECTION RECORDED AT U0'S OPENING (a wrong fact in
  a live gate record is the one editable exception, commit-riding): the gate
  opening wrote "`CodeEditorOptions` is NOT bound today" — it IS bound
  (typesystem `<object-type name="CodeEditorOptions">` since Gate 1, its ctor
  `remove="all"`). The crossing therefore costs ONE `<enum-type>` line (the I5
  nested-enum shape: rides the owner's existing TU, no new `_generated` file),
  and the predict-then-confirm ritual still runs against the generator's file
  list — the drift trio is pinned, not feared. Paint POLICY hides
  hints, it NEVER calls `setInlayHints({})` (single-writer/fed-bit law: LspHub
  and DapHub own the door). Anchor policy: paint at EOL or where a whitespace
  run fits the label; everything else is SKIPPED with a COUNTED, SHOWN face.
  Ctrl face: the view owns it (owner answer), per the probe laws above.
  Opening questions U0 must answer before code: the skipped-counter face wording;
  whether `.clangd` RECOMMENDATION lives (the owner's standing answer: the IDE
  RECOMMENDS, never writes silently; the full choice — what is recommended, where
  the face lives — was explicitly deferred by the owner to THIS car's opening);
  and the knob's wheel crossing yes/no (numbers above feed it).
- **U1 — virtual space** (the hint-overlap root, its own machine; cost measured
  FIRST at its opening: 268 of 314 hints fit without a shift, 14.6% would shift,
  max asked 10 cells; the frozen-surface law binds hard here — any layout change
  must ride the existing mapping math, and the geometry-law-as-test discipline
  from I5 (`gutterWidth`/`contentLeft`/`foldZoneLeft` byte-identical armed vs not)
  is the template). DEFERRABLE by the owner at U1's opening with recorded
  consequence: hints inside a line stay ABSENT, not overlapping — a named,
  measured state (0-paint truth included).
  **CORRECTED AND SPENT AT U1'S OWN OPENING (2026-11-30 — the live-record
  exception, the fix rides the commit): "the hint-overlap root" was WRONG.**
  Measured over 2 762 live clangd hints, the past-EOL band this car was scoped to
  (the owner's answer at its opening) makes **0** hints newly paintable — anchors
  sit at token boundaries, so past-EOL space only ever serves anchors already AT
  EOL, and those U0 paints free. The DEFERRABLE clause is the option the OWNER
  TOOK at that opening; U1 is DEFERRED with the consequence named, and both seeds
  it leaves (the caret-side band, and the space-inside-the-line design that would
  reach the 93%) are recorded in U1's opening record below. **CAR U2 IS THE OPEN
  CAR.** No code was written for U1, no version literal moved, ctest stayed TEN.
- **U2 — settings: app file + `.qmn/settings.json`** (the third close, minor +1
  again — the rhythm is one MINOR per shipping car, the GATE 3/4 precedent). **OPENED
  2026-12-01: the "Car U2" opening record below — the owner's five answers as DATA plus
  the six measurements they were taken from — IS the contract. Two wordings were
  REPLACED at that opening and both replacements ride the record, not a silent edit:
  the owner's own first answer "лениво" for session restore gave way to EAGER + the
  per-language cache once the per-engine residual measured 2.5–3.1 ms/tab, and the
  `kSessionWriteDebounceMs` this gate opening pre-named DOES NOT EXIST in this car,
  because the owner chose write-at-window-close-and-project-switch over a timer.**
  The
  chain (owner answer): view defaults → app-level file in STANDARD paths, whose
  ABSENCE IS NOT AN ERROR → `.qmn/settings.json` per project; the precedence table
  is DATA in the record before code; `src/app/EditorSettings.hpp` (15 fields +
  the drift tripwire) is the basis; project settings apply to ALL open editors AND
  to editors opened later (law: applied-options state lives per document, the
  view's language/properties precedent). tst_ide MUST swap/restore
  `XDG_CONFIG_HOME` like car I5 swaps PATH — the swap-and-restore-before-any-further-claim
  law, negative control included. Depends on catch #6's save face only for the
  settings-dirty story, not for the feature; the save face itself lands at U2.
- **U3 — the diff TAB** (three faces, owner answer: unsaved disk↔view;
  uncommitted disk↔HEAD; uncommitted view↔HEAD; the tab is READ-ONLY, the M19 lock
  rides). App grows a NEW disk-reader face (measured above) + a re-read rule (at
  the ask, same trigger discipline as git). The view's M10 diff-mode doors already
  exist — ZERO new view API expected; no new chord (F7/Shift+F7 are view-bound and
  diff-gated already; the trigger is a user action at the tree/palette, the
  chord-mask audit rides anyway). THE PRECEDENCE TABLE — diff mode ↔ base marks ↔
  blame marks — MUST be NAMED IN THIS CAR'S OPENING before code (I5's
  diff-suppresses-marks-and-clearing-restores law is the base row; blame adds the
  third row; the owner's per-tab blame decides the interaction shape).
- **U4 — blame as a per-tab MODE** (last car; the exclusion lift lands here).
  App side: `GitFace` grows its blame call — `--porcelain` wire ONLY (the measured
  curves; `--line-porcelain` and `-M -C -C` refused BY POLICY, recorded with the
  numbers); every blame refusal wears a `blame-` NAME (the I5/I6 vocabulary law:
  the pairing's refusals were `rename-`-prefixed for exactly this reason); caps
  are named class constants picked from the curves; the spawn law rides ctest
  whole (scratch repos only; pathological faces from fake tools on PATH). View
  side: the view NEVER spawns and stays VCS-blind — blame arrives as TEXT/labels
  handed by the app (the `setBaseText` shape); which door carries per-line labels
  is U4's opening question (additive-only binds the answer; the M5 decoration
  family and the I5 record shapes are the candidate homes). Chord: mask audit
  decides (the view's frozen table binds no `Key_L` — the Alt+J/Alt+K precedent).
  A blame train standing on `qmn::diff`: GATE 4 wrote that a future blame train
  would stand on the exported layer — this is that lift; whether blame's own
  label math spends `qmn::diff` arithmetic is U4's opening, NOT this record's.

## Laws this gate inherits explicitly (so no car re-derives them)

- **`.clangd` law (from the measured clangd-23 face):** the IDE NEVER writes into
  the user's tree silently; it may RECOMMEND, loudly, and the recommendation can
  be refused; WITHOUT a subset config the paint-policy face honestly prints
  "paintable 0%" as the TRUTH, not as a refusal (the `--git-report` posture: exit
  the ask honestly, never fake a pass).
- **Session git-noise law:** `.qmn/session.json` would itself show as git noise —
  the answer is the STATUS FACE KNOWS ITS OWN FILE AND DOES NOT PAINT IT (plus the
  write debounce waited on through its OWN face — catch #4's law: an interval is a
  cost policy, `kSessionWriteDebounceMs` PRIVATE ON PURPOSE, never a magic number
  a test chases), NEVER gitignore magic.
- **Blame spawn gate:** the per-tab face gates the spawn (blame re-arms at tab
  switch ONLY when the mode is on for that tab — car I5's "typing costs no spawn"
  law extended: a mode OFF costs nothing; U4's negative control proves one spawn
  per switch when on, zero when off).
- **Three-copies law** (bindings) and the **two-plus-one-plus-one version literals**
  ride every wheel-shipping close, unchanged.
- **Wheel honest-absence pair** rides U0: if the knob does NOT cross, the parity
  test pins its absence BY NAME (the I5/I6 shape), and the shelf literal stays
  1.2.0 (a view knob is not glue).

## GATE 5 risks (the short list; each car's own record grows its risks)

1. The knob crossing at U0 touches `CodeEditorOptions` — a NEW bound class: the
   drift trio (typesystem/CMake/`--codegen` CLI) is where three past incidents
   lived; mitigation is the predict-then-confirm ritual + a codegen audit read
   BOTH ways (C17/C18 controls are the templates).
2. Blame × base-marks × diff-mode interaction at U3/U4 — three features each
   derived from a "base"; mitigation: the precedence table named BEFORE code, and
   the I5 geometry-law-as-test extended to the blame face.
3. Session restore touching focus/outline ordering — the I3 "session open lands
   BEFORE addTab" order law is a TRIPWIRE at U2, not a suggestion.
4. catch #6 fix flips a pinned defect face — the flip itself must be a named
   slot pair (before/after), never a silent edit of the old pin.
5. Live-clangd legs stay rituals — U0's subset numbers ride the wheel-free C++
   side; ctest never gains a clangd dependency (the law rides unchanged).

## NOT in this gate (recorded at the opening, so nothing is implied)

Grapheme segmentation (owner-excluded from this gate — its own future train);
a terminal (owner decision, unchanged); symbol quick-open behind
`LspHub::requestWorkspaceSymbol` (the seed STAYS carried, still no consumer ask);
per-producer diagnostics (the LspHub/tasks coexistence limit — no USE face asked
for it; the seed stays); GATE 3's S2/Py (still DEFERRED — not lifted here);
wheel crossing for `qmn::search`/`qmn::fuzzy` (no Python consumer asked);
`qmn.Monaco` shim changes beyond what a crossing forces (the honest-absence pair
rides every new surface).

### Car U0 — inlay display mode + the paint policy (OPENED 2026-11-30; this is its opening record, written BEFORE the first line of code)

**WHAT IT FIXES (the two owner-reported symptoms):** (a) inlay hints paint OVER
text — the M5 layer-3 comment literally says "the caller anchors them into
existing whitespace", and live clangd anchors 93% of hints ON text, so the
precondition was a lie; (b) there is no display setting for hints at all.

**THE FOUR GATE-OPENING QUESTIONS, ANSWERED BY THE OWNER AT THIS OPENING
(2026-11-30):** (1) the shown/refused counter is SHOWN — IDE status-bar message
at the first zero-paint hub feed per project-open + a palette door that reprints
it (manual-door posture, the outline's no-auto-feed shape) + a live line in the
settings dialog by the mode combo;
**U0-2 REFINEMENT (recorded at the site — the app has NO hint-feed event to
react to; there is no hub→app signal and NO watcher is added): "at the first
zero-paint feed" reads as "the first DOOR EVENT that finds a settled zero-paint
truth" — the tab door (currentChanged) and the manual palette door are the whole
trigger set (no polling, as this record always said), and the latch is the
nag's ONLY guard: the hub and its feeds SURVIVE a project switch (car I5's
session law — the switch retires the APP's faces, not the registrations), so
"the second feed does not reprint" pins as "there is no feed-event at all, and
further door events post nothing once the latch is raised". The tab-door post
lands through ONE zero-delay flight, not synchronously: openFile writes its own
focus line AFTER currentChanged returns, so a synchronous post is born clobbered
on the most common route to the door (C-A2 gives this ordering face teeth).** (2) the `.clangd` RECOMMENDATION: one status
message per project-open (never per feed — no nag) when the fed bit is true and
the policy paints 0, the same face in the settings dialog, a palette door prints
the exact snippet; the IDE NEVER writes `.clangd` — an absence pin, not a promise;
**U0-2 REFINEMENT (recorded at the site): the clause carries a FOURTH gate,
`mode == Always`. Recommending a tree fix for a layer the USER turned off is the
invention this gate refuses — under `Off`/`WhileCtrl` the sentence names the MODE
as the cause ("слой и не запрашивался (режим)") and recommends NOTHING. The
detector clause is read at ask time, never cached at openProject: when the file
comes to exist the clause goes silent inside the very same sentence.**
(3) the knob CROSSES the wheel NOW — one `<enum-type InlayHintsMode>` line,
nested-enum rides CodeEditorOptions' existing TU (the I5 shape); (4) the knob
appears on ALL surfaces — IDE, `qmn-demo` dialog, pydemo (the door-for-door law
already mirrors 15 knobs; this is the 16th, the 15th `options()` knob).
**U0-2 POSTURE (recorded at the site): the IDE has NO settings dialog — that is
car I0's skeleton fact, and U2 (settings) is where a file-backed settings face
opens. In the IDE the knob's lever is the PALETTE (a cycle row, Always→WhileCtrl
→Off→Always, NO chord — the transient modifier IS Ctrl, and the mode is a
settings knob, not a navigation act; the frozen chord table is untouched, so the
chord-mask audit rides unchanged with no new leg); the `qmn-demo` dialog carries
the combo + the live face line, seeded by the app's ONE face builder (C-A5's
teeth: the dialog invents no numbers but must SHOW the owner's).**

**CODE FACTS READ AT THIS OPENING (verified in this tree, with cites):**
`CodeEditorOptions` IS wheel-bound (typesystem:141, ctor `remove="all"`,
editor-owned) — the gate opening's "NOT bound" was WRONG and is corrected above;
nested enums cross via `<enum-type>` lines with NO TU of their own (six such
entries today, e.g. `BaseChangeKind`); the paint pass at CodeEditor.cpp:7503
draws every fed hint at its anchor x with zero-width-span math (soft-wrap and
fold paths included), with no policy of any kind between the feed and the ink;
`inlayHints_` is fed ONLY by producers through the one door (LspHub pull, DapHub
stop values — car E's single-writer posture); `keyPressEvent` already recognizes
bare `Key_Control` at :9147 (modifier-key pass-through) and the view has
`focusIn/OutEvent` (:10935/:10942); the probe laws ride (offscreen
`queryKeyboardModifiers()` lies after release — the view keeps its OWN Ctrl
counter; autoRepeat repeats presses — the counter must ignore `isAutoRepeat()`;
detect by KEY not by `modifiers()`; `Key_Control` claims nothing in the frozen
chord table, and a bare Ctrl fires no window chord). `EditorSettings` carries 15
fields + the drift tripwire (`defaultSettingsMirrorFreshEditorDefaults`).

**MEASURED HERE, BEFORE CODE (logs `/tmp/opencode/use-inlay-{1,2,3,5}.log`,
`use-cost-1.log`, `u0_policy_cost.log`):** policy classification cost at the
hub's own cap is NOT a risk: 500 hints classify in ~45–54 µs/frame worst-case
(≈100 ns/hint; 5 000 hints — above the cap — still ~0.5 ms); the hub's
`kMaxLspInlayHints=500` / `kInlayHintRangeLines=2000` / `kHintRefreshMs=300`
stand unchanged (read back, not retyped); U0 adds NO new cap of its own — the
skipped count is bounded upstream by the feed cap, so the face prints a number
that can never exceed 500 without the hub saying so first. The paint-share
numbers (0 of 1 050 all-kinds / 38 of 60 with the subset) are at the GATE 5
measurements section — they are WHY the face exists, not a budget.

**THE DESIGN, FROZEN BEFORE CODE (laws the pins enforce):**
- Options grows `enum class InlayHintsMode { Off, Always, WhileCtrl }` (nested
  in `CodeEditorOptions`, the smart-enum shape) + getter/setter + the 15th
  signal; DEFAULT `Always` — the shipped behavior minus the overlap the policy
  now removes; `Off` is the opt-in, matching the default-OFF discipline of every
  new knob since Gate 1.5.
  **NESTING CORRECTED AT U0-1 (same live-record exception as the wheel-note
  fix above): an options-nested scoped enum is IMPOSSIBLE — CodeEditorOptions.hpp
  includes CodeEditor.hpp, and a nested scoped enum cannot be forward-declared,
  so the editor could not store a value of a type owned by the (later-included)
  options header. The enum is nested in `CodeEditor` instead — literally the
  I5 `BaseChangeKind` shape the opening cited for the crossing (one
  `<enum-type>` line, rides the owner's existing TU, zero new `_generated`
  files), and the PUBLIC door stays options-only (M19 rule; the editor-side
  setter is the friend door, the `setSoftWrapEnabled` pattern). The crossing
  arithmetic and the default-`Always` law are UNCHANGED.**
- VIEW-NUTS ONLY: the view keeps its own Ctrl counter (press/release of
  `Key_Control`, autoRepeat-ignored, reset at focus-out), and applies mode +
  anchor policy AT PAINT: a hint is paintable iff its anchor is at EOL, or the
  whitespace run at the anchor is at least the label's cell width; everything
  else is HIDDEN (not shifted, not clamped — ABSENT, the owner-recorded
  deliberate state until U1). Classification reads `document()->lineText(line)`
  (the MODEL line, wrap- and fold-independent). A paint pass counts the whole
  fed list (not just the viewport rows), so the doors answer identically on
  painted and offscreen windows of one document (CAR D law: per-surface paint
  must not split one truth).
  **U0-1 CLARIFICATION (recorded at the site — the law's teeth made it): the
  doors COMPUTE from current truth on demand rather than reading a last-paint
  cache — a never-painted view (the tst reality: no paintEvent ever) would
  answer 0/0 from a cache, and that is exactly the split the CAR D law
  forbids; the on-demand numbers equal what the next paint pass will ink.
  And a hint on a fold-hidden line (no row to ink — visibleIndexOfModelLine,
  the existing slot door, valid under wrap and diff alike) answers HIDDEN:
  "wrap- and fold-independent" governs the TEXT reading of the anchor rule,
  never a claim that a line with no row can paint.**
- THE COUNTS ARE READ DOORS, not signals: `paintedInlayHintCount()` /
  `hiddenInlayHintCount()` (int) on the view — they answer the last paint-pass
  classification under the current mode (mode change repaints and refreshes
  them; Off answers painted=0, hidden=all; the U0-1 clarification above says
  what "last paint-pass" means in this car's implementation — the same
  numbers, computed from current truth on demand). NO new signal, NO new geometry or
  mapping primitive (the frozen surface: two int doors on an already-bound
  class + one enum knob — the additive-widening shape of catch #1/#4).
- THE VIEW NEVER CALLS `setInlayHints` — hiding is paint-policy only; the fed
  list passes through untouched (the single-writer/fed-bit law; the pin is the
  list's byte-equality, never `isEmpty()`).
- POLICY IS PRODUCER-BLIND: DapHub's stop-value hints anchor at EOL and paint
  free under the same rule — no special case, recorded as a face not an exception.
- APP: `EditorSettings` grows the 16th field; the demo dialog grows a mode combo;
  the drift tripwire extends by its own mechanism. The IDE composes the face
  sentence in ONE place (the git-summary law), checks the counters at the app's
  existing trigger faces (tab door + a manual palette door — NO polling, NO
  watcher; the hub's own 300 ms feed debounce is its half), and the `.clangd`
  recommendation is ONE message per project-open gated on fed-bit ∧ painted==0 ∧
  no `.clangd` in the project tree (the detector is read-only: three existing
  file probes, no fourth git call, no write EVER — an absence pin: after any
  face ask the scratch project's tree is byte-unchanged).

**MACHINES (each green before the next opens; close at 1.21.0):**
- **U0-1 VIEW**: the enum knob + Ctrl counter + paint policy + counts doors;
  tst_codeeditor legs: EOL hint paints, on-text hint hidden with the count
  moved, ws-run-fits paints, ws-run-short hidden, counts answer the FULL fed
  list on two views of one document identically, Off/Always/WhileCtrl faces
  (synthesized `Key_Control` named-locals-by-address — the sendKey shape;
  autoRepeat press must NOT re-arm; focus-out resets; the negative control
  types a bare `j` and requires it to land, the Alt+J shape); the fed-list
  byte-equality pin proves the view never clears.
- **U0-2 APP/IDE** (CLOSED at its drills green — 2026-11-30): settings
  struct+dialog+tripwire; IDE face sentence built
  once, the ONE-per-project latch pinned (second feed does not reprint), the
  palette door prints counts + the exact snippet, the never-write pin
  (tree byte-unchanged after every ask), and the recommendation's gate refuses
  loudly when the hub never fed (fed-bit false = no message, truth not failure).
  **THE FAR-SIDE FACT the zero-paint drill needed (pinned at tst_lsp's C4
  decode, spent here): the fakeserver's RET hint anchors sit at their token
  lines' EOL — FREE anchors under the U0 policy — and its OUT hint is ALWAYS
  clamped to the document END (an EOL there paints free too). So a zero-paint
  fixture under mode `Always` is IMPOSSIBLE with the CI fake on a plain text:
  the fixture must arm `foldingrange` AND close a fold (the drill lends the
  user act through the view's own `toggleFold` door — a grammar on a bare
  scratch .cpp makes none, so the fold is the FEED's face and closing it makes
  OUT's line lose its row) to walk 3 fed → 0 painted / 3 hidden. And the
  no-fold control rides the same decode: FIX-1 (tst_lsp's kHintFixture bytes)
  WITHOUT fold answers exactly 4 painted / 1 hidden — the single hidden hint
  is ` <h> ` at 0:0, anchored ON TEXT — while a second, unarmable reading
  (foldingrange armed, fold left OPEN) answers the intermediate truth 1/2;
  each number is the truth AT THAT MOMENT, no race papered over.**
- **U0-3 WHEEL + CLOSE** (CLOSED at this car's close, 2026-11-30): typesystem
  `<enum-type>` + container `--codegen` audit
  read BOTH ways (file list UNCHANGED at 62 — the enum rides the existing TU;
  rejected log BYTE-IDENTICAL at 1825); smoke/parity legs pin the enum members
  + the knob roundtrip through the REPAIRED wheel; pydemo's settings mirror
  grows the 16th knob and its headless smoke runs; then the close ritual: the
  TWO package literals + the wheel rebuild + pydemo's fourth literal TOGETHER
  to **1.21.0** (the 1.9.0 audit law), shelf literal STAYS 1.2.0 (a view knob
  is not glue), ctest STAYS TEN entries.
  **U0-3 AT THE SITE, THREE CORRECTIONS THE RUNS EARNED (live-record
  exception): (a) the "rejected log BYTE-IDENTICAL at 1825" figure LOST ITS
  ARCHIVE (the J3 logs lived in /tmp/opencode, cleaned) and NO transparent
  counting reproduces 1825 at the reconstructed baseline — the audit therefore
  rode a RECONSTRUCTED BEFORE witness (v1.20.0-tag worktree, same image, same
  script; raw set 1844 lines INCLUDING the generator's 8 `*` separator lines
  and 7 blanks, md5 of the sorted set 7d0750741faa9081cb20e4097be1d991) and
  the identity claims are stated against THAT witness, md5/comm-style, never
  against the lost figure; control U-W1 (the enum line commented out) grows
  the log by EXACTLY FIVE lines all naming `Cannot find type entry for
  "qmn::view::CodeEditor::InlayHintsMode"` — Options' setter/getter/signal AND
  CodeEditor's private setter/getter (the PRIVATE doors DO surface when their
  type is unresolvable, and skip SILENTLY when it resolves — a wheel fact the
  C++-side records never spelled), file list still 62, reverted re-run
  restores the md5 exactly. (b) SET-INLAY-HINTS SORTS AT THE DOOR by
  (line,col), an M5-era paint-order sort — my first smoke draft assumed feed
  order and the WHEEL caught the assumption (the C++ legs already fed sorted);
  the leg now pins both faces (unsorted feed → sorted read-back; sorted
  re-feed → list `==`). (c) AN UNREFERENCED TRANSIENT EDITOR'S options()
  WRAPPER SEGFAULTS (parity rc 139 on first fixed run) — the ctor is
  remove="all", the wrapper borrows, the editor must OUTLIVE every options
  call at the pin site; the law is now written where the next wheel user
  reads it. `CodeEditorOptions` is NOT a shim-root name — `__all__` stays TEN;
  the knob's presence is pinned through editor.options(), the only reachable
  route.**

**CAR U0 CLOSED 2026-11-30 at 1.21.0** — the full close record is the U0-3
close commit's message (the U0-1/U0-2 records rode d4e0095/cc2f9d9); the
wheel controls W2/W3/W4 ran with teeth on copies with the injector anchors
asserted and both baselines green before and after; pydemo's dialog mirror was
probed LIVE on the final wheel (seed + meaning lines, combo roundtrip, the
count doors answering under the applied mode); the live clangd probe re-ran
PROBE-OK 14 steps (the feed face untouched by this car — the ritual, never
CI); packaging smoke re-ran against the installed 1.21.0 (three consumer legs
green, ZERO `internal_diff` hits). **THE TRAIN ROLLS TO CAR U1 (virtual
space) — its opening record gets written BEFORE any U1 code, and its
semantics questions go to the owner at that opening.**

**NOT IN U0 (recorded, nothing implied):** virtual space (U1 — hints inside a
line stay ABSENT, not overlapping: the measured 0-vs-63% paint-share states the
consequence, the owner accepted it at the gate opening); any ctest clangd
dependency (the live-subset re-run at U0's close is a RITUAL log, never CI);
per-producer hint ownership (the producer-blind law above forecloses it);
`.clangd` writing (the never-write pin); new chords (mode lives in settings,
Ctrl IS the transient modifier — no chord table entry changes).

### Car U1 — virtual space (OPENED 2026-11-30 and DEFERRED AT THAT SAME OPENING by owner decision; this is its opening record, written BEFORE any code)

**THE GATE OPENING'S WORDING, CORRECTED AT THIS OPENING** (the live-record
exception, the U0 wheel-note shape: a WRONG FACT inside an open gate's record is
edited at the site and the fix RIDES THE COMMIT, never a silent rewrite). The
ordering section above called U1 "the hint-overlap root". Measured below, the
scope the owner then chose — the zero-width band PAST EOL of each model line,
never space inside a line — buys the reported hint symptom **0 of 2 762 live
hints**. The framing was wrong, and the wrongness IS the finding of this opening:
**the band and the anchor shape are orthogonal.** clangd anchors at TOKEN
boundaries, so a past-EOL band is reachable only by an anchor that is ALREADY at
EOL — and an EOL anchor is already FREE under U0's shipped policy
(CodeEditor.cpp:8017-8018: `col >= line.size() → true`, no label limit, no
clamp). The hints that overlaid text (93–95% of the live feed) cover a real cell,
and no amount of empty space past the end of the line moves a cell.

**THE FOUR SEMANTICS QUESTIONS, ANSWERED BY THE OWNER AT THIS OPENING
(2026-11-30, "Согласен со всеми рекомендациями" — the four recommendations below
ARE therefore the owner's answers).** They are written down because a deferral is
not a deletion: IF this car is ever un-deferred, these four answers ARE its
frozen semantics, and its opening record copies them from this page rather than
from memory.
1. **What the space is:** ONLY the virtual tail past the end of each model line
   (vim's `virtualedit`-style band) — never space before the text (no virtual
   indent), never fold space, and NOT space interleaved inside a line.
2. **How the U0 policy re-classifies:** a label may occupy `[anchor, anchor+size)`
   iff EVERY real column in that range is whitespace; past EOL the columns are
   virtual and free. So an anchor whose whitespace run REACHES EOL becomes FREE —
   literally the face an EOL anchor already has — and nothing is ever shifted or
   clamped (U0's never-shift law rides). ONE reading, and U0's EOL clause falls
   out of it as a special case, so NO U0 pin would have flipped.
3. **Clicks and geometry:** a click in the void right of a line puts the caret IN
   the band, clamped to its right edge; the row/slot doors may change UNITS only
   (the M25 precedent); ZERO new mapping/geometry primitive; the band never grows
   the document's horizontal extent (the `docWidthPx_` stance recorded at
   CodeEditor.cpp:1482-1486 — content slides under a viewport that stays put).
4. **The car's reach:** caret + navigation + paint policy + selection READING.
   Typing inside the band is NOT in scope — and the law that follows is DERIVED
   from that answer, not a new decision: the view NEVER manufactures whitespace,
   so an edit act at a band caret normalizes the caret to the real EOL first and
   edits there. Tab stays Tab: `visualColOf` already clamps the column to the
   line size (CodeEditor.cpp:6102-6113) and inserts at the clamped offset.

**AN OPENING LAW MADE VISIBLE (a process face the next car inherits):** the first
question set went out in English and the OWNER COULD NOT READ IT ("Я мало что
понял", asked again whether all four even needed answering). It went out a second
time in Russian, with a worked example and the cost of each option, and only then
landed. **A semantics question the owner cannot parse is not an answered
question** — every owner-facing question set from here rides the owner's language
with concrete examples.

**MEASURED AT THIS OPENING, BEFORE CODE** (the gate's law: numbers, not memory
and not a borrowed default, decide — here they decided the car's fate. Scratch
probe `/tmp/opencode/u1_hint_face.cpp`, NEVER committed; logs
`u1-hint-face-1.log`, `u1-hint-face-3.log`, and the CONTROL
`u1-hint-face-2-control.log`.) Live clangd 23.1.5 fed through the SAME `LspHub`
route the IDE drives (the built-in spec; the hub's own
`kHintRefreshMs`/`kMaxLspInlayHints`/`kInlayHintRangeLines` read back, never
retuned) over 16 real C++ files of this repository, 26 164 lines: run 1 (8
files) 1 000 hints — 93.3% anchored ON TEXT, 0 at EOL, 0 on a whitespace run
that reaches EOL, newly paintable by the band **0**; run 3 (8 more files) 1 762
hints — 95.1% on text, 0 at EOL, 0 run-to-EOL, newly paintable **0**; the CONTROL
fixture 2 hints — both run-to-EOL, newly paintable **2**, needing 2 cells past
EOL. **The control is what gives the zeros teeth:** the same classifier over a
hand-made file (a declarator split before its initializer, `auto x` + three
trailing spaces, in a scratch repo under `/tmp/opencode/u1ws/`) answers
`ws-to-eol = 2`, and the same probe's trailing-whitespace counter reads **2 there
against 0 over 26 164 real lines** — a zero that reads non-zero somewhere is a
READING, not a broken counter (the I5/C12 "a scan that sees nothing anywhere"
lesson, re-spent on a classifier). The structural reason the real number is 0 and
will stay 0: an anchor sits at a token boundary, so its run reaches EOL only when
the anchor is at or past the line's last token — which IS the EOL class U0 paints
for free; and this repository has NO trailing-whitespace lines at all, which the
class needs. **Cost, measured at the same pass (a run class, never a budget):**
the classification scan is ~36 ns/hint (293 µs for 8 reps over 1 000 hints, 422
µs over 1 762) — the U1 clause is the same scan plus one comparison, so the car's
COST was never the question; its VALUE was.

**THE OWNER'S DECISION: U1 IS DEFERRED (2026-11-30, asked AT this opening).** The
gate opening pre-authorized exactly this act at exactly this moment ("DEFERRABLE
by the owner at U1's opening with recorded consequence"), and the consequence is
now sharper than the opening guessed: hints inside a line stay ABSENT, not
overlapping — and **0 of 2 762** live hints would change. The mitigation that
actually ships stays U0's policy + the `.clangd` RECOMMENDATION face (0% → 63.3%
paintable on the live subset, measured at the gate opening, `use-inlay-*.log`).
Two shipped faces the deferral deliberately keeps, named rather than smoothed:
a click in the void right of a line still clamps the caret to EOL (the mainstream
behavior — VS Code and vim do the same; pinned TWICE — `xForCol(0,99) ==
xForCol(0,10)` at tst_codeeditor.cpp:736-737 with the test's own comment
"phantom cells are paint-only", and the click pin `clickAt(famEnd + 500*cw).col
== 10` at :791 "way past the line end clamps to EOL");
and an EOL-anchored hint label still overhangs past EOL as PAINT-ONLY ink with no
limit and no caret that can follow it — **the incoherence "you can see ink where
you cannot put a caret" is knowingly kept**, because the fix for it is the design
that reaches the 93%, not this band.

**SEEDS THIS RECORD LEAVES (so a later car re-derives nothing):**
- **SEED CARET-VIRTUAL-SPACE** — the deferred car's content, with the four answers
  above already owned. Code facts, read in this tree: `clampPos` is the ONE clamp
  site for every programmatic and motion route (CodeEditor.cpp:985-990, `col`
  clamped to `lineLength`); `xForCol` clamps the col at :876 while `xInLine`
  ALREADY maps `col > laidOut` to cellWidth cell math (:865-869, the phantom
  branch the paint pass uses), and the caret paints through `xInWrapped`/`xInLine`
  (:7360); the click door `positionAt` clamps at :955-957 / :960-961 / :980
  (non-wrap) and to `rp.segEnd` at :940 (wrap). The band's READING comes free from
  the core's own clamp — `TextBuffer::offsetOf` clamps the col to the line end
  (core/TextBuffer.cpp:761-767) — so `selectedText`/`selectedLength`
  (CodeEditor.cpp:1083-1090 / :1106-1113) already yield "real text up to EOL, the
  virtual part empty". The shipped motion faces a band would touch are pinned:
  Right at EOL WRAPS to the next line (:9676-9681), plain End = the REAL line end
  (:9766-9771), Ctrl+End = the document end
  (:9427-9439), Left at col 0 wraps to the previous line's EOL (:9648-9653), and
  Up/Down RE-CLAMP the column to the target line (:9686-9717 — a band column is
  not sticky across lines). **THE ONE TENSION THIS OPENING FOUND AND DID NOT
  SMOOTH: the Q4 answer's word "navigation" collides with the shipped
  Right-at-EOL-wraps-to-the-next-line face — both cannot hold.** This record's
  READING (recommended, explicitly NOT decided): the wrap STAYS and the band is
  entered by the CLICK, Sublime-style — flipping a pinned mainstream motion face
  costs user trust and buys nothing the click does not already deliver. An
  un-deferral asks the OWNER this one question, in Russian, with this sentence as
  the example, BEFORE any code. The trap named before any code: under soft wrap
  `segIndexOfCol` (:5458-5469) answers `starts.size()` for a column past the line,
  i.e. one row PAST the line's last row, so the band must map to the line's LAST
  row explicitly; and `ensureCaretVisible`'s horizontal half (:2298-2307) rides a
  `maxScroll` built from `docWidthPx_` (:2376), which the band does not grow. If
  the car is ever un-deferred its cap is a SEMANTICS limit, not a cost limit — the
  measurement found no cost and no demand: the widest overhang a live hint asks
  past EOL is **0**, and the corpus holds NO EOL-anchored hint at all
  (`label-at-eol = 0`, widest label anywhere 30 cells) — so even U0's shipped
  unbounded-overhang face has no live witness in this repository.
- **SEED SPACE-INSIDE-THE-LINE** — the design that DOES reach the 93–95%, which
  this opening now NAMES so nobody has to rediscover it: a virtual column
  INTERLEAVED between real columns, the label inserted at the anchor and the
  rendering shifted (VS Code's actual model). The probe prints its share as
  `hypothetical-interleaved = 100.0%` of the live feed. It is NOT a car and NOT
  additive: it is a per-line column↔x offset map consumed by every paint, every
  hit-test, every popup anchor, the ruler, the selection wash, the diff columns
  and the base marks — a NEW view mapping primitive, which the frozen-surface law
  ("no new view mapping/geometry primitives") says belongs to a GATE conversation
  of its own. If a future owner wants the inlay symptom GONE rather than honestly
  hidden, THAT is the ask, and it opens at a gate, not at a car.
- **The `.clangd` subset config stays the shipped mitigation** for the reported
  symptom, with the gate opening's 63.3% witness and U0's never-write pin intact.

**WHAT THE DEFERRAL DOES NOT CHANGE:** no U0 face is revisited (the mode knob, the
anchor policy, the two count doors, the never-shift and producer-blind laws stand
exactly as closed at 1.21.0); the chord table is untouched; ctest STAYS TEN
entries and NOTHING was built, so there is nothing to re-green; NO version literal
moves at a deferral (a deferred car ships nothing); the LEDGER neither closes nor
opens an entry — no door was asked for, because no code was written.

**THE TRAIN NOW — CAR U2 IS THE OPEN CAR** (settings: app file +
`.qmn/settings.json`; plus the session and catch #6's save face). THE ORDERING LAW
IS HONORED, NOT WORKED AROUND: a deferral AT the car's own opening is the act the
gate opening pre-authorized, and U1 KEEPS its number in the ordering as a
deferred, unworked car — U2 → U3 → U4 follow unchanged. **U2's opening record gets
written BEFORE any U2 code, and its owner questions go out in Russian with worked
examples:** the settings precedence table as DATA, the save door and whether a
chord is allowed at all (the I5 "a destructive act is a door + a palette row"
precedent says no), the session file's home and shape (the
`.qmn/session.json`-is-not-git-noise law), and which knobs get a settings lever —
a `virtualSpace` knob explicitly does NOT, since the feature it would toggle does
not exist.

### Car U2 — settings + session + the save face (OPENED 2026-12-01; this is its opening record, written BEFORE any U2 code)

**MEASUREMENTS THIS OPENING CONSUMES** (six scratch probes in `/tmp/opencode/`:
`u2_cost_probe.cpp`, `u2_open_split.cpp`, `u2_grammar_cost.cpp`, `u2_ts_split.cpp`,
`u2_attach_split.cpp`, `u2_intern_cost.cpp`; logs `u2-cost-1.log` …
`u2-cost-10-intern2.log`. NEVER committed, NEVER ctest. All wall-clock is a run
class, never a pinned budget — the caps below are named class constants picked
from these curves, exactly the I4/I5/I6 law):

- **THE TAB-OPEN COST IS NOT THE FILE AND NOT THE LSP.** 12 real C++ files of this
  repository opened through the IDE's own doors (`openProject` + `openFile`,
  offscreen): **74.5 ms/tab in a git tree, 63.3 ms/tab in the same folder with NO
  repo** (the ~11 ms delta is car I5's git face — one `git show` blob read plus the
  pairing pass, the 2.7–4.3 ms spawn pair I5 measured). The SAME bytes renamed to
  `.txt`: **0.5 ms/tab** — that is the control that gives the whole finding teeth
  (the same files, the same sizes, no language: three milliseconds total for six
  tabs). A 500 KB file and a 4.6 KB file cost the same, which is what pointed away
  from the parse: an offscreen view has an EMPTY parse window (car D's viewport
  rule), so no file content is in the number at all.
- **THE SPLIT BY STAGE** (`u2-cost-3-split.log`): read 0.14–1.0 ms; `setPlainText`
  0.02–0.25 ms; `ProjectSession::openDocument` (the lazy-clangd edge included)
  0.05–0.9 ms; **`CodeEditor::setLanguage("cpp")` 67–90 ms** — that is the whole
  fixed tail. The lazy clangd spawn does NOT multiply: `LspHub::specEntry` keys one
  client per spec name (the hub's own lazy-start registry), and the LSP half stays
  under a millisecond per tab.
- **THE ATTACH IS PER ENGINE, NOT PER PROCESS** (`u2-cost-4/6-grammar*.log`): six
  fresh documents pay ~65–77 ms EACH; the same engine asked again costs **1 µs**
  (`HighlightEngine::setLanguage` returns early on an unchanged id), `cpp→json`
  costs 60 µs (a 6-pattern query), `json→cpp` costs the full ~72 ms again. Per
  language, fresh documents: cpp 65–77 ms, javascript 11–17, python 8–11, c 5–8,
  json 0.04. An UNKNOWN language costs 4–7 µs and leaves the document plain — the
  honest refusal already costs nothing.
- **THE SPLIT INSIDE THE ATTACH** (`u2-cost-5-tssplit.log`, `u2-cost-7-attachsplit.log`,
  `u2-cost-8-residual.log`; two runs each, one process at a time, the perf law from
  car D's close re-spent): `ts_query_new` on the SHIPPED cpp highlights text (4 280
  bytes, 37 patterns) = **53.3–60.9 ms**; `composeFoldQuery` (22 node names, 534
  composed bytes) = 0.04 ms and its `ts_query_new` = **8.9–10.6 ms**; the
  capture-name→role loop = 0.000 ms; `buildQueryPredicates`' QRegularExpression
  compiles = 0.04 ms for the TWO `match?` values the cpp query carries. Sum ≈ 62–71
  ms against the engine's 65.7–73.0 ms, so the **per-engine residual is 2.5–3.1 ms**
  — measured in one process, not subtracted across processes. `ts_parser_new` +
  `set_language` is 0.01–0.14 ms. The two query compiles are ~90% of the price and
  NEITHER of them reads a document.
- **THE INTERNED-QUERY MEMORY, earned on the second attempt** (`u2-cost-9-intern.log`
  is the FAILED one and earned NOTHING: 126 KB/entry at 40 copies vs 34.8 KB/entry
  at 200 copies — non-linear, and RSS never dropped after the deletes, so that
  design measured its own allocator, not the queries). The second design
  (`u2-cost-10-intern2.log`) measures a SLOPE with a control in the SAME process:
  25 copies of the cpp query per batch interleaved with 25 copies of the 512-byte
  json query, warmed first. Reading: **the marginal retained cost of one interned
  compiled cpp query ≈ 14–16 KB** (the FIRST batch rides a fresh arena — the first
  25 copies read 194 KB/copy — so the number is the MARGINAL slope, not the first
  average), while the json query's 400 copies move RSS by **0.0 KB per entry** — the
  cost rides the query's SIZE, not the object count, and the control is what makes
  the cpp slope a reading. The count of interned entries is bounded by the number
  of distinct query texts and grammars a USER loads (`registerGrammar`/`loadGrammar`
  are user-initiated doors), never by tab count.
- **THE SETTINGS AND SESSION PAYLOADS, re-read on THIS tree** (`u2-cost-1.log`,
  `u2-cost-2-nogit.log`): a hand-written 17-field settings document = 389 bytes
  compact / 493 pretty, `QJsonDocument::fromJson` 2 µs; the 12-tab session payload
  (paths + caret + active flag + the docks' base64) = 1 065 bytes, `QSaveFile` write
  ≈ 47 µs, read+parse ≈ 20 µs; `QMainWindow::saveState()` for the real dock set =
  **184 bytes raw / 248 base64** — byte-identical to the gate opening's numbers, so
  the gate's 1 446-byte figure is the payload WITH more tabs, not a drift. A
  settings file and a session file are therefore NOT a cost axis at all; the cost
  axis of "restore a project" is the per-document language attach (and
  `openProject` itself reads 21 ms over this repo with the git face, 3–4 ms
  without — a run class).
- **THE OUTLIER FACE, recorded so nobody re-quotes it:** the FIRST run of
  `u2_ts_split` printed 487.25 / 506.28 ms for the cpp `query_new` (and 37.65 ms for
  the c one, which is 8× its own re-run). Two re-runs of the SAME binary land at
  64.11 / 60.81 ms and 4.59 / 5.36 ms. The single first figure is a one-off, it is
  NOT cited by anything, and the law it re-taught is the one from car D's close: an
  interleaved pair from ONE build, never a lone run.
- **ONE SCRATCH SIMPLIFICATION NAMED:** the fold-query cost for `c` and `json` in
  `u2-cost-7-attachsplit.log` was measured over the CPP node list (22 names), not
  over `kFoldC`/`kFoldJson`, so those two fold numbers are an UPPER BOUND, not the
  shipped number. The cpp fold number IS the shipped shape: `kFoldCpp`'s 22 names
  copied verbatim, and 20 of the 22 compose (json rejects all 22 → composed source
  EMPTY → `foldQuery_ = nullptr` → folding on the indent scan alone, which is also
  a witness that `composeFoldQuery`'s grammar filter works).

**THE OWNER'S ANSWERS (2026-12-01), AS DATA — every one taken in Russian with a
worked example and the price of each option (the U1 process law re-spent; this time
the set landed first try):**

1. **SAVE — THE IDE DOES WRITE THE FILE, behind one explicit act.** Face A of the
   question was taken: a user-requested save writes the tab's own file (atomic
   through `QSaveFile`), the tab goes clean, and every failure refuses BY NAME with
   a `save-`-prefixed vocabulary (the I5 base / I6 rename vocabulary law: the
   pairing's refusals were `rename-`-prefixed for exactly this reason, so the
   save's never masquerade as base or rename refusals). **NO autosave, ever**; the
   read-only stance is about the VCS face and about never writing silently, and a
   save is neither. Also confirmed from catch #6's own prescription: `markSaved()`
   right after the load (NO API widening — `CodeDocument::markSaved()` is already
   PUBLIC, the app reaches it through `document()`, which the app already calls)
   and the tab's dirty marker. The CHORD is allowed this time: the view's frozen
   table binds NO `Key_S` EVER (grep witness: zero `Qt::Key_S` case labels in
   `CodeEditor.cpp`), so `Ctrl+S` is mask-free — and the audit runs as a LEG with
   its negative control (a bare `s` MUST type, the I5 Alt+J/Alt+K shape). The I5
   "no chord for a destructive act" precedent is NOT copied here by habit: a save
   is a constructive act, and the pin asserts the chord's PRESENCE as data, the way
   I5 pinned revert's ABSENCE as data.
2. **SESSION RESTORE IS EAGER + the per-language cache.** THE CORRECTION, RECORDED
   AT THE SITE (the live-record exception, the U1 wording-correction shape): the
   owner's first answer at this opening was "лениво" (lazy), and it was given
   BEFORE the residual was measured. Measured, lazy buys **2.5–3.1 ms/tab** on top
   of the cache — and its price is a new face to pin ("what does a restored tab
   show before its first focus"). The owner then took the recommendation to go
   EAGER + cache. The second answer WINS, the reason is the number above, and the
   consequence is named rather than smoothed: there is no lazy face, no placeholder
   tab state, and no extra pin; 12 cpp tabs ≈ 0.89 s today becomes ≈ 0.15–0.25 s
   with the cache (the after-number must be RE-MEASURED at the machine's close,
   never written down from this prediction).
3. **SESSION SHAPE:** home = `.qmn/session.json` at the project root (the gate's
   law rides — the STATUS FACE KNOWS ITS OWN FILE AND DOES NOT PAINT IT, never
   gitignore magic); content = tabs (path + caret + the active flag) +
   `QMainWindow::saveState()`; write triggers = **window close and project switch,
   NO timer** — so the constant the gate opening pre-named, `kSessionWriteDebounceMs`,
   DOES NOT EXIST in this car, and the record says so plainly instead of quietly
   dropping it (fewer faces: no debounce to wait on, so catch #4's "wait on a
   debounce through its own face" law has nothing to govern here); cap
   `kSessionMaxTabs = 16` as a NAMED class constant a test can name, chosen from
   the post-cache curve — **measured at U2-1's close at 9.3–9.6 ms per tab at the
   whole IDE door** (one compile amortized across the tabs); the opening wrote
   "~3 ms/tab attach + a ~1 KB file" there, a PRE-fix estimate, and that correction
   rides U2-1's commit instead of a silent rewrite — with the excess COUNTED
   AND SHOWN (the I4/I5/I6 skip-face law).
4. **SETTINGS CHAIN (the precedence table AS DATA, before any code):**
   | layer | face when absent | face when malformed |
   |---|---|---|
   | view defaults (`CodeEditorOptions`) | never absent — the floor | n/a |
   | app file, ONE path: `$XDG_CONFIG_HOME/qmn-ide-demo/settings.json` (no `/etc/xdg` fallback, no second name) | **not an error, no message** (the `lsp.json` posture) | loud refusal BY NAME, run on the layers below |
   | project `.qmn/settings.json` (the ONE config door's home: tree root + workspace root, the `tasks.json`/`lsp.json` layout precedent) | not an error, no message | loud refusal BY NAME, run on the layers below |
   | an explicit `--settings <file>` CLI door | the ask is impossible → LOUD, exit nonzero (the `--git-report` posture: 0 = the thing RAN, nonzero = the ask was impossible) | refusal BY NAME |
   A malformed settings file REFUSES LOUDLY (the `tasks.json` posture, NOT `lsp.json`'s silence) because a settings file is written by a HUMAN, and silently ignoring a typo in a human's file is the invention this gate refuses. **All 16 `EditorSettings` fields get a lever** — including the font pair, `themePreset` and `readOnly` — because `EditorSettings` IS the app's editor template and a partial file would be a second vocabulary. Project settings apply to ALL open editors AND to editors opened later (the law the gate opening wrote; `applySettings` costs 5–46 µs for all 16 fields over 12 live editors, and the font half is 6–9 µs/editor once the first re-measure settles: `u2-cost-1.log` reads 4 362–5 874 µs for the FIRST font apply and 6–9 µs for later ones — the first apply is a cold-fontDatabase cost, named, not a budget).
5. **THE LANGUAGE ENTITY — THE OWNER'S AMENDED SHAPE, quoted meaning verbatim:**
   *"в реестре не объекты языков, а фабрики классов языков; парсинг query происходит
   при инстанцировании объекта класса (в конструкторе), по необходимости, лениво."*
   THE OWNER ALSO NOTED HE HAD PROPOSED THIS EARLIER; THE TREE CARRIES NO SUCH
   RECORD — searched `PLAN.md`, `PLAN-archive.md`, `AGENTS.md` for a language-entity
   proposal (the nearest neighbours are M23's language-scoped properties,
   `PLAN-archive.md`'s M23 block, and the post-1.8.0 runtime-extensible grammar
   registry). So this record OPENS the entity as an owner decision at this car and
   does not pretend it was written down. What the search DID find is the reason the
   entity is needed by work, not by taste: "the language" today lives in FOUR homes
   with nothing joining them — (i) the view's registry entry (`LangEntry`: grammar
   function, query TEXT, `foldNodes`, role overrides), (ii) `LanguageProperties`
   (one per id per VIEW, M23), (iii) the glue's suffix→language map
   (`ProjectSession::languageForSuffix`, fed by the built-in table and
   `.qmn/lsp.json`'s `languages` block), (iv) NOTHING app-side. And the cost axis
   the measurement found is per-LANGUAGE work with no per-language home.

**THE DESIGN ANSWER 5 FORCES — named BEFORE code, so the machine has a contract:**

- An internal `Language` object (view-layer, **NOT public, NOT bound, NOT in the
  wheel, NOT in an app header** — the public surface of this car is ZERO): the
  `TSLanguage*`, the COMPILED highlights `TSQuery*`, the COMPILED fold `TSQuery*`
  (may be null), the capture-name→kind table, and the compiled predicates. It is
  IMMUTABLE after construction, and its constructor is the only place the query
  parse happens (the owner's answer to the letter).
- The registry holds **FACTORIES, not objects** (the owner's word): per id, the
  entry data + a creator. An object is instantiated ON DEMAND, the first time an
  engine asks for that language, and is then SHARED read-only by every engine of
  that language. `TSQuery` is immutable in tree-sitter (every cursor call takes a
  separate `TSQueryCursor`), so sharing is legal; the MUTABLE half — parser, tree,
  viewport windows, folds, spans, dirty bits — stays per engine, exactly today's
  split, and NO engine ever mutates the shared object.
- **INTERNING, because otherwise a color knob would cost a compile.** A role
  override (`setCaptureRole`) does NOT change the query text, so recompiling the
  53–61 ms query for it would be a lie about cost. So the compiled queries are
  interned by **(`TSLanguage*`, query-text bytes)** and reused across generations,
  while the per-entry parts (kind table, predicates, fold-node list) are rebuilt —
  measured 0.000 ms and 0.04 ms. This is the owner's "по необходимости, лениво"
  spent at the exact place it bites: a parse happens only for a NEW query TEXT or a
  NEW grammar, never for a color change, never for a language nobody opens, and
  never per document.
- **LIFETIME: never-delete** for interned compiled queries and for a superseded
  `Language` object. Chosen over refcount for two measured reasons: live engines
  hold raw pointers (a refcount would need a pin question no consumer asked), and
  the retained cost is **~14–16 KB per interned query** with the count bounded by
  user-initiated grammar loads — the same stance the registry already carries for
  grammar libraries ("loaded grammar libraries are NEVER unloaded"). The leak shape
  is RECORDED as a shape, not smoothed: it is a bounded, user-initiated retention,
  and the alternative's price is a lifetime contract with no consumer ask.
- **SINGLE-THREADED ASSUMPTION, named at the site:** the view layer has no threads
  today; a shared `Language` across threads would be a NEW question, not this car's.
- **THE PINS THIS CONTRACT OWES** (each one a mutation control with teeth): after
  `loadGrammar`/`registerGrammar` (a NEW query text) the live tabs re-color and the
  NEW query is what paints — the control is a grammar whose query colors something
  differently, and the wrong half SHOUTS; after `setCaptureRole` the live tabs
  re-color with **NO recompile** (the cost face IS the pin — a color knob that
  costs 50 ms is the defect this internment exists to refuse); after
  `unregisterGrammar` the language drops and the tab goes plain text (the shipped
  face, unchanged); a document that never names a language compiles NOTHING (the
  json-never-opened face, and the reason the factory, not the object, is what the
  registry seeds).

**MACHINES (ordered; U2-1 goes FIRST because the session cap is picked from the
post-cache curve — a cap chosen before the fix would freeze a number about a cost
this car removes):**

- **U2-1 — the language factory registry** (view-internal): the `Language` object,
  the factory table, lazy instantiation, interning by (`TSLanguage*`, text), the
  never-delete lifetime. DoD: the per-language totals from THIS record re-measured
  through the SAME scratch route (a named before/after PAIR from one tree at the
  machine's close — 12 cpp tabs ≈ 0.89 s before, and the after number is read off
  the run, not predicted); the pins above with teeth; `tst_codeeditor` grows the
  role-override-without-recompile and re-color-after-`loadGrammar` legs; ZERO public
  change, so the codegen audit is expected BYTE-IDENTICAL (the I5 shape: the
  rejected-FUNCTION set must not move by one line, and the audit read BOTH ways is
  what proves that).
  **U2-1 CLOSED 2026-12-01 (the view half only — `HighlightEngine.{hpp,cpp}` + one
  `tst_codeeditor` slot; the full record rode the machine's commit message; the
  stamps here are the ones the next car reads):**
  - **THE SHAPE AS SHIPPED:** `LangEntry` IS the factory record (recipe: grammar
    pointer + query TEXT + fold node names + role overrides + a PRODUCT POINTER that
    is null until an engine asks); `HighlightEngine::Language` is the compiled
    IMMUTABLE half whose CONSTRUCTOR is the parse (the owner's words quoted at the
    site); `internQuery` keys compiled queries by (`TSLanguage*`, source bytes) and
    NOTHING is ever freed; `applyQueries` now only RE-ADOPTS — two interned
    pointers plus two copies (the capture-kind table and the pattern predicates stay
    per-engine). **A STRUCTURAL FACT the diff makes visible: the layer now has ONE
    `ts_query_new` call site and ZERO `ts_query_delete` sites** — the never-delete
    stance is a property of the code, not a comment. The product is per LANGUAGE ID
    (role overrides are per id), the compiled query is shared ACROSS ids by
    (grammar, text) — that split is what makes a role knob cost nothing.
  - **THE ORACLE:** `HighlightEngine::internedQueryCount()` — an internal seam (the
    header is NOT installed and NOT bound, so the wheel and the three copies are
    untouched), process-wide, NEVER resets, so every pin reads a DELTA around an
    action. It bumps once per `ts_query_new` EXECUTED; an interned hit never bumps,
    which is what gives the cost legs teeth.
  - **THE PAIR, INTERLEAVED, EACH SIDE LINKED AGAINST ITS OWN TREE** (the model-bench
    law: a worktree baseline at the machine's parent commit + alternating runs from
    one host, never "now vs a number in a file"):
    - the stage-split probe, `langUs/tab` over 12 cpp documents: **BEFORE
      62.9 / 60.7 / 70.9 / 61.6 ms, AFTER 5.4 / 5.7 / 5.9 / 5.2 ms** — and the FIRST
      document still pays the whole attach (**63.4–74.6 ms before, 61.5–70.6 ms
      after**, four runs each): laziness means someone pays, exactly once per
      (language, query text).
    - the IDE's OWN door (`IdeWindow::openFile`, 12 real cpp files of this repo, the
      git face riding both sides — car I5 is in both trees): **BEFORE 813 / 880 /
      852 ms = 67.8 / 73.3 / 71.0 ms per tab, AFTER 112 / 114 / 115 ms = 9.3 / 9.5 /
      9.6 ms per tab**. The opening's DoD witness ("≈ 0.89 s for 12 cpp tabs") is
      CONFIRMED by the before side.
    - **THE MEMORY FACE (VmHWM read at the site, at 12 cpp tabs): 83.4 / 83.8 / 83.6
      MB before vs 75.9 / 76.0 / 75.9 MB after — −7.5…−7.9 MB.** Read it exactly:
      that is TWELVE per-engine compiled query sets gone, NOT twelve interned
      entries; the opening's **~14–16 KB is the MARGINAL cost of one MORE interned
      entry in a warm process**, a different quantity, and conflating the two would
      be the invention this train refuses.
  - **THE CORRECTION THAT RIDES THIS COMMIT** (the live-record exception): the
    opening's `kSessionMaxTabs = 16` rationale wrote "(~3 ms/tab attach + a ~1 KB
    file)" BEFORE the fix existed. The post-cache curve, measured: **9.3–9.6 ms per
    tab at the whole IDE door** (one cpp compile amortized across the tabs) → a
    16-tab eager restore ≈ 150 ms, against ~1.1 s at the pre-fix cost. The cap VALUE
    stays 16 — it is the owner's answer — its justification now names the measured
    curve.
  - **THE CONTROL HARNESS: seven runs, six with teeth, one first reading VACUOUS AND
    NAMED.** C-V1 the product is kept across a recipe write; C-V2 the intern lookup
    never hits; C-V3 the grammar pointer drops out of the intern KEY; C-V4 the
    factory instantiates EAGERLY at registration; C-V5b the intern table is a
    throwaway; each shouts by name, and the unmuted baseline went green again after
    every one (residue greps clean). **C-V5 ("a null compile answer is not interned")
    read VACUOUS on its first run**, and the reason is a real one: two documents of
    the SAME id never reach the intern table a second time because the per-entry
    PRODUCT CACHE already answers them — so the pin was repaired, not the control
    retired: a RECIPE EDIT (which drops the product) is what forces the ask back to
    the table, that leg was added, and the re-run shouts.
  - **THE PIN DEFECT THE SLOT'S OWN FAILING LEG CAUGHT FIRST:** a registry write
    instantiates NOTHING (LEG 1's own laziness), so reading the counter right AFTER
    a `registerGrammar`/`setCaptureRole` is VACUOUS — the q2 leg failed against the
    real layer and said so. Every cost leg now forces the engine pass (`grab`/
    `highlightSpans`) BEFORE the counter read, and the slot's comment carries that
    ordering law for the next pin author.
  - **NOT CHANGED:** no public view API, so the codegen audit is EXPECTED
    BYTE-IDENTICAL at the car's close (read BOTH ways); no wheel, no three-copies
    edit, no shelf-literal change; no version literal moved at the machine (the
    close moves the pair + pydemo's fourth together); ctest STAYS TEN entries at
    10/10 (this machine's tree ran 140.09 s and then 145.13 s — wall-clock, a run
    class, never a budget);
    `tst_codeeditor` grew **one slot, 41 assertions, 7 legs** (313 → **314 passed /
    0 failed / 2 skipped**, the 2 being the pre-existing X11-primary pair). The
    scratch probes, logs and the baseline worktree (now removed) live in
    `/tmp/opencode/`, never committed, never ctest.
  **THE OPEN MACHINE IS NOW U2-2 (the save face) — its DoD rides the bullet below,
  and catch #6 stays OPEN until this CAR closes (the I6 law).** **[CLOSED 2026-12-02 at
  the code half — the close block sits at the END of this machine's text, before the
  U2-3 bullet; read THAT for the vocabulary and the pins, never the guessed list.]**
- **U2-2 — the save face** (catch #6's answer): `markSaved()` right after every
  load, the tab's dirty marker, ONE save door + ONE palette row + `Ctrl+S` after
  the mask audit leg with its negative control, `save-`-prefixed refusals
  (permission, outside-project, vanished-file, unreadable-dir — the WHICH-kind
  truth, the I5/I6 vocabulary law; **ALL FOUR NAMES THIS BULLET GUESSED FELL OR
  WERE RENAMED at the machine, and the block below is the vocabulary the code can
  actually produce — read THAT, do not re-quote this list**), NO autosave, NO write on any other trigger
  (a task run NEVER saves a buffer — I4's law rides; the settings and session files
  are the ONLY other files this app ever writes, and only at their own doors).
  THE LEDGER CATCH #6 CLOSES AT THIS CAR'S CLOSE (the I6 law: a catch closes at the
  car, not at the machine), and the flip pair is pinned as a PAIR: the existing
  all-open-dirty pin flips to all-open-clean, named as the flip, never a silent
  edit of the old pin (the gate's risk #4). **THE CORRECTION THIS MACHINE FOUND AT
  ITS OWN START: there IS no existing all-open-dirty pin to flip — car I0…I6 never
  wrote one (grep: `tst_ide` has no `isModified` assertion at all). The pair is taken
  anyway, both sides in one slot, and the record below carries it.**
  **U2-2'S SIX SEMANTICS ANSWERS — ASKED AT THE MACHINE, 2026-12-02, IN RUSSIAN
  WITH WORKED EXAMPLES AND PER-OPTION PRICES, ALL SIX TAKEN AS RECOMMENDED; this
  block is written BEFORE any U2-2 code, because the opening record did not cover
  these faces and the machine found them:**
  1. **CLOSE REFUSES ON A DIRTY TAB, EVERYWHERE, AND THE ESCAPE IS NAMED.** Tab
     close (the `×` and `Ctrl+W`) refuses BY NAME (`close-dirty`) and closes
     NOTHING; a window close with any dirty tab is IGNORED (`closeEvent` refuses)
     with the dirty count named and shown (the I4/I5/I6 counted-face law). The ONE
     destructive escape is a palette row with **NO chord** — car I5's law for a
     destructive act (a door + a palette row, never a mistype away). Why not the
     lighter readings: closing and losing text is the one act this train refuses to
     do quietly; with U2-4 coming, a lost dirty buffer would also come back as the
     file's CLEAN text, which reads as "the editor ate my edit".
  2. **A SAVE INTO A VANISHED FILE WRITES, AND THE FACE CALLS IT A CREATE**
     (`save-created`, never `save-written`): a refusal (`save-vanished`) would leave
     the user holding edits with NO route out — there is no save-as door in v1. The
     create is bounded to a path the tab already read; the app never invents a path.
  3. **A CLEAN DOCUMENT DOES NOT WRITE.** `Ctrl+S` on an unmodified buffer is a
     NO-WRITE with its own face (`save-unchanged`, "писать нечего"); no mtime churn,
     and an external disk edit is never silently clobbered by a reflex keystroke.
  4. **NO DISK-CONFLICT FACE AT ALL** — no stat at load, no mtime/size compare at
     save, and NO `save-changed-on-disk` name. Recorded with the reason the owner
     took it for: an mtime compare LIES (a build touching a file with identical
     content refuses a real save), and a refusal with no escape door is a trap. If
     the protection is ever wanted, it comes as refusal PLUS an explicit "write
     over the disk version" palette row — the I5 destructive-act shape — not as a
     bare no.
  5. **THE DIRTY MARKER IS A `● ` PREFIX ON THE TAB LABEL** (`● main.cpp`, clean =
     `main.cpp`), pinned as DATA through a read door, not by a screenshot.
  6. **THE SAVE NEVER RIDES `LspHub::saveDocument`.** The IDE's save is a DISK act:
     write, then `CodeDocument::markSaved()` directly. The hub door sends `didSave`,
     re-arms the pull-diagnostics feed, AND runs the `willSaveWaitUntil` round trip
     whose REPLY EDITS THE DOCUMENT — asynchronously, i.e. possibly AFTER our bytes
     are on disk, splitting buffer from file and making the tab dirty again. A
     server edit nobody asked for is car I3's refused class ("v1 never runs a
     server's arbitrary will"). The server already holds every keystroke through
     `didChange`, so nothing is lost by not sending `didSave`; `tst_lsp` keeps
     pinning that door's own semantics at the shelf. **The consequence is named, not
     hidden: the IDE never gets "re-pull diagnostics after a save".**
  **THE REFUSAL/OUTCOME VOCABULARY, BUILT FROM A MEASUREMENT** (every name a real
  path; the sentence built in ONE place — the I5 one-face-builder law; the NAME read
  back for the pin, the sentence for the human). Outcomes `save-written` /
  `save-created` / `save-unchanged`; refusals `save-no-tab` (no current editor, or no
  path on its tab), `save-readonly` (the view is under the M19 read-only LOCK — the app
  refuses to write around its own lock rather than invent a bypass), and the four
  write-side names keyed by **STAGE plus Qt's kind** — because the SAME Qt kind means a
  DIFFERENT truth on the two sides of the write: `save-open-failed` (open-side
  `OpenError`: the target's directory is gone or unusable — "No such file or directory",
  "Permission denied", "Not a directory"), `save-target-unwritable` (open-side
  `WriteError`: the EXISTING target refuses — a read-only file, a directory standing at
  the path), `save-rename-failed` (commit-side `RenameError`: the bytes were handed over
  and the final atomic rename lost), `save-commit-failed` (commit-side anything else —
  the measured face there is `UnspecifiedError` with Qt's own sentence reading literally
  "Unknown error", which is exactly why the app claims no more than the system can
  state). Close side: `close-dirty` (the guarded tab door + the window close, WITH the
  dirty count) and `close-discarded` (the palette's named escape RAN — a destruction
  nobody writes down is the class of invention this car refuses).
  **THE MEASUREMENT, AND THE FOUR NAMES IT CHANGED — RECORDED AT THE SITE.** A scratch
  probe over Qt 6.12's `QSaveFile` (uid 1000, NEVER root, so a chmod actually bites and
  a permission face is a fact and not a fake pass; `/tmp/opencode/savefile_probe*.cpp`,
  never committed, never ctest) walked the paths the IDE can reach and read WHICH kind
  Qt reports AT THE STAGE that failed. (1) **`save-permission` DROPS: the enum kind Qt
  spells `PermissionsError` NEVER APPEARS on any of these paths** — a non-writable
  DIRECTORY answers `OpenError`, a read-only FILE answers `WriteError` — so the opening's
  name had NO PRODUCER, the same law that dropped `save-outside-project` (a name no code
  produces is a name the vocabulary invented). The truth is not lost: Qt's own "Permission
  denied" / "Existing file … is not writable" sentence rides the evidence half.
  (2) The opening's `unreadable-dir`/`save-dir-missing` became `save-open-failed` — the
  app sees an OPEN failure, not a verdict ABOUT the directory. (3) `save-vanished`
  dropped, answer 2 above took the create. (4) The opening put "the path became a
  directory" on the RENAME side; the measurement says it answers at OPEN with
  `WriteError` ("Filename refers to a directory"), so it wears `save-target-unwritable`.
  TWO facts the code's claims now rest on: **a REFUSED write leaves the target
  BYTE-INTACT** (a read-only file holding 15 bytes of real content was still 15 bytes of
  the SAME content after the failed `open` and after the object was destroyed — the
  atomic-write claim in the code comment has a witness; and the probe leg that first
  "found" an emptied file was the probe's OWN fixture: a `\n` written as a RAW newline
  inside an `sh -c` string SPLITS the command mid-quote and pins NOTHING (a dying pin
  blaming the layer while the layer is innocent — the I6 fixture lesson, re-paid), and
  **the target's own directory CAN vanish mid-save** —
  `QSaveFile` buffers and creates no temp entry at `open` time (a listing during an open
  save showed NO entries and the `rmdir` then succeeded), after which the commit answers
  `RenameError` — so the mid-save ghost does not LIE about the bytes, it REFUSES, and it
  refuses by a NAME. **SKIP HONESTY ON THE TWO COMMIT-SIDE NAMES:** `save-rename-failed` and
  `save-commit-failed` are reachable at the LAYER (the probe forced the race with a
  `mkdir`/`rmdir`/`chmod` inside the open→commit window) and NOT through the app's door,
  because that window is ONE synchronous call no test can interrupt. The table maps them,
  the probe pinned the kinds, no ctest leg pretends to reach them, and each of the six
  door-reachable faces gets its own leg.
  **THE FLIP PAIR, NAMED AS A PAIR (the gate's risk #4).** The opening prescribed
  that `tst_ide` pin all-open-dirty BEFORE the fix — **that pin was never written by
  any car I0…I6** (searched: `tst_ide` has no `isModified` pin at all), and the
  record says so plainly instead of pretending a pin flips. The pair is taken at the
  same tree, both sides pinnable together: the BEFORE face pinned at the VIEW layer
  (`tst_codeeditor::documentModifiedLifecycleIsMarkSavedBounded` — a `setPlainText`
  DOES leave the document modified, which IS the mechanism catch #6 named) plus a
  new `tst_ide` leg that pins the raw mechanism at the app door (a bare
  `CodeEditor::setPlainText` on a fresh editor reports modified — the defect's
  engine), and the AFTER face pinned in the SAME slot: every tab the IDE opens
  through `openFile` reports `isModified() == false` and carries NO `● ` prefix.
  Removing the app's `markSaved()` kills the after leg; stopping the view's replace
  trio kills the before leg — so neither half can go vacuous.
  **U2-2 CLOSED 2026-12-02 (the code half — the app's save face, the close guards,
  the eight new `tst_ide` slots and the control runs). No version literal moved (the
  pair + pydemo's fourth move at the CAR's close), ctest STAYS TEN entries, NO public
  view API was touched so the three binding copies and the shelf literal are untouched
  and the close's codegen audit is EXPECTED BYTE-IDENTICAL.**
  **THE FACE SET, AS DATA.** `tst_ide::u2GVocabularyIsData…` scans the app TU's CODE
  lines (comment halves stripped — the comments are where the car EXPLAINS its
  vocabulary) and asserts SET EQUALITY against the pinned vocabulary: three palette
  row ids, three outcomes, **five save refusals** (no-tab, readonly, and the FIVE
  stage+kind write names — `save-open-failed`/`save-target-unwritable` on the OPEN
  side, `save-rename-failed`/`save-write-failed`/`save-commit-failed` on the COMMIT
  side; the header carries the Qt kind behind each), two close faces. THE OPENING
  SPOKE OF "FOUR" WRITE-SIDE NAMES before the measurement split the commit side by
  kind — the count the code can produce is FIVE, and the record reads the FIVE.
  THE SKIP-HONESTY HALF, recorded at the door's own declaration: FOUR of the write
  names are reachable through the app's door and each has its own leg;
  `save-rename-failed` and `save-commit-failed` are pinned at the LAYER by a
  forced-race probe and are NOT reachable through the door — one synchronous
  QSaveFile call cannot lose a race against itself. It is a
  two-sided pin (a NEW name and a DROPPED name both fail it), and both directions
  have teeth: **C-S11** puts the dropped `save-permission` back in the code and the
  pin shouts; **C-S13** renames a shipped name and the pin shouts with BOTH halves
  (missing AND extra), which is what proves the equality is an equality and not a
  one-way presence scan. The six ghost names the scan forbids (`save-permission`,
  `save-dir-missing`, `save-unreadable-dir`, `save-vanished`,
  `save-outside-project`, `save-changed-on-disk`) are absent from the code — the
  first four fell to the measurement or to the owner's answers, the last two were
  never on the list because answer 4 took the no-stat/no-compare design.
  **THE DOOR'S RETURN CONTRACT, pinned in u2H because the two readings differ and the
  bool alone cannot tell them apart:** `false` means the ask FAILED and the stored
  face names WHY; an ask that needed NO writing (`save-unchanged`) returns TRUE with
  its own NAME — it is the truth, not a soft failure. A caller that wants the KIND
  reads `saveFace()`/`closeFace()`, never the bool (the M19 read-only door's own
  posture: the door reports, the face carries the meaning).
  **THE LINE-ENDING FACE THIS MACHINE OPENED AND DID NOT SMOOTH (a named non-fix).**
  The loader folds CRLF/CR to LF (car I0's `normalizeLineEndings`), and
  `markSaved()` at load asserts the SEMANTIC content, not a byte identity with the
  disk — so a CRLF file opens CLEAN with an LF buffer, `save-unchanged` refuses to
  write, and the disk keeps every `\r`; then the user edits ONE line and the first
  real save rewrites EVERY ending in the file. **That is pinned as the face (u2H),
  not hidden**: it is the exact consequence of answers 3 and 4 taken together, and
  the honest absence is that NOTHING in this app knows a document's original line
  endings — the view's buffer has no such notion, and NO settings lever exists for
  it. A real line-ending face (preserve / convert / ask) is a FUTURE car's semantics
  question; U2-3 gets no such lever and this record is the place that absence is
  written down, so the settings vocabulary does not accidentally claim it.
  **THE FOLD GOT ITS FIRST TEETH AT THE APP DOOR, and it corrected MY reading.** Car
  I5 pinned the fold for the git BASE blob against the loader's fold; NO `tst_ide`
  leg ever pinned it through the app's own load door, nine cars after it landed. Two
  facts, both now pins: the fold's ORDER is load-bearing (CRLF pairs first, lone CR
  second — swap them and every CRLF splits twice: **C-S18** does exactly that and the
  line-count pins jump), and a trailing CRLF pair costs ONE line, not two (my first
  draft expected a phantom empty last line; the scratch fold probe showed the buffer
  was right and my reading wrong — recorded because the next pin author inherits the
  arithmetic: the core's rule is newlines + 1, and u2H's blank-line fixture is the
  witness that the fold never DELETES a real break). **C-S19** deletes the lone-CR
  half and the mixed CR file reaches the buffer with its CRs intact.
  **THE CLOSE GUARD DOES NOT REACH THE HEADLESS SMOKE EXIT, and that is pinned by
  the RITUAL, not assumed:** `--exit-after-ms` runs `QApplication::quit()`, which ends
  the event loop and destroys windows through Qt's own shutdown — `closeEvent` never
  fires on that route, so the smoke door cannot be held shut by a dirty tab (the
  guard is about a USER asking a window to close). The live run re-ran green over a
  scratch project after the guards landed: exit 0, 0.72 s wall-clock (a run class,
  never a budget). THE CLI TOOK NO NEW OPTION at this machine — a `--save` flag would
  be a WRITE TRIGGER on a route nobody asked for, and the machine's own "no write on
  any other trigger" law refuses it.
  **THE ENVIRONMENT CANNOT BYPASS THE WRITE-SIDE FIXTURES.** u2D MEASURES whether DAC
  bites on this host (`QFile::setPermissions(…, ReadOwner)` then a real `open`) and
  asserts in BOTH branches: where it bites, `save-target-unwritable` + the
  byte-intact-and-size-unchanged witness; where it does not (CI's archlinux job runs
  **as root**), the leg pins the environment's TRUTH — the save lands — instead of
  pretending a refusal happened. The fixture that bites for root AND uid 1000 is a
  DIRECTORY standing at the target path, which is also the measurement that refuted
  the opening's guess that "the path became a directory" is a rename-side face.
  **THE FLIP PAIR, both halves in u2A** (the record above already carries the
  correction: there was no all-open-dirty pin to flip). BEFORE: a bare
  `CodeEditor::setPlainText` leaves the document modified — catch #6's engine — and
  **C-S14** (the view's replace trio refusing to mark modified) kills THAT leg, while
  **C-S1** (the app's `markSaved()` at load removed) kills the AFTER leg: neither
  half can go vacuous on the other's back.
  **THE MARKER IS ONE BUILDER, AND ITS WIRING IS SEPARATELY PINNED.** `● ` is written
  by exactly ONE label builder off ONE path currency; **C-S5** (marker never shown)
  and **C-S20** (the document's `modificationChanged` no longer wired to the refresh)
  are different failures and both die — the second one pins the MARKER'S MOVEMENT,
  which a label-pin alone would not: with the connection gone the tab's label and the
  tab's truth drift apart mid-session and only a save pulls them back together.
  **THE CLOSE GUARDS**, answer 1: the `×` door, the `Ctrl+W` chord and the palette
  row all run through ONE guarded body (u2E pins all three routes refuse, and the
  count rides the face), the window's `closeEvent` ignores while ANY tab is dirty
  (u2E drives a real `QCloseEvent` and pins `isAccepted() == false`, then accepted
  once nothing dirty stands), and the escape is the palette row with NO chord, whose
  destruction is written down as `close-discarded` (**C-S15** silences the face,
  **C-S16** strips the name out of the sentence, **C-S12** makes the escape SAVE
  instead of discard — three different deaths of the same law). **C-S8** writes
  around the app's own M19 lock; **C-S6/C-S7** remove the two guards; **C-S2** makes
  a clean tab clobber the disk's foreign bytes; **C-S3** collapses the create face
  into the written face; **C-S4** sends an OPEN failure to the COMMIT half of the
  name; **C-S9** deletes the chord while the palette hint still claims it; **C-S10**
  gives the destructive escape a chord, dying on car I5's law-as-data.
  **TWO FACTS WORTH THEIR RECORD, found by probes and pins:** the tab strip is
  MOVABLE and `QTabBar::moveTab` carries `tabData` (the path) together with `tabText`
  (the label) — so a reordering cannot label a tab by another file's path, and U2-4's
  session order is whatever the user dragged, which that machine must treat as the
  session's shape, not as noise; and `QTest::keyClick` with NO modifier produces the
  LOWERCASE glyph, so every byte pin in these slots types lowercase ON PURPOSE — a
  pin expecting a capital it never sent pins the fixture, not the app (three legs
  tripped on this before the law was written down).
  **THE FIXTURE DEFECTS this machine paid for, each recorded because the next slot
  inherits it:** (1) a scratch python splice with a QUOTED heredoc writes `\n`
  literally but expands `\r` into a real CR — that is how a `writeFile(…,
  "a\rb\r\n")` fixture landed a 5-byte file whose escapes were half-real; the fold
  arithmetic mistake above was reading THAT fixture, and the probe settled it; (2)
  `QDir(path).rmdir(name)` takes a CHILD of `path`, not the directory's own name;
  (3) `QCloseEvent` has `isAccepted()`, not `accepted()`; (4) a value-returning test
  helper cannot hold a `QVERIFY` (the same trap car I0 spelled for `writeFile`, walked
  into again while adding `readFileText`, and the repair is a NAMED unreadable face
  — `<unreadable:…>` — never a silent empty string a byte pin would pass on).
  **THE CONTROLS, 20 RUNS, 20 WITH TEETH, ZERO RETIRED AS VACUOUS**, in two batches
  (`/tmp/opencode/u2v-controls-run1-C-S1-17.log` = 17 runs; `u2v-controls-2.log` = the
  FULL 20-run re-run after u2H's two fold controls landed — scratch harness, never
  committed, never ctest): the anchor-hit
  assertion (`hits == 1`) ran before every patch, the pre- and post-baselines were
  GREEN (81 then 82 passed / 0 failed), and every mutation is reverted by a targeted
  patch. THE RESIDUE GREP NEEDS ITS READING RECORDED: it flagged TWO lines in
  `IdeWindow.cpp` — both are COMMENTS in the mapping that explain WHY
  `save-permission` does not exist, which is the class of text the car deliberately
  keeps, and u2G's own comment-stripping scan is what proves the CODE carries no such
  name. The harness's naive grep is the wrong instrument for that claim; the pin is
  the right one, and the record says which instrument proves what.
- **U2-3 — the settings chain**: the two readers + the precedence table above as
  CODE with the table's faces pinned row by row (an absent file: silence; a
  malformed file: the NAME; a `--settings` file asked and missing: LOUD, exit
  nonzero), unknown keys refused by name (NOT passed through silently — the
  tasks.json posture), the 16 fields as the whole vocabulary, the apply-to-ALL-open-
  editors-and-every-later-one law (measured cost above), `XDG_CONFIG_HOME` swapped
  and RESTORED before any further claim (car I5's PATH-swap law, negative control
  included, because `QTEST_MAIN` runs every slot in ONE process), and NO settings
  file ever written silently by the IDE (the never-write law, the `.clangd` law's
  posture, pinned as an absence: the scratch tree stays byte-unchanged after every
  ask).
  **U2-3 OPENED 2026-12-02 — THE SETTINGS CHAIN. THE OPENING OF THIS CAR ALREADY
  ANSWERED ITS BIG STRUCTURAL QUESTIONS (answer 4 of the car opening: the precedence
  table AS DATA, the ONE app path, the `.qmn/settings.json` home, the LOUD
  malformed-file posture, the 16 fields as the whole vocabulary, apply-to-all-open-
  and-every-later-one). What this MACHINE'S opening record adds is the face work the
  car opening could not see, and it is written BEFORE any U2-3 code, with the six
  questions it found put to the OWNER (in the owner's language, with worked examples
  and the price of every option) — NO U2-3 CODE IS WRITTEN UNTIL THOSE ANSWERS LAND,
  and the answers will be stamped into THIS block at the site, not into a new one.**

  **WHAT THE OPENING PROBE MEASURED FIRST (scratch `u23_settings_probe.cpp` +
  `u23-settings-probe-final.log` + the earlier `u23-settings-probe-1..5.log`, never
  committed, never ctest — the settings face is NOT a cost axis, and the numbers say
  so):** a 16-key settings document is **577 bytes**, reads off disk in **~10–20 µs**
  (first round) settling to **~6–10 µs**, parses in **~4–10 µs**, and
  `applySettings` over **12 live editors** costs **~7–9 µs** warm (the FIRST apply in
  a process is **220–500 µs** — the cold-fontDatabase cost the car opening already
  named, and it is named, not a budget), i.e. **~0.6–0.8 µs per editor**; the
  `collectSettings` read-back over the same 12 editors is **~1.3–2.4 µs**; a
  3-key sample file is 114 bytes compact / 169 pretty. **So the whole chain (read +
  parse + apply to a live window) is well under a tenth of a millisecond, and NO cap
  on the settings file needs a number from a cost curve** — unlike I4/I5/I6's caps,
  which were each picked from a measurement. THE CAP THAT SETTINGS DOES NEED is a
  reading, not a cost: Q1 below is about WHERE a defect stops the read, and the answer
  decides what a face means, not what it costs.

  **THE FACTS THE FACE DESIGN RESTS ON, all measured, none borrowed:**
  - **The shipped font recipe resolves to the GENERIC family name `monospace`**
    (`demoDefaultCodeFont()` reports family `[monospace]`, `pixelSize` 14,
    `hintingPreference` `PreferNoHinting`(=1), and `QFontDatabase::systemFont(FixedFont)`
    on this host is also `monospace`) — so the per-machine-family fear the car opening
    did not name **does not bite on this host**, and the file can carry a family
    without stranding a user's tree on another box.
  - **`QFont::operator==` is load-bearing TODAY** (the demo's
    `defaultSettingsMirrorFreshEditorDefaults` tripwire compares `EditorSettings`
    against a fresh editor's live `options()`/`theme()`, and `EditorSettings` has a
    defaulted `operator==` that walks `QFont::operator==`), and the probe found its
    seam: a font rebuilt as **system-fixed + 14px + PreferNoHinting IS
    definition-equal** to `demoDefaultCodeFont()` (YES), while the same three knobs
    built from a **LITERAL family string** are **NOT** (`QFont("monospace") != the
    system-font definition — the resolved system font carries resolution state that
    `operator==` compares). THE FACE THAT FOLLOWS, written before code: a settings
    file with NO `family` key must rebuild its font as `systemFont(FixedFont)` +
    pixelSize + hinting (definition-equal to the shipped recipe, so a font-less file
    keeps the drift tripwire honest), and a file that NAMES a family produces an
    EXPLICIT, different definition — at which point any "settings mirror the
    defaults" pin must compare **KNOBS** (`family()` / `pixelSize()` /
    `hintingPreference()`), never `operator==`, and the tripwire's existing
    `operator==` reading must not be silently weakened to make a new pin pass.
    **THE PIN THIS OBLIGES:** a leg that arms a font through the file and reads the
    KNOB back, plus a leg that pins the font-less path as DEFINITION-equal, plus a
    leg pinning the family-NAMED path as NOT-definition-equal but knob-equal — the
    three readings are three different faces and a pin of one is not a pin of the
    others.
  - **JSON's own face, measured:** `QJsonValue` has **NO int type** (`isDouble` for
    everything numeric — so `longLineRulerColumn: 80` and `zoomFactor: 1.0` are the
    same JSON kind, and an integer field's "is it a whole number" check is the
    reader's arithmetic, not a type check); a **DUPLICATE key has no face at all**
    (`"duplicate": 1, "duplicate": 2` yields ONE key holding the LAST value — so a
    hand-edited file can silently lose a field and NO parse error exists to catch it;
    this is the settings-specific reading the car opening's malformed posture does
    not cover, and Q1's answer decides whether the reader may refuse on a duplicate
    or is forbidden to invent a face Qt does not have).
  - **`tasks.json`'s existing posture, read BACK at the site (the precedent Q1
    argues from):** a parse failure or a non-object root refuses LOUDLY and names the
    FILE; a structural defect inside refuses through ONE shape that CLEARS the
    registry — "a half-registry of tasks is the lie a silent partial read tells" —
    while **unknown KEYS are IGNORED**, and the ONE inside-value refusal the code
    actually has is the **matcher NAME** (`the MATCHER IS NAMED, NEVER CONFIGURED
    INLINE`, an unknown name refuses through the task's own face, not the config's).
    So car U2's opening sentence "unknown keys refused by name (NOT passed through
    silently — the tasks.json posture)" **names a DIVERGENCE from tasks.json, not a
    copy of it**, and the divergence is deliberate (a settings key is vocabulary a
    human typed; a tasks.json extra key may belong to another tool). **THE DIVERGENCE
    IS RECORDED AS A DIVERGENCE, and Q1 asks the owner to take it knowingly.**

  **THE INTERACTION WITH U0'S LIVE KNOB, named before code because it is the one
  place two writers meet:** `inlayHintsMode` is BOTH a settings field (U2-3's lever)
  and a palette CYCLE row U0 shipped (a live act that changes the mode NOW, no file
  involved). The law the record writes: **the file's value is the TEMPLATE, the
  palette row is a live act ON TOP of it** — a re-read of the settings chain
  overwrites the live mode with the file's value, and that is the honest face, not a
  bug to smooth (and the reverse never happens: a live cycle NEVER writes the file,
  U0's never-write law rides whole).

  **THE SIX QUESTIONS PUT TO THE OWNER 2026-12-02 (RUSSIAN, worked examples, the
  price of each option, a recommendation on every one — the owner-question law this
  car already paid for once):**
  1. whole-file refusal vs per-field refusal for a human-written settings file
     (the half-registry law's reach — RECOMMENDED: whole-file refusal, and
     `tasks.json` cited as the precedent the IDE already froze);
  2. unknown key = a whole-file refusal by NAME (the car opening's word, a deliberate
     DIVERGENCE from tasks.json, which IGNORES unknown keys) vs ignore (RECOMMENDED:
     refuse, with the divergence taken knowingly);
  3. layer MERGE field-by-field (each layer contributes only the fields it names) vs
     whole-file layer override (RECOMMENDED: field-by-field — the whole-file reading
     would force a user to copy every setting into the project file to change one,
     the two-copies hazard; the refused-layer law stays independent: a REFUSED layer
     contributes NOTHING, which is not the same claim as a valid layer contributing
     all of it);
  4. WHEN the chain is read in a live window, and whether the re-read gets a palette
     row (RECOMMENDED: at the project-open door PLUS one re-read door as a palette
     row with NO chord; NEVER a watcher and NEVER a timer — the session's no-timer
     stance and I5's no-watcher stance spent on settings too, both CARRIED BY NAME);
  5. whether the CLI face modes (`--git-report`, `--task-*`) read the chain at all,
     and whether a settings refusal may touch their EXIT CODE (RECOMMENDED: read at
     the ONE project-open door, always — a mode that skips it is a second behavior of
     one door, the two-sources class — and the exit code STAYS the run's own, the
     refusal printed into the run's summary: the I4 exit-code law cuts BOTH ways, a
     wrapper that reports success for a failing build is a lie AND a settings typo is
     not the reason a report did not run);
  6. the KEY vocabulary and the font face (RECOMMENDED: 16 FLAT keys spelled exactly
     as the struct's field names, enums spelled exactly as the VIEW declares its
     enumerators (`On`/`Relative`/`BackgroundFrame`/`Always`/`WhileCtrl`/`Light`…) so
     there is no third spelling, `codeFont` as an object `{pixelSize, hinting,
     family?}` where an ABSENT `family` means the system fixed base — the choice the
     probe makes load-bearing above). THE PRICE NAMED, not hidden: these names are
     forever, and a rename is a user-file break — which the unknown-key refusal turns
     into a LOUD, NAMED face instead of a silent default, the very reason question 2's
     recommendation is refuse.
  **THE CODE WAS HELD UNTIL THESE ANSWERS LANDED — they arrived THE SAME DAY, 2026-12-02
  («Принимаю все 6 рекомендаций»), and the ANSWER SET is stamped at THIS site below.
  The hold is spent; the block below IS the contract, and the code that follows it is
  the machine's first code.**
  **THE OWNER ANSWERED ON 2026-12-02: «Принимаю все 6 рекомендаций» — ALL SIX TAKEN
  AS RECOMMENDED, stamped here at the block's own site, and THIS is the point where
  U2-3 code becomes legal.** The six, as law: (1) **WHOLE-FILE REFUSAL** — a settings
  file is read whole or contributes NOTHING, because a half-applied template is the
  same lie as a half-registry of tasks; (2) **AN UNKNOWN KEY REFUSES THE WHOLE FILE BY
  NAME** — the DIVERGENCE from `tasks.json` (which ignores unknown keys) is taken
  knowingly, recorded as a divergence; (3) **FIELD-BY-FIELD MERGE** — each layer
  contributes only the fields it names, and a REFUSED layer contributes nothing, which
  is a different claim from a valid layer contributing all of it; (4) **THE CHAIN IS
  READ AT THE PROJECT-OPEN DOOR PLUS ONE RE-READ DOOR as a palette row with NO CHORD**
  — never a watcher, never a timer (I5's no-watcher stance and this car's no-timer
  stance, both CARRIED BY NAME); (5) **THE CLI FACE MODES READ THE CHAIN AT THE SAME
  ONE DOOR** (a mode that skips it is a second behaviour of one door — the two-sources
  class) and **THE EXIT CODE STAYS THE RUN'S OWN**: a settings refusal is PRINTED into
  the run's summary, it never rewrites the exit code, because a settings typo is not
  the reason a report did not run — while an ASKED `--settings <file>` that does not
  exist makes the ask IMPOSSIBLE (loud, exit nonzero, the `--git-report` posture);
  (6) **THE KEY VOCABULARY IS THE STRUCT'S OWN 16 FIELD NAMES, FLAT**, enums spelled
  EXACTLY as the view declares their enumerators, and `codeFont` as
  `{pixelSize, hinting, family?}` where an ABSENT `family` means the system-fixed base
  — the names are forever, and refusal (2) is what turns a future rename into a LOUD
  NAMED face instead of a silent default.

  **THE MACHINE'S OWN FACE DECISIONS, MEASURED BEFORE CODE AND RECORDED AT THE SITE
  (the U2-2 pattern: a face the question set did not cover is measured, named and
  corrected at the site, with the fix riding the commit — probe 2 `u23_env_probe.cpp`
  + `u23-env-probe-1.log`, scratch, never committed, never ctest):**
  - **THE APP PATH WHEN `$XDG_CONFIG_HOME` IS UNSET** (the answer took ONE path and no
    fallback, but "unset" is a state a real desktop HAS, so the path is a face): the
    reading is `$XDG_CONFIG_HOME` when set, else **`$HOME/.config/qmn-ide-demo/
    settings.json`** (the XDG base the answer's single path implies, NOT a second
    search path), and if `$HOME` is uncomputable the app layer is SKIPPED with a NAMED
    reason. MEASURED: the hand-built fallback reads `/home/kai/.config/qmn-ide-demo/
    settings.json`, while **`QStandardPaths::standardLocations(ConfigLocation)` would
    answer `/home/kai/.config` + the application/organization name — a DIFFERENT
    location from the one the owner approved**, so the code hand-builds the path and
    the record names why Qt's helper is NOT used (using it would silently move the
    file out of the approved face).
  - **THE ENV SWAP IS REAL IN BOTH DIRECTIONS** (the I5 PATH-swap law spent on
    `XDG_CONFIG_HOME`): a `qputenv` in the test process IS visible to a `QProcess`
    child started with `QProcessEnvironment::systemEnvironment()` (measured: the child
    printed the swapped value), and after `qunsetenv` the same child prints `unset` —
    which is the NEGATIVE CONTROL that makes the restore a FACT and not a claim, and
    the pin must run it exactly like I5's PATH leg.
  - **JSON COERCION IS A TRAP THE READER MUST REFUSE:** `QJsonValue` has ONE numeric
    kind (`isDouble` for every number — measured `80`, `80.0` and `80.5` are the same
    kind, so an integer field's wholeness is the reader's arithmetic and NOT a type
    check: `fmod(80.5,1)=0.5` vs `fmod(80.0,1)=0`), and `toBool()`/`toInt()`/
    `toString()` **coerce silently** (`toBool()` returns false for a NUMBER and for a
    STRING; `toInt(-7)` on `80.5` answers -7, on a string answers -7) — so the reader
    tests the KIND it wants and never trusts a `toX()` fallback, or a file of the wrong
    shapes would "apply" as garbage. **`null`/array/object are just more wrong kinds**,
    measured as distinct readings, all refused by the same name.
  - **ENUM SPELLING IS EXACT, NOT CASE-INSENSITIVE:** `"Relative"` lands, `"relative"`
    and `"Fuzzy"` and `2` (a NUMBER where an enum name is expected) all refuse. Qt's
    own enum-name tables exist, but the file's vocabulary is the VIEW's enumerators, so
    the reader keeps its own name→value table and the tripwire pin ties that table to
    the enumerators, because a view enum RENAME that leaves the table behind is exactly
    the drift the demo's settings tripwire already refuses.
  - **A DUPLICATE KEY GETS NO REFUSAL NAME — and the ABSENCE is pinned** (measured:
    `"duplicate": 1, "duplicate": 2` parses with NO error and yields ONE key holding
    the LAST value — JSON has no duplicate face, and refusing on it would invent a face
    Qt does not hand out, the class of thing this gate refuses). What the reader owes
    instead is its OWN key set from the parsed object (`QJsonObject::keys()`), which is
    what refusal (2) scans: a duplicate is invisible to the product, recorded plainly
    rather than smoothed with a name the layer cannot honestly produce.
  **THE REFUSAL VOCABULARY, one prefix, as the rename-/save-/close- law requires**
  (a subsystem's faces never masquerade as another's): `settings-malformed-json`
  (parse error OR a non-object root — the two faces ONE name because both mean "not a
  settings document"), `settings-unknown-key` (naming the key and the FILE),
  `settings-bad-value` (naming the field and the reason: wrong kind, non-whole integer,
  out-of-range number, unknown enum name), `settings-unreadable` (a file that EXISTS
  but cannot be read — distinct from ABSENT, which is never an error for the two
  discovered layers), and `settings-missing-file` (an ASKED `--settings` path that does
  not exist — the ask-is-impossible face). **ABSENCE IS NOT AN ERROR for the app layer
  and the project layer** (the answer's table), so no `settings-absent` name exists,
  and NO name at all is the honest face for "the layer simply was not there" — a
  summary says which layers RAN.
  **THE CODE THAT FOLLOWS THIS RECORD** is the two readers + the merge + the apply law
  in `qmn_ide_app` (QtCore-only reader TUs, the `GitFace` precedent; the apply half
  rides the EXISTING `applySettings`/`collectSettings` doors — ZERO new view API, so
  the codegen audit stays EXPECTED BYTE-IDENTICAL), the project-open + re-read doors,
  ONE palette row (registry 25 → **26**, the count pins moving as data), the
  `--settings <file>` CLI option, and the pin set: every precedence row its own leg,
  the merge as data, the refusal names as data, the never-write-settings-file absence
  pin (the `.clangd` posture), the XDG swap-and-restore leg with its negative control,
  the three font readings (no-family = DEFINITION-equal to the shipped recipe,
  family-NAMED = knob-equal but NOT definition-equal, and the knob read-back), and the
  `readOnly` lever meeting U2-2's save guard (a `readOnly: true` project arms the M19
  lock on EVERY tab, and the save door already refuses against it by NAME).


- **U2-3 CLOSED 2026-12-02 (the code half — the settings chain reader, the window's
  layer doors, the CLI face modes, the nine new `tst_ide` slots and the control runs).
  No version literal moved (the pair + pydemo's fourth move at the CAR's close), ctest
  STAYS TEN entries, NO public view API was touched — the three binding copies, the
  typesystem and the shelf literal are untouched and the close's codegen audit stays
  EXPECTED BYTE-IDENTICAL — and the ONLY palette change is the append at row 25
  (registry 25 → **26**; every count pin across `tst_ide.cpp` moved as data, seven
  sites + the past-the-end boundary 25 → 26).**
  **THE CODE.** `src/app/SettingsChain.{hpp,cpp}` (QtCore ONLY, the `GitFace`
  precedent, the sixth app TU behind a `unique_ptr` fwd-decl in the window header):
  `read(projectSettingsPath, merged*, reports*)` walks the THREE layers in the
  precedence order — hand-built `$XDG_CONFIG_HOME/qmn-ide-demo/settings.json`
  (fallback `$HOME/.config/…` when XDG is UNSET **or RELATIVE**; `QStandardPaths`
  deliberately NOT used, it answers a different location than the approved face) →
  project `.qmn/settings.json` → the asked explicit path — and the window turns each
  `LayerReport` into a `SettingsLayerFace` behind fourteen read doors (status/refusal/
  reason(s)+count/path/fields-counted, the enum doors answering the FIRST/neutral
  value out of range). THE FLOOR IS NEVER RESTATED: `*merged = EditorSettings{}`, the
  same default-constructed template the demo's tripwire pins to a live editor. The
  16-field vocabulary lives in ONE `settingsFields()` table of std::function writers
  (`QMN_ENUM_PAIR(name, enumerator)` stringifies the enumerator — no third spelling
  anywhere), and the summary sentence is built in ONE place (the git chrome's
  two-sources defect is why). `IdeWindow::reloadSettings()` applies the template to
  EVERY OPEN TAB through the EXISTING `applySettings` door and `addEditorTab` applies
  it to each new tab (the TEMPLATE-then-live-act law comment at the site); the OUTPUT
  PANE is deliberately NOT in that loop — runner-owned app chrome, a second writer of
  its M19 lock is what the apply law refuses (pinned, not inferred). The CLI grows
  `--settings <file>` (option declared WITH its valueName — a value option without
  one becomes a boolean flag, and this exact defect turned the project dir into a
  second positional early in the drill), an up-front missing/empty check that answers
  exit 1 `the ask is impossible`, the chain summary printed when `settingsRefusalCount
  () > 0` in the interactive and `--task` modes, and UNCONDITIONALLY under
  `--git-report` before the git summary. `src/app/CMakeLists.txt` compiles
  `EditorSettings.cpp` into BOTH app static libs (one source, two archives; the
  linker pulls from the first archive that resolves — chosen over a new one-TU lib
  because promotion is a CAR decision, comment at the site).
  **ALL SIX OWNER ANSWERS RIDE THE CODE, and the answers' consequences were paid
  where they bite:** whole-file refusal (1) + unknown-key refusal (2) are ONE
  whole-file pass that collects EVERY defect before refusing — the unknown-key scan
  PREPENDS its reasons so one report carries BOTH defect kinds, and the human fixes
  the file in one pass; the divergence from tasks.json (which IGNORES unknown keys)
  is deliberate and recorded at the reader. Field-by-field merge (3) is the
  layer-copy law (below). Two triggers only (4): the project door + ONE chord-less
  palette row (`settings-reload`, its chord ABSENCE pinned as an empty hint — the
  third act of the absence-as-data law in this repo, and this time for a
  NON-destructive act kept chord-less by choice: a mistyped chord must not pull the
  live template out from under the user). The palette lambda is the ONE moment
  settings chrome may post to the shared status bar; the project-open read NEVER
  posts (car I3's steal law riding the settings chain too). CLI posture (5) as above.
  The flat 16-key vocabulary (6) is pinned as data THREE ways (keys as the reader
  spells them, keys as the template face prints them, enum spellings as the macro's
  `#NAME` stringifies the enumerators — `Custom` ABSENT on purpose, a read-back
  state, never a lever).
  **THE LAYER-COPY LAW AND THE DEFECT IT PAID FOR FIRST:** the reader decodes each
  layer ONTO A COPY (`EditorSettings layerState = *merged;` … hand the whole copy
  back only if the layer survived) — a refused layer contributes NOTHING (answer 1)
  while a surviving layer's unnamed fields ride through UNCHANGED (answer 3), and
  that ONE line is both laws. THE FIRST DRAFT WROTE STRAIGHT THROUGH INTO `*merged`,
  and the half-applied template was visible in the reader's own first drill BEFORE
  any test existed (the mixed-file CLI leg printed a `tabStopWidth` that a
  same-file unknown key should have vetoed). The defect is recorded because the
  controls prove the pins now have teeth against exactly that shape: **C-T2** flips
  the copy's initialization into a whole-file override (u2I's precedence tokens die),
  **C-T3** re-opens the through-write (u2J's floor-token pin and u2N's template-
  equality die; u2J's refused file now carries a VALID `longLineRulerColumn: 33`
  next to the bad fields — a whole-file refusal without a good field next to the bad
  ones could hide a half-applied good half, and u2N's mixed `{tabStopWidth: 9,
  zoomFactor: "x"}` leg is the same teeth from the other side).
  **THE STATUS/REFUSAL SPLIT, pinned both ways.** ABSENCE is a STATUS for the two
  discovered layers (`файла нет (не ошибка)`), Skipped is the explicit layer nobody
  asked for (not even a path to name), and NO `settings-absent` name exists — while
  UNREADABLE is a REFUSAL at every layer (`settings-unreadable`, Qt's own words in
  the reason half) and only the EXPLICIT layer can make the ASK impossible:
  `reloadSettings()` FALSE means asked+missing (`settings-missing-file`) or
  asked+unreadable; asked+MALFORMED returns TRUE with its own name (the ask
  happened, the document lost — the same door-return contract U2-2 froze for the
  save, pinned again because the bool alone cannot tell the readings apart).
  `settings-malformed-json` is ONE name for BOTH halves (parse error, non-object
  root — and an empty file answers the same name; the parse-error REASON is Qt's own
  wording, and the reason half is not pinned to it — the NAME half is). The
  UNREADABLE fixtures are environment-aware on U2-2's frozen law (the slot MEASURES
  `dacBites` and pins its environment's truth in BOTH branches — CI's archlinux job
  runs AS ROOT), plus the fixture the fleet cannot bypass: a DIRECTORY at the
  settings path (`QFile::exists` YES, opening NO, root included — and it names
  `settings-unreadable`, NOT absent: a directory occupying the path is not "no
  file"). The JSON-coercion refusals (bool gets `0`, int gets `80.5`, a string that
  LOOKS numeric, an enum lowercased or numeric — TWO reasons, ONE report) and the
  RANGE-OWNERSHIP leg (`zoomFactor: -2` stores as the file said while the VIEW's own
  door answers its own clamp — the reader never re-states a private bound, car I5's
  law) all ride u2N, together with the THREE FONT READINGS (no-family = the shipped
  recipe kept and only the named sub-keys move; family-NAMED = the family lands
  verbatim, a nonexistent family is Qt's paint-time problem, not a refusal — the
  reader claims no fontconfig knowledge; the recipe comparisons read `demoDefault-
  CodeFont()`'s KNOBS, never the word "monospace", so the pin is machine-independent)
  and the DUPLICATE-KEY ABSENCE pin (Applied, ONE contribution — `QJsonObject::keys()`
  already folded it — and the LAST-value keeping pinned so the next Qt that keeps
  FIRST gets LOUD; no refusal name for a face the format does not have).
  **THE ENV LAW PROMOTED TO init():** the chain reads `XDG_CONFIG_HOME`/`HOME` at
  EVERY ask (never cached — C-T18 proves the door has teeth against a cache), and
  because `openProject` — which nearly EVERY tst_ide slot drives — now reads the
  chain, EVERY slot runs with `XDG_CONFIG_HOME` neutralized into an empty directory
  in its own temp tree (cleanup() restores the host value; without this, "the app
  layer is Absent" would be a claim about the TEST MACHINE's real config). Slots that
  swap env themselves ride an RAII `EnvSwap` whose restore survives a QVERIFY early-
  return — car I5's PATH law spent one level harder: u2I stacks THREE swaps
  (a real XDG dir, an UNSET, a fake HOME) and its last leg reads the BASELINE back
  through the window's own path door (if any restore were a comment, that leg sees
  `u2i/xdg` or `u2i/home` and shouts). The negative control inside the fallback leg
  names a field NO other layer touches (`longLineRulerColumn`) — a leg using
  `tabStopWidth` would ride the MERGE's precedence arithmetic and prove nothing about
  the app file being READ; the control gets its teeth from choosing a field the merge
  cannot hide behind.
  **THE NEVER-WRITE + NO-WATCHER PAIR** (u2O): the tree snapshot (names AND bytes)
  before and after every ASK — byte-identical, including that the reader never
  "fixed" the human's missing trailing newline — and the watcher/timer absence read
  from ONE face: rewrite the SAME path, pump 150 ms of real event time, and the
  template, the open tab and the layer faces all still say the OLD value. THE
  BASELINE-ORDERING DEFECT THIS SLOT FOUND ITSELF: the first draft took the snapshot
  BEFORE the test's own legitimate rewrite, and the pin blamed the product for a byte
  the TEST moved (the Actual/Expected pair named the rewrite, and the rewrite was
  mine) — a never-write baseline must sit between the human's write and the ask.
  SKIP HONESTY, stated: the reader's own "цепочка ещё не читалась" wording is
  UNREACHABLE through the window doors (the window stores its summary only after a
  read), so u2O pins the window's "never read" face as ZERO layers + an EMPTY
  summary, and the unreachable string is named as unreachable rather than faked.
  **THE VOCABULARY AS DATA** (u2Q, the u2G instrument spent on THREE layers at once):
  the five refusal names + the ONE palette row id read as a SET EQUALITY both ways
  over BOTH owning TUs' code lines (comment halves stripped — the comments are where
  the car EXPLAINS its names, and an explanatory comment naming a ghost is not a
  face); the four GHOST names refused at the opening (`settings-absent`,
  `settings-duplicate-key`, `settings-out-of-range`, `settings-permission`) plus a
  fifth never-spelled one (`settings-corrupted`) stay OUT of the code; the 16 keys
  and the 11 file-facing enum spellings close the set. THE INLINE POSITIVES ride
  (car I6's lesson: zeros over one file mean nothing if the scan sees nothing
  anywhere) — the same regexes over a sample line shout, and the scan is proven to
  SEE the shipped names.
  **Nineteen mutation controls, NINETEEN WITH TEETH, ZERO retired** — and the batch
  RAN TWICE because the machine itself was mid-incident (below): once under the
  drifted-Debug tree (logs `u23-controls-run1.log`, both baselines green) and the
  whole batch again under the restored Release tree (`u23-controls-run2-release.log`,
  both baselines green — the shipping configuration is where the close's evidence
  lives). Two controls needed REPAIR, recorded as pin-repairs not retirements:
  **C-T8**'s first harness run died at its OWN anchor assert (expected one hit, found
  FOUR — the identical compare inside four enum-field writers; the honest mutation
  IS all four, so the harness grew an `all` mode that PRINTS the hit count and
  asserts it again on the revert); **C-T18** (app-path cache) ran CLEAN the first
  time — its injection point read as a no-op — and the control was RE-ANCHORED at
  the one call site inside `read()`, where it dies at u2I's path door. The teeth are
  paired with the reverts: every mutation reverted by targeted patch with the
  injected text's hit count asserted, residue greps clean, and both baselines green
  before and after (the I6 harness law). TWO HARNESS DEFECTS OF ITS OWN, recorded
  because they are the class of nothing the fleet refuses: QtTest does NOT glob an
  argument (`u2I*` answers "Unknown test function" and REPORTS that as a FAIL — the
  harness read a red baseline of 9 fake fails and ABORTED the batch before any
  mutation ran: the red-baseline rule caught it cold), and `-functions` prints
  `name()`, so prefix expansion must strip the suffix or raise NAMED instead of
  matching silently.
  **THE FUZZY INCIDENT — the machine finding this car did not ask for.** The full
  ctest over the drifted tree failed TWO more entries: the timing-sensitive `tst_diff`
  cap slot (`wordDiffCapSurvivesBudgetExhaustedPairs`, 800 ms budget, measured 1828 ms
  in ctest and 1840–1928 ms across five STANDALONE re-runs — a Debug-build run class,
  not a regression: the AGENTS law says re-measure before touching the budget, and the
  FIRST measurement to read is the cache's `CMAKE_BUILD_TYPE`) and `tst_fuzzy`
  ABORTING with `ASSERT: "n <= d.size - pos" in qstring.h`. The root cause,
  confirmed by a scratch driver that links the real layer and mirrors the pair loop:
  **the TEST's brute-force reference has carried an off-by-one since car I2** — its
  last enumeration step (`i == m-1`) probed `j == n`, one index PAST the end. Under
  Release (the fleet's configuration) `QT_NO_DEBUG` compiles the inlined `QString::at`
  assert OUT and `at(n)` lands on QString's NUL terminator, so the phantom probe never
  fold-equals any needle char and the reference answered CORRECTLY ANYWAY — the fix
  changed NOTHING measurable (40 000 pairs, the SAME 513 tie-class legs, the recorded
  number; the witnesses are the pin's own counts before and after). The local build
  tree had silently drifted to a Debug configure (cache rewritten 02:34 today, the
  drift's cause NOT chased — recorded as unknown), Debug leaves `QT_NO_DEBUG`
  undefined, and the assert turned a silent OOB read into a DETERMINISTIC abort at
  pair 0 (needle `"BAB "` × hay `"bB.-caB~Bb"`, i=3, j=10, size 10). THE SHIPPED LAYER
  WAS NEVER WRONG — the DP's own loops are bounded `j < n` (checked at the fix); the
  defect lived in the REFERENCE side of the pair. AND THE RECORD CARRIES MY OWN
  IMPOSTOR: the first root-cause comment written at the fix site blamed a qt6-base
  6.12.0-5 upgrade "enabling asserts in release headers" — an UNVERIFIED theory
  written BEFORE reading `qassert.h`, corrected AT THE SITE (the car's own law,
  spent on its author). The tree is back at Release (`-DCMAKE_BUILD_TYPE=Release`)
  and the full ctest re-ran 10/10 at 133.96 s; a Debug-configured tree is NOT a
  fleet shape and its numbers are not run classes.
  **THE FIXTURE DEFECTS THE DRILLS CAUGHT** (each recorded because the next slot
  inherits it): the through-write first draft (above); the u2O baseline-ordering bug;
  the value-returning-helper law repaid a THIRD shape — the u2Q `scan` lambda RETURNS
  a set, so the compiler refuses its QVERIFY (the `if (!open) return found;` answer
  dies LOUD at the set-equality pins, never silently); `QSet::size()` is a qsizetype
  (an `QCOMPARE` against an int literal does not compile — `QVERIFY2(size == 16,
  qPrintable(QString::number(size)))`); a scratch driver's `fprintf` argument order is
  UNSPECIFIED — a temporary `QByteArray::constData()` next to sibling calls made
  `"BAB "` read as `"BAB"` and sent the chase off in a circle for a round (the red
  herring), and that driver's FIRST flag-loop checked `bound < 0` while the real
  off-by-one is `bound == n` (the same bug, twice, in the instrument AND its
  reviewer — the pair the fuzzy slot itself exists to catch); the CLI drill's
  `tasks.json` command needs an absolute path AND a shebang (the runner's cwd is NOT
  the project's; `Exec format error` is a runner failure — RC 1 with a launch-refusal
  face — NOT the task's exit code, which the drill then proved verbatim: `код 3` →
  RC 3, the settings refusal printed into the run's summary around it).
  **THE CLI FACE MODES, re-run green over `/tmp/opencode/u23-cli/` (logs
  `u23-cli-final*.log`, scratch, never ctest):** three-layer merge (1+2+1 fields
  counted, exit 0, NO summary printed when `settingsRefusalCount()==0`); unknown-key +
  bad-value in ONE file → `ОТКАЗ (settings-unknown-key): … (+ещё 1)` exit 0; malformed
  → `settings-malformed-json` with QT'S OWN reason words; asked-missing → exit 1 loud;
  `--task` mode: the task's exit code STAYS the run's own with the refusal printed
  around it (answer 5 measured, not asserted); `--git-report` prints the settings
  summary UNCONDITIONALLY before the git face (witnessed over a non-git scratch tree:
  `применено полей 1` + the honest rename face `пар 0 · сравнено 0`). THE PER-LAYER
  SENTENCE FACES as data: `применено полей N` / `файла нет (не ошибка)` / `не запрошен
  (нет --settings)` / `ОТКАЗ (name): reason (+ещё K)`.
  **STATE AT THIS MACHINE'S CLOSE:** `tst_ide` 82 → **91 passed / 0 failed / 0
  skipped** (nine `u2I…u2Q` slots + the env-neutral init/cleanup + the 25→26 count
  moves; the u2Q scan is the third vocabulary-as-data leg in this file), `tst_fuzzy`
  12/12 (the reference-bound fix), ctest **TEN entries at 10/10** (133.96 s restored-
  Release — wall-clock, a run class, never a budget), NO version literal moved, NO
  new ctest entry, NO binding / installed header / public view API touched (the car
  close's codegen audit is EXPECTED BYTE-IDENTICAL and must be read BOTH ways), the
  palette at **26 rows** with row 25's chord absence pinned as DATA
  (`commandShortcutAt(25)` an empty string), and the row-26 past-the-end empty pinned
  against wrap-around. **U2-4 IS THE OPEN MACHINE** — its opening record (any owner
  semantics questions it surfaces, in the owner's language, with worked examples and
  the price of each option — the U1 lesson) BEFORE any U2-4 code; the U2-4 block
  above is its contract, and the U2-2 probe facts it must read (the tab strip is
  MOVABLE and `QTabBar::moveTab` carries `tabData` with `tabText` — the user's tab
  ORDER is session shape, not noise) ride in the U2-2 close block.
- **U2-4 — the session**: `.qmn/session.json` written at window close and at
  project switch (NOT on a timer — see answer 3's named non-constant), restored at
  `openProject` behind `kSessionMaxTabs = 16` with the excess COUNTED AND SHOWN,
  the I3 ORDER LAW as a tripwire (the session open lands BEFORE `tabs_->addTab()`,
  the outline's first ask depends on it — the gate's risk #3), the caret and active
  tab restored through the ALREADY-PUBLIC `setSelection` (LEDGER catch #1's channel,
  the third car to spend it — no new view API), and the app's OWN files
  (`.qmn/session.json`, `.qmn/settings.json`, and the pre-existing `.qmn/tasks.json`
  / `.qmn/lsp.json` where the app wrote them) excluded from the TREE PAINT and from
  the RENAME-PAIRING candidates (the I6 fixture lesson: an uncommitted
  `.qmn/tasks.json` inside a scratch repo IS itself an added candidate row — the
  suppression face is exactly what stops the session file from showing as untracked
  noise and from being paired with another file).
  **U2-4 OPENED 2026-12-03 — THE SESSION. THIS BLOCK IS ITS OPENING RECORD, written
  BEFORE any U2-4 code, and it puts SIX questions to the OWNER (the set went out in
  the owner's language, with worked examples and the price of every option — the U1
  lesson; this block is its content). NO U2-4 CODE IS WRITTEN UNTIL THOSE ANSWERS
  LAND, and the answer set will be stamped into THIS block at the site.**

  **THE OPENING PROBE FIRST** (scratch `u24_session_probe.cpp`, logs
  `u24-session-probe-1.log` + `u24-session-probe-2.log` + `u24-probe-stderr*.log`: a
  real offscreen `IdeWindow` driven through its OWN public doors + two scratch git
  repos built by the probe itself under car I5's git-spawn law — never committed,
  never ctest, never a budget). What it measured, none borrowed:

  - **THE TAB-SET FACE THE CAR OPENING NEVER SAW, and it is the machine's biggest
    semantics fact.** A project switch touches NO tab: five tabs at root A, switch to
    root B, and the SAME five `CodeEditor*` objects are still there (`same objects:
    1 1 1 1 1`), with a DIRTY tab's bytes and caret intact, and `closeTabAt` on that
    dirty tab still refusing `close-dirty` — so the switch is the only act that ever
    carries unsaved edits across a root boundary. Switch back to A: the same objects
    again. The tab COUNT grew monotonically across three switches, 1 → 6 → 11 → 14,
    and `openFile` of a path belonging to the OLD root, asked while root B is open,
    answers TRUE and merely focuses the surviving tab — no second tab, no re-read.
    THE FACE THAT FOLLOWS, written before code: a project's session list is a list of
    paths under that root that happen to share one WINDOW, so writing it must
    PARTITION by root prefix, and the app owns no door that closes a tab without an
    ask. Q1 puts this to the owner.
  - **THE WINDOW-CLOSE GUARD DECIDES WHAT A SESSION CAN CONTAIN.** With any tab
    dirty, `closeEvent` ignores the close (`accepted=0`, face `close-dirty`, 16 tabs
    intact), so a session written at window close ALWAYS sees an ALL-CLEAN tab set —
    U2-2's flip pair (every `openFile` tab clean) plus its close guard means the
    session's tab set is exactly the set of clean, on-disk files. That is why the
    caret restore can never fight an unsaved buffer, and it is a law worth having
    BEFORE the code, not discovered after it.
  - **THE PAYLOAD, measured**: the 13-tab tabs array is **879 bytes** of compact JSON;
    `saveState()` is **184 raw / 248 base64 bytes** and byte-IDENTICAL across a
    project switch (docks only — tabs never enter it); the save call costs
    **78–91 µs**; a restore call costs **~3 µs**. So the car opening's "~1 KB file"
    estimate holds (879 + 248 + envelope ≈ 1.2 KB) and **the settings/session files
    are still not a cost axis** — the cap is about the tab strip, the LSP `didOpen`
    count and the parse windows, not about bytes.
  - **THE RESTORE COST, measured with a control that gives it teeth**: 12 plain
    `.txt` tabs open at **0.3 ms/tab** — that is the NO-GRAMMAR path, the honest
    contrast, and it must NEVER be quoted as the post-cache cpp figure (U2-1 measured
    **9.3–9.6 ms/tab** through the IDE's own door for cpp). So 16 restored cpp tabs
    are a ~150 ms worst case, one compile amortized, which is what `kSessionMaxTabs`
    is really for.
  - **THE DOCK-STATE VERSION FACE, and the probe's own bug is the lesson**:
    `saveState()` writes version **0**; `restoreState(state, -1)` returns FALSE and
    restores NOTHING — that `-1` was MY sentinel, and a version test that passes a
    version it does not control reads a FALSE that means nothing (fixed in probe 2:
    the same stream restores TRUE under version 0 and FALSE under 7; `saveState(5)` is
    a DIFFERENT 184-byte stream that restores under 5 and refuses under 0). THE FACE
    THAT FOLLOWS: the session file MUST carry an explicit version constant paired with
    the `saveState(kVersion)` call, and `restoreState(state, kVersion)` returning FALSE
    IS the whole reading — the app never decodes Qt's stream.
  - **THE CARET ∧ SCROLL FACE, measured**: opening a 401-line tab leaves
    `firstVisibleLine()` at 0; `setSelection(300, 4)` ALONE moves the scroll to 295 —
    the door's own reveal does the work, no extra call; after a `revealAt(50, Center)`
    (firstVisible 47), a later `setSelection(320, 4)` moves the scroll to 315, i.e.
    **the caret wins over any scroll applied before it**, while
    `revealAt(…, Minimal)` moves the scroll WITHOUT moving the caret (the ordering
    fact any "restore the scroll too" design must respect). An out-of-range caret end
    CLAMPS (a 401-line file asked for 900:70 answers 400:0), so a session file left
    from a tree that changed elsewhere is self-limiting — and the absence of a
    "the caret moved because the file changed since" face is pinned as an absence,
    never invented.
  - **THE APP'S OWN FILES IN THE GIT FACE — the exclusion is load-bearing on BOTH
    sides, and the probe caught the poisoning.** With `.qmn/` entirely untracked, git
    answers the COLLAPSED row `.qmn/` and `gitTreeFaceForPath` still says `untracked`
    for `.qmn/session.json` (car I5's inheritance works both ways). With `.qmn/`
    PARTLY tracked, the rows become per-file (`keep.txt, .qmn/session.json,
    .qmn/settings.json, plain-twin.txt`) and the rename pairing then EATS the app's
    own file: **3 pair computes, `rename-ambiguous (2)`, `rename-dissimilar (1)`** —
    a `session.json` I shaped as a byte-twin of a deleted file became a candidate and
    made the honest pair ambiguous, i.e. the app's own writing stole another file's
    rename story. So the exclusion must cover the TREE COLOR and the CANDIDATE POOL,
    and the collapsed-directory row must inherit it. `gitBaseFaceForPath` answers
    `no-blob` for all three `.qmn` names (correctly — no blob, no base).

  **THREE CORRECTIONS THIS PROBE FORCES ON THE CAR OPENING, stamped at the site
  rather than smoothed:** (i) the exclusion list's second half — "`.qmn/tasks.json` /
  `.qmn/lsp.json` where the app wrote them" — has **no producer today**: the app never
  writes any of the three config files (U2-3's never-write law; the IDE has no
  `lsp.json`/`tasks.json` writer), so the only file the app writes in `.qmn/` is
  `session.json`, and Q2 asks the owner to take the narrow rule knowingly; (ii) the
  bullet above says the cap is applied "restored at `openProject` behind
  `kSessionMaxTabs`" and does NOT say where the cap bites — write, read, or both —
  which is Q5; (iii) the ordering the car opening pre-wrote ("restored at
  `openProject`") needs its other half: the LEAVING root's file must be written
  BEFORE the project fields are replaced (its tabs still carry the old root's paths)
  and the new root's read AFTER, and car I3's order law (`ProjectSession::openDocument`
  lands before `tabs_->addTab()`) rides as a TRIPWIRE for every restored tab.

  **THE SIX QUESTIONS PUT TO THE OWNER (the set went out in Russian; content, with
  each option's price):**
  1. **What a project switch does with the leaving project's tabs.** (A) keep the
     shipped law — nothing closes, write the leaving root's list first, then read and
     open the new root's missing tabs; the price is a tab strip that GROWS across
     roots (measured 14 after three switches) and a session that is per-root by
     partition; (B) close the leaving root's tabs and restore the new root's — the
     price is that it flips a pinned shipped law (car I0's "open tabs stay"), needs a
     refusal channel on the `void openProject()` door, and forces the harder question
     of what a project switch does with a DIRTY tab, which is exactly the act the
     close guard refuses. RECOMMENDED: A.
  2. **How wide the app's-own-files exclusion is.** (A) exclude ONLY what the app
     writes (`.qmn/session.json`): the user's `lsp.json`/`tasks.json`/`settings.json`
     keep their honest untracked/modified color (he wants to commit them) and stay
     legitimate rename candidates; (B) exclude all four `.qmn/` protocol names: the
     tree gets quieter but the app hides files it did not write. RECOMMENDED: A, with
     the collapsed-`.qmn/`-row inheritance pinned either way.
  3. **What restore does with tabs that are already open.** (A) open-only-what-is-
     missing, restore the caret of CLEAN tabs only (never move a caret the user is
     sitting in), focus the stored active path — measured: `openFile` of an open path
     already answers TRUE and focuses it, so the restore is naturally idempotent;
     (B) also close tabs the file does not mention — same price as Q1-B.
     RECOMMENDED: A.
  4. **The session file's path face and its dock-state version.** (A) paths relative
     to the project root, so the file travels with the tree, price: a normalization
     rule for `..` and a refusal NAME for a path that escapes the root, plus an
     explicit dock-state version constant (measured version face above, `restoreState`
     FALSE is the reading); (B) absolute paths — a simpler reader, no escapes, but the
     file lives INSIDE the project and goes silent on another machine or after a
     moved tree. RECOMMENDED: A + the explicit version constant. The reader posture
     rides with it: absence is NOT an error (the settings law), a malformed file
     refuses LOUDLY BY NAME with a `session-` prefix, and an unknown key refuses the
     whole file (same vocabulary as settings — the file is machine-written but a human
     may hand-fix it).
  5. **Where `kSessionMaxTabs = 16` bites.** (A) on the WRITE (the file stays small;
     the excess counted and shown in the write face) AND on the read (a hand-written
     long file is clamped and counted), price: the extra tabs are dropped for good and
     the face must say so; (B) write everything, clamp only at read, price: an
     unbounded file — and the dock stream grows with the docks too. RECOMMENDED: A.
  6. **Does the session also store the scroll position?** (A) caret only — the
     `setSelection` reveal lands the caret on screen by itself, one number per tab, no
     contradiction between two stored numbers; (B) also the scroll anchor, price: two
     numbers that fight (measured order: the caret applied last wins) and a per-tab
     view state to pin. RECOMMENDED: A.

  **WHAT RIDES WHATEVER THE ANSWERS SAY (the laws this machine inherits):** the
  session reader/writer is a QtCore-only app TU inside `qmn_ide_app` (the `GitFace` +
  `SettingsChain` precedent) — NO new library, NO new export, NO public view API, NO
  wheel/three-copies/typesystem change, NO new ctest entry (TEN stay), NO new chord
  (the palette rows this machine may add are chord-less, and their ABSENCE gets pinned
  as data the way the settings row's was); every refusal a NAME under ONE `session-`
  prefix, built in ONE place (U2-2's/U2-3's one-face-builder law); every cap a NAMED
  class constant a test can NAME, with its excess COUNTED AND SHOWN; the chain reads
  the file at the SAME moments the car opening named and NEVER on a timer or a watcher
  (the same no-watcher leg settings proved); the app WRITES `session.json` (that is
  the machine's point) but NEVER any settings/tasks/lsp file — the never-write law
  stays, so the two postures must be pinned as a PAIR, not confused; the caret and the
  active tab come back through the ALREADY-PUBLIC `setSelection` (catch #1's channel,
  spent by a third car) and the tab ORDER is read off the movable `QTabBar` whose
  `moveTab` carries `tabData` with `tabText` (U2-2's probe fact); the tree-color and
  pairing-candidate exclusions are pinned BOTH ways (a file that IS colored/paired and
  the app's own file that is NOT) plus the collapsed-`.qmn/`-row inheritance; and a
  session file left from a tree that changed elsewhere CLAMPS, it does not refuse —
  the clamp is the view's own door's face and the app adds no second clamp.
  **THE OWNER ANSWERED ON 2026-12-03 — THE SIX-QUESTION SET TOOK THREE ANSWERS
  AGAINST MY RECOMMENDATION,** and the answer set is stamped at THIS site, not into a
  new block. Round one: (1) **B — NOT my recommendation**: a project switch CLOSES the
  leaving root's tabs (I recommended keeping the shipped law); (2) A — as recommended:
  only what the app writes is excluded, `.qmn/session.json`; (3) **B — NOT my
  recommendation, and B is A PLUS closes**: restore also closes the tabs the file does
  not mention (its caret law rides: open-only-what-is-missing, carets of CLEAN tabs
  only, focus the stored active path); (4) the owner's OWN path rule, in his words:
  *«Относительные для файлов внутри папки проекта. Для остальных абсолютные. Различать
  по префиксу `"./"`»* — inside the project folder a path is root-relative carrying a
  `./` prefix, outside it the path is absolute, and the PREFIX is how the reader tells
  the two apart; (5) A — as recommended: `kSessionMaxTabs` bites on the WRITE and on
  the READ, each side counting and showing its excess; (6) **B — NOT my
  recommendation**: the per-tab record also carries the scroll anchor.
  **THE THREE NON-RECOMMENDATIONS OPENED TWO SEMANTICS HOLES THAT THE CAR COULD NOT
  SEE FROM ITS OWN OPENING, so a SECOND set went out the same day, again in Russian,
  again with the price of every option — and ALL FOUR of those took the
  recommendations:** (Ф1) **a project switch REFUSES LOUDLY BY NAME while any tab in
  its closing set is DIRTY** — the switch closes tabs, closing a dirty tab without an
  ask is exactly what U2-2's guard refuses, and v1 has no modal asker, so the refusal
  IS the ask; `openProject` gains a refusal channel (it is an APP door on an app class,
  not the frozen view surface, so no LEDGER entry is needed for the signature), and
  car I0's pinned "open tabs stay" FLIPS as a NAMED PAIR, never a silent edit of the
  old pin. (Ф2) **one umbrella name `session-tab-skipped` plus a counter** for a
  listed path that cannot be opened (gone, unreadable, a directory, a broken path) —
  the restore proceeds over the rest; per-cause names were REJECTED because part of
  that machinery has no producer today, and a name with no producer is the class of
  name this project refuses. (Ф3) **the anchor is a LINE NUMBER, restored through the
  SHIPPED doors with a measured +1 compensation** — `revealAt(stored + 1, NearTop)` —
  and the missing scroll-WRITE door is recorded as a NAMED ABSENCE rather than
  widened: U2-4 takes NO public view API, and the widening (LEDGER catch #7) stays
  un-taken with its reason written down. (Ф4) **the per-tab record carries path,
  order, caret, anchor and the active flag ONLY** — fold state is deliberately NOT
  stored, because a fold list written yesterday can be invalid over today's bytes and
  `toggleFold` asks the view to hide exactly one boundary, so restoring folds would
  manufacture state that no longer exists.

  **THE REVEAL FACE, MEASURED AT THE ANSWER (scratch probe 3, `u24_reveal_probe.cpp`,
  logs `u24-reveal-probe.log` + `u24-reveal-probe-2.log` — this is what makes Ф3-a
  implementable with zero new view API, and it is an arithmetic the app may NOT
  guess):** `firstVisibleLine()` is derived from a PIXEL scroll (`verticalScrollOffset()`
  is a public READ door; **there is no write door** — scrolling happens through
  wheel/scrollbar), and the reveal modes land with their own arithmetic:
  `revealAt(L, NearTop)` answers **L − 1** (asked 10/50/200 → 9/49/199), while
  **`revealAt(L + 1, NearTop)` lands EXACTLY on L** (0/1/12/100 exact at every
  viewport height tried); `Center` is not an anchor face at all (asked 50 → 34);
  `Minimal` leaves an already-near viewport alone (49 stayed 49); near the document's
  end the anchor CLAMPS to the last full page (asked 380 and 400 in a 401-line file →
  376 — the door's own honest face, not a defect), and lines 0/1 clamp to 0. The
  tab's viewport in the IDE is set by the DOCK layout, not by the window size (the
  editor showed 27 slots while the window was resized 400→600px tall), **so the dock
  restore MUST happen before the per-tab anchor restore or the arithmetic belongs to a
  viewport that no longer exists** — an ordering law, and the anchor's unit is the
  SLOT, so the soft-wrap face rides as its own pin (M25's slots ≠ model lines).

  **WHAT THE ANSWER SET CHANGES IN THE CAR'S OWN CONTRACT (corrected at the site,
  and every one of these is a flip of something already pinned, named as a pair):**
  the tab strip's invariant becomes **«the strip holds exactly the current project's
  session list»**, so car I0's `openProject` comment ("A second openProject replaces
  the tree; open tabs stay") and its test leg flip; `kSessionMaxTabs` now has TWO
  bite sites with TWO counted faces; the exclusion's scope is ONE name (`.qmn/
  session.json`) and the human `.qmn/lsp.json` / `tasks.json` / `settings.json` KEEP
  their git color and their candidacy — narrower than the car opening's list, which is
  what Q2-A means and the collapsed-`.qmn/`-row inheritance pin decides either way;
  the per-tab record gains the anchor field; and the switch's dirty guard means the
  session write at a switch can still see a dirty tab (the write belongs to the
  LEAVING root, whose dirty tabs blocked the switch entirely — so at a switch that
  RAN, every tab is clean, which is the same law the window-close write already has).
  **THE HOLE THE MACHINE REFUSED TO FILL, written as an absence:** the exported
  surface cannot SET a scroll offset, only read one; U2-4 restores a line-exact anchor
  through `revealAt` and pins the compensation, and the pixel-exact door stays an
  un-taken LEDGER catch with its cost recorded (a plain-Qt door on an already-bound
  view class = no three-copies edit, but a real contract to pin: clamped px, folds,
  wrap, resize). **STATE AT THIS OPENING: no U2-4 code, no artifact, no version
  literal moved.**

  **U2-4 CLOSED 2027-01-01 — THE SESSION LANDED, and it is the machine that made
  `openProject` a refusing door.** What shipped, at the sites:
  - **`src/app/SessionFile.{hpp,cpp}`** — the QtCore-only reader/writer (the
    `GitFace`/`SettingsChain` precedent, the fourth TU of that shape): it owns the
    FILE and the `session-` vocabulary (SEVEN names, one prefix, `refusalNames()`
    as a door), the window owns the POLICY and the sentences; the header law held
    structurally — the window's mirror structs (`SessionReadFace`/`SessionWriteFace`,
    car U2-3's shape re-spent) are all `tst_ide` can name, and the status-word
    switch writes out EVERY reader enumerator so a new reader state fails to compile
    AT THE MAP. Write is ATOMIC (`QSaveFile`, temp + rename — U2-2's shape) and
    deliberately SIMPLER than the save face: ONE write name with Qt's own sentence
    riding, the four stage names and `session-permission` refused as producer-less
    (the recorded divergence, pinned by u2AB's ghost leg).
  - **THE DOOR ORDER is the face**: read (not a mutation) → attach its report (a
    switch that refuses while ALSO finding a broken file shows BOTH faults — C-U7)
    → per-ask counter resets → the closing set named by ONE rule (same-root = the
    identity round trip re-derives the restore from the LIVE strip; applied read =
    the list; REFUSED read = the STRUCTURAL rule with its degradation named in the
    sentence — C-U4) → the dirty guard (Ф1: `switch-dirty` + COUNT, nothing
    mutated — C-U6/C-U8/C-U9 all die in u2T) → the leaving root's file written from
    its still-standing tabs (a write refusal NEVER blocks the switch — C-U18) →
    closing DESCENDING over SAVED indexes (the drill caught the loop-vs-saved-index
    defect with teeth) → dock block BEFORE tabs BEFORE git (the viewport is the
    docks' size — the anchor arithmetic belongs to the dock layout that already
    happened).
  - **THE CARET/ANCHOR RESTORE spends catch #1's channel** (`setSelection`, ZERO
    new view API): caret FIRST then `revealAt(stored + 1, NearTop)` with the +1
    measured at the answer set (the door lands its ask one line high at every
    viewport probed); a DIRTY tab's caret is never moved (C-U12 kills that clause
    and the pin says so); the stored active is focused LAST (C-U13); an
    out-of-range caret CLAMPS through the view's own door and the app adds no
    second clamp.
  - **THE CAP bites on BOTH sides** (`kSessionMaxTabs = 16` named on the window,
    `setSessionMaxTabsForTest` re-hands small values, the `setGitCapsForTest`
    shape): each side counts its own excess, the cap is NOT a refusal (C-U14b puts
    it into a refusal and u2V AND u2AB shout — a ghost `session-cap` back in the
    code), and the write side keeps the ACTIVE consistent with its list (C-U14:
    pointer kept over a dropped row ⇒ the app poisons its own artifact and the next
    read refuses it — died at TWO pins).
  - **THE EXCLUSION is ONE name** (owner 2-A): `isAppOwnFile` comes from the
    reader's OWN path door (no second hand-spelled `.qmn/session.json`), runs
    BEFORE the status lookup (so car I5's collapsed-directory inheritance obeys
    it), and covers the tree PAINT (`app-file` → an explicitly written EMPTY entry
    in the color table, not an accident of the default branch) and the PAIRING
    CANDIDATE POOL (the reason is the opening's measured poisoning: 3 pair
    computes, the honest pair refused by the app's own byte-twin). The STATUS MAP
    keeps git's `??` truth and the base/gutter is NOT suppressed — recorded as
    named absences, pinned in u2AA.
  - **THE REAL SHIPPED DEFECT this machine found: the `outside-repo` IMPOSTOR for
    root-level DOT-PATHS.** `GitFace::relativeToRepo`'s car-I5 guard read a leading
    dot as a climb-out, and it answered every `.qmn/…`, `.gitignore`, `.clangd` as
    `outside-repo` — an unearned repository verdict, the impostor class car I5
    itself named. It sat unnoticed since car I5 because NOTHING had ever armed a
    base for a root-level dot-path; machine U2-4 is the first car that makes the
    app WRITE `<root>/.qmn/session.json`, and u2AA's base-arming leg asked the
    question for the first time and got a LIE. The fix (Qt's own spelling: a real
    escape is `../…` or a bare `..`) landed on BOTH halves of the pair — C-U21
    restores the dot guard (dies at leg b) and C-U32 half-fixes it (dies at the
    symlink leg), the pair that proves the fix got NARROWER, not wider.
  - **THE FLIP as a NAMED PAIR**: car I0's pinned "open tabs stay" became «the
    strip holds exactly the current project's session list» — the pair is pinned in
    u2S, and the three older slots that carried the before face each say so at their
    own site (`i4ProjectSwitch…`, `i5CommitIsInvisible…`, `i5RearmCap…`).
    `openProject` gained its bool refusal channel — an APP door on an app class, no
    LEDGER entry; `ide_main` honors it (a startup refusal is the door's contract,
    not a routine, and the CLI exits 1 on it — the `--git-report` posture).
  - **THE WRITE POLICY's pair**: no file for a project that never had tabs (a
    zero-information `tabs: []` is noise the app has no business making), but an
    EXISTING file IS rewritten from an empty strip — a stale list is a lie, and
    writing the empty array retires it. `closeEvent` writes AFTER its dirty guard,
    which is the whole reason a session file never stores a caret into an unsaved
    buffer; a write failure never blocks the close.
  **THE CONTROL RITUAL, whole (witnesses `/tmp/opencode/u24-controls-run1.log`,
  run2.log, run3.log; the driver `u24_controls.py` — every anchor asserted to hit
  exactly once before mutating, every control reverted and re-built, the eleven
  session slots green BEFORE and AFTER both batches): TWENTY-EIGHT named controls,
  TWENTY-SIX with teeth.** TWO retirements, both named and both TRUE findings:
  **C-U26** (drop a dock's `objectName`) retired AT ITS PIN with a measured Qt
  fact — Qt 6.12 routes unnamed docks through its own unique-name generator, so
  the stream cannot see the law; the four names are pinned as DATA in a fresh
  window instead. **C-U29b** (delete the applier's own restored-count reset)
  SURVIVED because the per-ask reset at the author makes it redundant on every
  route — a belt-and-braces line recorded as such, not a second law. And the
  batch's most valuable finding, **C-U28**: the author-vs-applier clear law had NO
  leg separating the two sites (every committed ask runs the applier, so clearing
  at either reads the same); its first two runs SURVIVED, the PIN was REPAIRED
  with u2X's refused-ask leg — the one shape that READS without APPLYING — and
  only then did the control die. Three more batch findings are harness-side and
  told honestly: C-U14b died in the COMPILER on its first form (the `refuse`
  lambda's signature — fixed, re-ran with teeth at u2V AND u2AB), and C-U15/C-U27
  first SURVIVED because the batch aimed them at the wrong slots (the «ещё 2»/a5
  leg sits in u2W; the absent-entry `no-blob` reading is asked at i5RearmCap, not
  at u2AA where the path is already armed) — both died LOUD after retargeting. The
  residue grep flagged three `src/app` lines after the batch: all three are
  COMMENTS explaining C-U28's law, zero mutated code — the U2-2 instrument note
  re-spent.
  **AUDITS AND RITUALS.** THE CODEGEN AUDIT, read BOTH ways against the U0-close
  worktree (the honest substitute for the never-tagged v1.21.0 — recorded): the
  generated-file sets IDENTICAL (67 lines, `comm` empty), the rejected-FUNCTION
  sets IDENTICAL at **1825 effective lines, md5 975010bc48b142a8c1716d2b178da032
  both sides**, ZERO `qmn::diff` lines, ZERO `src/app` lines — exactly the expected
  byte-identical shape (the machine touches NO public view/glue surface; the three
  copies untouched; the shelf literal STAYS 1.2.0, and the codegen log, not the
  intent, says so). THE LIVE CLANGD PROBE re-ran as a regression guard:
  **PROBE-OK, 14 steps, clangd 23.1.5** (nothing in this machine touches the feed
  face). THE DEBUG-DRIFT LAW RE-PAID ITS RENT: this machine's first build read
  `CMAKE_BUILD_TYPE=Debug` in the cache — the exact U2-3 FUZZY-INCIDENT class —
  reconfigured to Release BEFORE any timing was read, the law working because it
  is written where it bites. TESTS: `tst_ide` grew **91 → 102 passed / 0 failed /
  0 skipped** (the eleven `u2R…u2AB` drills; the RECORD block at the end of the
  file carries the per-control pointer list), shake clean (a `--repeat
  until-fail:5` pass + five standalone runs, zero flakes — the drills pump real
  event loops and a fresh `IdeWindow`), ctest STAYS TEN entries (10/10 at the
  1.22.0 tree, the close block carries the runs).

**WHAT U2 DOES NOT CHANGE:** NO public view API (so no wheel, no three-copies edit,
no codegen expectation change, the shelf literal STAYS 1.2.0 — this car's new faces
are app-side and view-internal); NO new chord beyond the save's (the frozen table
rides untouched, and the audit leg proves the mask-free reading); ctest STAYS TEN
entries (the app's tests ride `tst_ide`, the view's ride `tst_codeeditor`); NO new
library (the settings/session readers join `qmn_ide_app` as app TUs, the `GitFace`
precedent: QtCore-only faces inside the app lib, no new export set); NO `virtualSpace`
knob (U1 is DEFERRED — the feature it would toggle does not exist); NO live-clangd
ctest dependency; blame stays out until U4 lifts it. **THE CLOSE RIDE** is the
standing one: two package literals + the wheel rebuild + pydemo's fourth + the
packaging smoke + the codegen audit + a live clangd probe re-run as a ritual + the
`--git-report` ritual re-run over this repo (its rename face must stay honest now
that the app's own files join the exclusion list).

**CAR U2 CLOSED 2027-01-01 — SETTINGS + SESSION + THE SAVE FACE.** The four
machines U2-1..U2-4 landed in order — the cost-law ordering that put the factory
registry FIRST, so `kSessionMaxTabs` was picked from the POST-cache curve (9.3–9.6
ms/tab through the IDE's own door, not the pre-fix 67–73). **LEDGER CATCH #6
RECORDS CLOSED AT THIS CAR'S CLOSE** (the I6 law, paid by the ledger itself): the
IDE now HAS a save face — `saveActiveFile()` behind `Ctrl+S` with the sentence
built in ONE place, the dirty marker wired to `CodeDocument::modificationChanged`,
and every tab opened through `openFile` CLEAN. The flip pair is pinned BOTH ways
at `u2A` since U2-2 (C-S14 kills the app's `markSaved()`, C-S1 the raw-engine
side), and the recorded correction STANDS: car I0…I6 never wrote an all-open-dirty
pin that needed flipping — catch #6's defect was the absence of the FACE, and the
close record says so rather than dressing the old pin as a casualty. The
line-ending finding rides on as catch #6's NAMED CONTINUATION, unchanged and still
open as knowledge: NOTHING in this app knows a document's original line endings
(U2-3 shipped no such lever, this car shipped none either), and that absence is
where it stays written down. THE CAR's scope held whole: NO public view API (the
codegen audit read BOTH ways is byte-identical — the U2-4 block above carries the
witness), NO new ctest entry (TEN stay; the 1.22.0 tree reads 10/10 at 136.27 s —
wall-clock, a run class, never a budget), NO new chord beyond the save's, NO new
library (four QtCore-only app TUs — `GitFace`, `RenameMap`, `SettingsChain`,
`SessionFile` — joined `qmn_ide_app`), NO wheel/typesystem change (the three
copies untouched), the shelf literal untouched at 1.2.0. THE MACHINE RECORDS, in
one line each: U2-1 the language FACTORY registry (`LangEntry` = recipe,
`HighlightEngine::Language` = the compiled immutable half, interned by (grammar,
text), never-delete, 60.7–70.9 → 5.2–5.9 ms/tab); U2-2 the SAVE face (catch #6's
answer, `QSaveFile` atomic, the seven-name `save-`/`close-` vocabulary as DATA,
the never-re-arm consequence recorded); U2-3 the SETTINGS chain (three discovered
layers in the owner's precedence order, five refusal names one prefix, NEVER a
write/watcher/timer); U2-4 the SESSION (the fourth TU, the switch that CLOSES,
`openProject` made a refusing door, the `outside-repo` dot-path impostor FIXED as
a real shipped defect). WHAT THE TRAIN OWEs NEXT: U3 (the diff TAB) and U4 (blame
per-tab mode) are UNOPENED, and every car opening writes its record + owner
questions BEFORE its first code — the gate law, spent three times already.

---

# GATE 6 — the WIDGET train (opened 2027-01-01, owner decision)

**GATE 6 CLOSED 2027-01-01 AT v1.23.0 — OWNER DECISION, answered the day car
W2 closed.** The scorecard, all three ordered cars complete AS ORDERED: W0
CLOSED AS AN AUDIT (the clustering work found SHIPPED at M2 via the public
`QTextBoundaryFinder` — the opening's "no public cluster API" fact was WRONG,
corrected at the site); W1 SHIPPED at 1.23.0 — THE CELL AXIS IS NOW THE GRID
(cluster-owned cells, one cumCells arithmetic feeding geometry AND paint,
CJK wrapping per cluster, the M2 engine-advance pins flipped as a named
pair); W2 CLOSED AS AN AUDIT (the owner-frozen W2-A face verified leg by
leg, ZERO code, NO version moved). Nothing beyond W2 was ordered, so nothing
is demoted — the carried seeds (U3/U4, symbol quick-open, per-producer
diagnostics, blame on the exported `qmn::diff`, GATE 3's S2/Py) stay seeds
until a gate names them. The tag `v1.23.0` and the push are the owner's act.
**NO TRAIN IS OPEN: the next train is the owner's to name.** The gate's
records below stay WHOLE as the widget's design record, not as orders of
battle.

**OPENING RECORD, written before the first line of code** — kept SHORT per the
owner's ceremony decision (see GATE 5's CLOSED banner).

**WHAT THE OWNER NAMED:** the train is the **WIDGET** — the correction of the
drift the owner diagnosed at the GATE-5 close. Ordered cars:

1. **W0 — GRAPHEME CLUSTERING.** The cursor truth: today cols/arrows/clicks
   count UTF-16 units (the README not-implemented record; AGENTS says it in
   so many words), so "👨‍👩‍👧" (8 units) and combining sequences drift.
2. **W1 — EAST-ASIAN WIDTH.** Wide glyphs vs the cell grid.
3. **W2 — IME.** Input-method composition, inline preedit.

**MEASURED BEFORE CODE (two scratch probes in `/tmp/opencode/`, `g6_probe.cpp`
/ `g6_probe2.cpp`, never committed):**
- **[CORRECTED AT THE W0 AUDIT THE SAME DAY — the live-record exception] This
  record originally claimed "Qt6 has NO public grapheme-cluster API" and
  planned a checked-in UAX#29 table. WRONG FACT: `QTextBoundaryFinder::Grapheme`
  IS public, and the view has been using it since M2 (v1.5-era) — the probe
  chased the PRIVATE `QStringIterator` and drew the wrong conclusion. The
  audit found the whole W0 feature already shipped and pinned; the corrected
  W0/W2 blocks below carry the real state. The table need SURVIVES only for
  W1 — East-Asian Width has NO Qt API at all, public or reachable.**
- The shipped monospace font does not match ANY cell count for wide glyphs
  (Monospace 11pt, `QT_QPA_PLATFORM=offscreen`): 'm' = 9.000 px, '漢' =
  15.000 px (1.67 cells, NOT 2), '한' = 13.797, family-emoji = 14.875. Neither
  "1 cell" nor "2 cells" is ink-true; the choice is which fiction to keep
  (the answer below keeps the grid's).

**THE OWNER'S ANSWER SET (2027-01-01, all three recommendations taken — FROZEN
for this train):**
1. **W0-A — clustering lives in the VIEW only.** Motion (arrows/Home/End),
   clicks, word-motions, selection READING, backspace/delete step by clusters;
   **offsets, selection bounds, the buffer, and every LSP/protocol position
   STAY UTF-16 code units** (the wire position is UTF-16 by definition — car
   I3's decode path and the fakeserver legs stay untouched); `src/core/`
   changes NOTHING. A cluster is a cursor-stop property of the view, never a
   model concept.
2. **W1-A — THE GRID RULES.** A compiled-in East-Asian-Width table: W/F = 2
   cells, combining marks = 0, ambiguous = 1 (v1; a knob may come later); the
   glyph may under/over-paint its cells (ink truth is the font's problem, the
   hit-test and selection geometry follow the GRID), and the per-line
   fractional-pixel scheme (VS Code's) is REJECTED for this train — U1's
   record already measured that machinery's breadth.
3. **W2-A — INLINE PREEDIT, buffer-clean.** The composition string paints as
   an overlay at the caret (underline), NEVER enters the document; commit is
   one ordinary insertion, one undo group; the view answers
   `inputMethodQuery` (caret rect) — an additive wheel-bound door stays
   wrappable, the behavior fix itself improves qtmonaco parity (Chromium moves
   by graphemes; our shim inherits the fix).

**WHAT THE FREEZES STILL BIND (decision 2 of the same day):** the wheel-bound
doors keep their SIGNATURES (positions stay UTF-16 pairs — the semantics of
WHERE a door answers may get truer, its types may not move); new C++
mapping/geometry primitives are FREE (this train is exactly why the freeze was
moved). Version: a MAJOR package bump only if/when a shipped break happens;
expect none — W0/W1/W2 are behavior fixes plus additive C++ doors.

**THE MAP W0 WILL WALK (facts the U1 record already measured, still true):**
`xForCol` clamps at `CodeEditor.cpp:876`, `xInLine` maps `col > laidOut` to
cell math (:865-869); `positionAt` clamps at :955-961/:980 and to `rp.segEnd`
(:940); `segIndexOfCol` answers one row PAST the line past EOL (:5458-5469);
Right-at-EOL wraps (:9676-9681); the core's `offsetOf` clamp
(TextBuffer.cpp:761-767). The U1 DEFERRAL stands (virtual space is not in this
train); U1's traps are W0's map anyway because both touch the same column math.

**W0 CLOSED 2027-01-01 — THE CAR FOUND ITS OWN WORK DONE (audit close, zero
new code).** The opening record's premise ("cols/arrows/clicks count UTF-16
units; the train carries its own UAX#29 table") was WRONG at its first
sentence — M2 shipped cluster-correct motion, clicks, word motions,
backspace/delete and mid-cluster snap-out YEARS ago (`prevGraphemeCol` /
`nextGraphemeCol` / `isGraphemeBoundary`, `CodeEditor.cpp:194-214`,
QTextBoundaryFinder ICU-backed; word motion and hit-test snap to cluster edges
; the extra-caret paths carry the same math). Fresh witnesses at this audit:
the four M2 pins re-ran green (`graphemeSafeBackspaceAndDelete`,
`graphemeArrowKeysMoveOneCluster`, `graphemeBackspaceCombiningMarks`,
`graphemeDeleteMovesWholeFamilyAndFlag` — family emoji, RI flag, combining
marks ARE single stops today), and the whole `tst_codeeditor` binary is green
(314 pass). What W0 actually produced is the RECORD CORRECTION the product
deserved: the README "not implemented: full grapheme segmentation" line and
AGENTS's "Arrow keys / clicks also count UTF-16 units" bullet were STALE —
the owner's felt drift was true about the CELL axis (W1), not the cursor axis.
Both corrected at their sites the same day. The train's real work is W1.

**W2 PRE-AUDIT (recorded now so W2's own opening reads facts, not fear):
the answer the owner froze (W2-A: inline preedit, buffer-clean, commit = one
insertion) is ALSO already the shipped shape** — `inputMethodEvent`
(CodeEditor.cpp:9869) commits via `insertTextAtCaret`, the preedit renders at
the caret WITH a dotted underline (:7434-7450), motion/caret-move/replace end
a stale composition, `ImCursorRectangle` trails the preedit, and the pins
exist (`tst_codeeditor` ~:1384+). W2 at its own turn may close as an audit
too; any real gap (candidate window, per-IME behaviors) is W2's to find, at
its opening — not assumed today.

**W1 IS THE OPEN CAR — CELL WIDTHS (opened 2027-01-01, this record before any
W1 code).** What it fixes is the ONLY true drift left in the widget's text
axis, and both directions of it: '漢' = 1 unit = 1 cell (9 px) with a 15 px
glyph — ink OVERLAPS the neighbor; the ZWJ family = 8 units = 8 cells (72 px)
with ~15 px ink — a GAP. Both are the same missing thing: a CLUSTER, not a
code unit, owns cells. THE SCOPE: a view-internal per-cluster cell width
(East-Asian Width; the owner froze W/F = 2, combining = 0, ambiguous = 1) fed
into the column↔x math — `xInLine`/`xForCol`/`positionAt`, caret rect,
selection rects, the M25 wrap map, inlay/hover/preedit anchors, the mouse
hit-test — offsets and LSP positions STILL UTF-16 (W0-A's frozen law holds
unchanged for W1). THE TABLE: EAW has no Qt API at all; the generator input
comes either from a UCD file (unicode.org returned 404 through this network —
a mirror must be found) or from the machine's OWN ICU via a scratch dumper
(`u_getIntPropertyValue(UCHAR_EAST_ASIAN_WIDTH)` on the same ICU 78 the view
already trusts) — same build lineage, no network; the generated range table
checks in with the UCD/ICU version stamped. THE OWNER QUESTION this opening
puts (one, not three): does the wide rule extend to EMOJI (Extended
Pictographic + RI pairs + VS16 sequences), which the shipped font measures at
~1.6 cells — 1 cell overlaps their ink, 2 leaves a small honest gap — or does
v1 keep the strict EAW reading (emoji = 1 cell, overlap kept)? Recommendation:
2 cells (the grid must contain the ink the shipped font paints). THE OWNER
ANSWERED THE SAME DAY (2027-01-01): **emoji = 2 cells** — wide = EAW W/F OR
default-wide emoji (the table encodes that as Emoji_Presentation/RI/Emoji-
Modifier material), and a VS16 in a cluster forces the wide reading (VS15
keeps the narrow one). The text-presentation EPI characters (© ® ™ ❤-without-
VS16) stay 1: the shipped font paints them 1-cell and the answer is about
what the grid must CONTAIN, not about reclassifying text.

**W1 CLOSED 2027-01-01 at 1.23.0 (the minimum ceremony: clean build + full
ctest 10/10; tst_codeeditor 319 passed / 0 failed / 2 skipped — the 2 are the
pre-existing X11-primary pair).** THE SHAPE IN CODE: `src/view/CharWidth.{hpp,
cpp}` (INTERNAL — not installed, not bound) reads a generated sorted-range
table, `src/view/CharWidthData.inc` (487 lines, ranges for 0/2/3 only; the
reader DEFAULTS to 1), generated by `tools/gen_charwidth_tables.cpp` (a
standalone g++/ICU tool, NOT built by CMake, NEVER run by ctest) from the
machine's OWN ICU 78.3 — unicode.org answered HEAD with 200 but its GET body
still dies through this network, so the opening's ICU fallback IS the source,
stamped in the .inc header. 3 = "wide AND emoji-sequence material" and it is
the atom walk's join signal: an emoji atom (EP base / RI pair / ZWJ family /
skin-tone modifier / VS16-forced base) paints AND counts as ONE 2-cell
atom — the cluster-level CONSUMPTION of the owner rule (the table speaks of
code points; the walk groups the units the shaper refuses to split),
recorded as such at the site. THE GRID IS PER GEO-SLOT: `buildGridTable` runs
at layout time and sets `grid` + `cumCells` (cells before unit i) +
`colAtCell` (boundary → col, holes inside wide atoms); a line whose atoms are
ALL plain narrow singles keeps grid=false and the ENGINE stays ground truth
bit-for-bit (the M9 ASCII identity and the M14 tab stops ride untouched — and
the tab's stop arithmetic is cell-exact in the walk too). ONE arithmetic then
feeds everything: `xInLine` (cells), `colAtLineX` (nearest boundary, tie to
LEFT — the v1 floor face), `positionAt` both branches, `xInWrapped`, caret/
selection/inlay/hover/popup anchors (they all already rode xForCol — zero
new consumers), and `paintGridLine` (one drawText per cell plateau — the
shaper gets every atom whole — with a narrow-run merge that makes the ASCII
leg of a grid line paint as one call again; a tab inside a grid paint is
drawn as its own cells of spaces, since drawText's tab handling is the
painter's, not the grid's). THE WRAP AXIS: `measureWrap`'s token leg now
walks `QTextBoundaryFinder::Word` (the W0 lesson — trust the public ICU
face), so every ideograph is a break unit and a CJK paragraph WRAPS instead
of overflowing as one monster token; the documented consequence is that
Latin tokens also split at ICU's punctuation/digit seams (v1 split only at
whitespace) — a behavior change accepted as part of the same face, pinned by
the v1 wrap pins still standing byte-identical on plain-word fixtures. THE
DEFECT THE PINS CAUGHT FIRST: the grid trigger first compared ATOM COUNT to
unit count and missed the single-wide-ideograph line (漢 = 1 unit, 1 atom —
"uniform" → engine), so the whole Han axis silently kept engine advances;
the check is now per atom (`w != 1 || units != 1`), and ❤+VS16 (2 units, 2
cells — counts EQUAL) shows the other direction of the same trap. THE FLIP
PAIR (named, not silent): `caretXFollowsClusterAdvances` +
`mouseClickSnapsToClusterEdges` were the M2 pins of "x follows the ENGINE's
cluster advance" (family = 14.875 px); W1 replaces the truth source — the
family span is EXACTLY 2 cells, mid-atom columns answer the atom's LEFT
edge, and a click in a wide cluster's second cell lands AFTER the cluster
(the old "pixel short of the end floors to the start" face was the advance
ending mid-cell). Motion/backspace semantics ride the finder and did NOT
move (pinned inside the same slots). FOUR NEW W1 SLOTS pin the faces: Han
cells+clicks, combining zero-cells, the emoji-atom faces (flag pair 4 units
→ 1 atom → 2 cells; the 漢 sandwich proves CJK never joins an emoji atom;
VS16 vs bare ❤), and the tab/ambiguous legs — plus `w1CjkParagraphWraps-
PerCluster` pinning the wrap axis with derived row math and a row-2 click.
NAMED ABSENCES the close records instead of pretending: the diff ORIGINAL
column keeps the v1 engine geometry (its `ol` chain is a separate layout —
the modified side is the grid's), the IM preedit's caret offset still rides
`horizontalAdvance(preedit_)` (uncommitted text, engine ink), phantom cells
past the layout budget stay 1 unit = 1 cell, and the ink-gap pixel face is
NOT pinned — the gap size is a font-metric property, and the paint/geometry
coherence is a one-arithmetic fact (paintGridLine, xInLine, positionAt,
wrap ALL read the same cumCells; no second source exists to disagree).
The wheel half: the version pair + pydemo's fourth moved to 1.23.0 together
and the wheel rebuilt (W1 lives in libqmn_view, which the wheel ships); the
bound surface grew by NOTHING, so no copy of the three needed an edit.
**W2 IS THE OPEN CAR** — its own turn opens it; the pre-audit already
recorded that W2-A (inline preedit, buffer-clean, dotted underline) is
ALREADY the shipped shape, so W2 opens to VERIFY, not to build.

**W2 CLOSED 2027-01-01 AS AN AUDIT — the pre-audit held: the owner's frozen
answer is the shipped shape, ZERO code changed, NO version literal moved
(the audit ships nothing; W1's 1.23.0 is the shipped state), ctest stayed
TEN at 10/10 (the full clean-build run at the W1 close re-witnesses the IME
slots whole).** WHAT THE OPENING VERIFIED, leg by leg, at the CURRENT sites
(the pre-audit's line numbers went stale at W1 — corrected at the site, the
U1-record shape): `inputMethodEvent` (CodeEditor.cpp:10091) routes a
non-empty commit through `insertTextAtCaret` — ONE recorded op, surrogate-
safe and UNDO-BRACKETED, i.e. commit is one ordinary insertion in one undo
group exactly as W2-A froze — and assigns the preedit AFTER the insert on
purpose (the insert's own setCaret ends the old composition); the preedit
NEVER reaches the model (`imePreeditStaysOutOfBufferUntilCommit` pins the
buffer and caret untouched across preedit, partial-commit and cancel).
THE OVERLAY paints AT THE CARET with Qt's own dotted underline (:7656-
7670), wrap- and fold-aware (it rides the caret's OWN slot, same M13/M25
law as the caret itself), and `ensureCaretVisible` runs after every IM
event because the preedit can overflow the viewport. THE QUERIES (:10105):
`ImEnabled` TRUE (a StrongFocus widget always composes), `ImCursorRectangle`
trails the PREEDIT, not the buffer caret (`imeQueriesTrackCaretAndPreedit`
pins it, and the stale-preedit leg of the sibling slot pins the anchor
against `xForCol` — under W1 that expectation is GRID truth, so the IME
anchor rode W1 for free, pinned, not assumed), `ImCurrentSelection` answers
the selection; the rest delegates to QWidget. STALE COMPOSITION ENDS at
every deliberate face: caret move (setCaret :1208, motion keys :1246),
programmatic replace (:686), undo/redo mark application (:1875), typing
(the insert's setCaret). THE PINS: three IME slots (commit + CJK backspace
cluster leg, buffer-clean + cancel + stale-anchor leg, query leg) — the
pre-audit's "~:1384+" is now :1523-1620. THE GAPS THE OPENING WAS PROMISED
TO FIND, ANSWERED HONESTLY: THE CANDIDATE WINDOW is the IM SERVER's — the
view's whole job is the anchor, pinned; owning a popup here would fight
fcitx/ibus, not fill a hole. PER-IME BEHAVIORS: ctest NEVER runs a live IM
— there is no fcitx/ibus CI guarantee, the same class as no-clangd and
no-path-compiler — the pins SYNTHESIZE `QInputMethodEvent` (the fakeserver/
faketask class of far side); a live-ritual face exists only as the owner's
desktop act. THE `QInputMethodEvent` replacement start/length are UNUSED —
they address attribute ranges INSIDE the preedit, and v1 renders the whole
preedit unstyled; the reason is at the site, an honest absence, not a
gap. PREEDIT-INTERNAL OFFSETS ride the engine advance — W1's named absence,
carried, not re-litigated. THE STALE LINE NUMBERS themselves are the one
defect this audit fixed by RECORD, not code.

**THE GATE 6 QUESTION IS THE OWNER'S, ASKED AT W2's CLOSE: the ordered
train W0 → W1 → W2 is COMPLETE as ordered (W0 closed as an audit, W1
shipped at 1.23.0, W2 closed as an audit) — does GATE 6 CLOSE, or grow
another car?** No car was ordered beyond W2 at the opening; the carried
seeds (U3/U4, symbol quick-open, per-producer diagnostics, blame, GATE 3's
deferred S2/Py) stay seeds until named. **THE OWNER ANSWERED THE SAME DAY
(2027-01-01): GATE 6 CLOSES** — the CLOSED banner stands at the top of this
section.

# GATE 7 — the SEEDED list (opened 2027-01-01, owner decision)

> **CLOSED 2027-01-01 AT v1.26.0 BY OWNER DECISION** — asked the question
> at CAR M's close ("закрываем этап или добавляем новую работу?"), the
> owner answered the same day: the gate CLOSES, no further car. All three
> seeded cars shipped in the seeded order: S at 1.24.0, P at 1.25.0, M at
> 1.26.0. NO LEDGER ENTRY is open at this close. NO TRAIN IS OPEN: the
> next train is the owner's to name. The seeds its opening record would
> read are already written down: the in-line inlay-hint axis (U1's
> deferral + U1's opening named absence "SPACE INSIDE THE LINE" — a gate-
> sized mapping primitive, not a car), U3 the diff tab and U4 blame (GATE
> 5's demotions), M-4 the PyPI publish (DEFERRED by the owner's А answer
> at CAR M's opening), and any future Python-consumer ask, which now
> stands on pydemo — the real Python consumer whose naming lifted S2/Py.
> The gate's own records (S/P/M openings and closes) stay WHOLE below as
> the design record, not as orders of battle.

**OPENING RECORD, written before any code.** The owner, reading the new
plain-language dashboard (`STATUS.md`), chose its parked entries and their
ORDER (his words: «Из отложенного предлагаю реализовать пп. 1,2,5. По
порядку. Пункты 3,4 — не в приоритете»):

1. **CAR S — symbol quick-open**: search functions/classes from the IDE's
   Ctrl+P face. Stands on the carried seed `LspHub::requestWorkspaceSymbol`
   (the door the I2/I3 records carried to "the car that asks" — this is
   that car). Eleventh feature door, the I3 shape (raw Reply through a
   std::function handler, featureGate LOCAL refusals, the
   `workspaceSymbolProvider` capability gate) — it DROPS from the wheel by
   type absence (an honest C++-only absence, the I3 counter-case), so the
   three binding copies and the shelf literal stay untouched. The UI home
   is the quick-open box with the `@` prefix (VS Code's convention; NO new
   chord — the popup's own input, the frozen view table never sees it).
2. **CAR P — per-producer gutter marks**: replaces the recorded I4
   coexistence limit (an LspHub whole-list `published` paint EVICTING task
   rows — recorded as the limit, never pinned as a pass). The M5 feed's
   merge/restore posture (DapHub) is the shape to grow.
3. **CAR M — the demo mirror**: the python demo matching the C++ showcase
   door-for-door — this RE-OPENS GATE 3's deferred S2/Py (the deferral +
   revisit records live in `PLAN-archive.md`'s S2/Py sections; the owner's
   pick LIFTS the deferral by naming the work).

Ceremony: TOTAL MINIMUM (GATE 5's owner decision rides) — a clean build +
green full ctest closes a car; records are a paragraph. Version: MINOR per
car; wheel half at discretion, pydemo's fourth literal kept resolvable.

**THE CEREMONY FOR THIS TRAIN (owner decision, repeated here where cars will
read it):** a car closes on a clean build + green full ctest. Pins ride (the
layer's tests still pin faces — that is what green MEANS), but mutation-
control batches, RECORD blocks, and the full close ride are at discretion.
Each CAR still gets a few-line opening record with its semantics questions to
the owner in the owner's language before code; here the train-level answers
above already froze the big three.

---

## CAR S CLOSED 2027-01-01 at 1.24.0 — symbol quick-open (the '@' face)

The ELEVENTH feature door `LspHub::requestWorkspaceSymbol(editor, query,
handler)` rides the I3 shape exactly: featureGate resolves the focused tab's
server (the workspace query addresses the server's INDEX, not one document's
text, and the gate's flush still rides — a sibling with a stale-text window
would be the odd one out), the `workspaceSymbolProvider` capability gate,
LOCAL refusals fire the handler synchronously and the door returns 0. The
client declares `workspace.symbol {}` in initialize — presence-only honesty
(the rows show name + container + location, NOTHING keyed by kind or
resolve; the car-C claim law), and the fake EXIT-2s if a provider is asked
while the client declared nothing (the conversation-nobody-had tripwire,
carried to the workspace half). It DROPS from the wheel by type absence
(std::function handler) — the ELEVENTH honest C++-only absence: the three
binding copies untouched, the shelf literal STAYS 1.2.0, codegen unchanged.
THE UI (the opening's answer): the quick-open box's `@` prefix switches the
pool — NO new chord, the popup's own text; laws ride the file pool's and the
outline's: ONE rank entry point bumps the generation (a superseded '@' answer
never paints over ANY pool), the still-starting face re-posts bounded at the
outline's cap reading the popup's CURRENT text, the cap
`kQuickOpenSymbolMaxRows = 50` COUNTS AND SHOWS its excess, the SERVER's
order is kept (a local re-rank would fight it — v1), a refusal is LOUD in
the popup's summary in the outline's vocabulary, and activation spends
openFile + I1's public `setSelection` — ZERO new view API. THE DECODE IS AT
THE CLICK: rows keep WIRE units and decode against the mirror that EXISTS
NOW (the syncer's, else the document's) — an answer outlives nothing it is
not honest about. Far side (tst_lsp, 104→106): the pinned fixture arrives
WHOLE (containerName + the non-spec `xtra` member — the door CARRIES, it
does not filter), the fake's FILTER is the witness that the query param
travels (mixed case), empty is a TRUTH (empty array, not an error), reqlog
says exactly the asks made (no auto-feed was born — the refresh policy is
the popup's, in the app), and the two LOCAL refusals keep the wire silent
(exit-2 far side + reqlog 0). Window face (tst_ide, 102→104): the prefix
switches pools, rows label `name (container) · file:line+1`, activation
lands the caret at the decoded position, the cap fires over the fake's
`many<N>` GENERATED fixture (the cap can FIRE without the fixture lying),
the key-DOWN face is the outline's idle words, and a late in-flight answer
dies at the guard while the file rows stand. TWO CONTROLS RAN, both with
teeth: C-S1 (client claim removed → the fake exits 2 and the drills die —
the claim round trip is load-bearing), C-S2 (fake filter made
case-sensitive → the mixed-case pin shouts) — AND THE RESTORATION TRAP
THEY TAUGHT, RECORDED BECAUSE IT BIT: restoring a mutated file by `mv`
puts back its PRE-mutation mtime, ninja reads the mutated objects as
"up to date" and the NEXT green-looking run was still running the mutant
(three false reds, then the face named itself — "attempt 1" with a READY
server was the fake dead at its claim tripwire). THE LAW: after reverting
a mutation, assert the mutated TEXT absent, `touch` the file (or patch in
place), and confirm the build ACTUALLY rebuilt before believing any run.
The reqlog oracle grew `workspace/*` (the hub's first workspace-level
request). ctest STAYS TEN at 10/10 (136.81 s at the close tree, wall-clock,
never a budget); the three version literals went 1.23.0 → 1.24.0 together
and the wheel rebuilt at 1.24.0 (pydemo's fourth literal re-pointed).
NAMED ABSENCES: the '@' face needs an OPEN tab (the answer owner is a
server, and a hub without one has no resolver — the outline's limit,
restated); no symbolKind faces (the claim says so); no palette row for
symbols (one lever — the popup — was the opening's answer).

---

## CAR P — per-producer problem marks (OPENED 2027-01-01; machines P-1 storage, P-2 layout+tooltip)

The I4 coexistence limit is the seed; the owner grew it into a face (his
answers, 2027-01-01, asked in his language with worked examples):
(1) EVERY LINE carries the FULL list of its problem marks (per-producer
buckets in the view); the gutter icon is only the FACE, the list is the
truth. (2) The TOOLTIP aggregates ALL marks of the line EXCEPT the git
stripes — so no ordering is needed there. (3) The icon rule for the shared
problems column is RULE A: the SOURCE outranks severity (build > debugger >
LSP/unknown), severity orders INSIDE one source; the owner chose A over B
knowing the one diverging cell (LSP error + build warning reads YELLOW —
the compiler trusted over the server; the tooltip says the rest).
(4) Layout = the owner's variant Y: a THIN git gutter of its own (the
stripes LEAVE the fold zone), the line-number gutter DECORATED with the
breakpoint dot at its left edge (bookmarks reserved, NOT built — the
feature does not exist), one shared problems column right of the numbers
(LSP + build + debugger diagnostics), the fold zone unchanged. This FLIPS
I5's byte-identical-geometry law as a NAMED pair (the W1 precedent — the
stripe column is a new chrome zone, `contentLeft`/`foldZoneLeft` shift,
the diff-mode frame is re-derived).
(5) The silent assumptions stand: P-1 (nobody evicts anybody + the
per-line list) lands first, P-2 (layout + tooltip + Rule-A paint) follows;
one CAR, one close, one version bump.

P-1 design (view): buckets keyed by `Diagnostic.source` (the label carried
opaquely since 1.8.0 — the hook always existed); new doors
`setDiagnosticsForSource(source, list)` / `diagnosticsAtLine(line)` /
`setDiagnosticSourcePriority(order)`; the legacy `setDiagnostics(list)`
keeps its wheel contract and replaces the ANONYMOUS bucket only; the paint
comparator becomes (source-rank, severity) and with an EMPTY priority list
it is the old severity-only comparator — old pins byte-identical. All new
doors are plain-Qt on an already-bound class (m7: no three-copies edit;
they CROSS the wheel additively — the wheel-face freeze allows additive).
LspHub replaces ONLY the labels its own publish named (a vanished label
clears — per-registration label memory); DapHub feeds bucket `"dap"`; the
IDE feeds bucket `"qmn-tasks"` and arms the priority list (tasks first,
`"dap"` second, everything else last = Rule A in app vocabulary). The I4
"merge over foreign / restore exactly" app-side pins FLIP to bucket doors
as a named pair, and the recorded coexistence limit (an LspHub whole-list
publish evicting task rows) becomes a PINNED PASS — the reason this car
exists.

**CAR P CLOSED 2027-01-01 AT 1.25.0 (both machines landed; one car, one
close, one bump).**

P-1 CLOSED at its machine commit (no version moved): `setDiagnosticsForSource`
buckets per producer label in the view (an EMPTY feed retires the bucket;
the legacy door owns the ANONYMOUS one), `diagnosticsAtLine` face list +
`setDiagnosticSourcePriority` ranks, and the paint dot became the HEAD of
the line's list under `diagFaceLess` (source-rank, then severity — an EMPTY
priority list leaves the pre-car severity-only `worst` walk byte-identical,
every pre-car pin unchanged). LspHub gained ONE grouping helper
(`applyServerDiagnostics` + `Registration::publishedLabels`) used by EVERY
paint/clear route (push, pull, pull-refused fallback, server-death, the D5
join replay): a report replaces only its own labels, a vanished label
clears. DapHub's read-merge-restore and the IDE's task merge/restore walks
COLLAPSED to the one bucket door. Pins: tst_codeeditor +2 slots; tst_ide
grew `p1ServerPublishKeepsTaskRowsOnTheSameTab` (live fakeserver push over
the SAME tab as a build feed — the task rows stand, and the shared line's
face is the build's WARNING over the server's Error, RULE A end-to-end),
and the I4 merge/restore pin FLIPPED to the bucket door as the named pair.

P-2 CLOSED (layout Y + tooltip): two PERMANENT chrome columns whenever the
gutter is on — `baseMarksGutterWidth()` (the thin stripe column, the
gutter's leftmost strip in BOTH frames) and `diagnosticsGutterWidth()`
(right of the digits, left of the fold zone) — so I5's geometry law moved
from "the stripe is inside the fold zone" to "the columns are permanent":
arming a base, feeding a producer or setting a priority moves NO glyph.
The stripe doors re-pointed (left = padding_, budget = the column's width;
`foldTriangleHalfExtent` stays the fold paint's own law); the diff flip
frame (`foldZoneLeft` chrome branch, `diffFrame.left`) grew the column;
the breakpoint dot decorates the number column's left edge. THE FLIP PAIR
is pinned, not silent: `baseStripePaintsInsideTheFoldZoneLeftStrip` became
`baseStripePaintsInItsOwnLeftColumn` (stripe flush at padding_, stripe-free
fold zone pinned as the other half), the eof-delete hairline and the theme
override scans moved with it, `m3frame` (the M3 independent probe frame)
re-derives the new left, and `diffWrapOriginalFragmentClicks...` WIDENS the
widget by the two new pads — the read window pays the chrome cost, recorded
at the site, not smoothed. The TOOLTIP is one view door
(`gutterMarksTooltipAt(QPoint)`) + the QToolTip hook (hide-own discipline;
leave retires it): the line's FULL list, face order, breakpoint row leads,
messages VERBATIM, sources in brackets; base marks EXCLUDED (the owner's
law); live tooltip WIDGETS are not pinned (the no-live-IM class), the DOOR
is. THE LAW'S TEETH PROVED THEMSELVES AGAIN: my first door name was
`gitGutterWidth` and the i6 grep-as-data leg SHOUTED at the VCS piece in a
view header line — the rename to the base-marks family is the fix, and the
scan is the reason it never shipped.

THE WHEEL HALF (the doors are plain Qt on the ALREADY-bound class — m7's
precedent, THREE COPIES untouched): the codegen audit read BOTH ways —
generated set UNCHANGED at 67 files; the rejected set grew by EXACTLY FOUR
NAMED lines against the stale U2-4 baseline (1825 → 1829): CAR S's
`requestWorkspaceSymbol` FeatureHandler line + THREE GATE 6 W1 GeoSlot
PRIVATE-door lines (the U0 fact re-confirmed: private view doors DO surface
when their type is unresolvable). THE STALE-BASELINE LESSON, recorded: the
1825 figure predates W1 and CAR S — an identity claim must name the
baseline's TREE, and a `comm` diff with named additions is the honest form.
ZERO car P lines in the log = everything crossed; the crossing is pinned
FROM PYTHON (smoke: buckets fed with labels, the empty-retire, the
anonymous-bucket rule, priority round-trip, at-line face order, the exact
tooltip string, the two chrome-width doors as ints; parity: the
honest-absence PAIR — seven invented shim names absent from instance AND
class, seven raw names present, `qmn.Diagnostic` stays NESTED). THREE
WHEEL CONTROLS with teeth (W1 flip the at-line expectation → AssertionError
PRINTED the record list; W2 inject `set_diagnostics_for_source` on the
shim → the absence loop shouted; W3 typo the raw door → the presence loop
shouted), on COPIES against the INSTALLED repaired wheel, unmutated
baselines green BEFORE and AFTER.

CONTROLS, nine C++ runs (four at P-1, five at P-2), ALL with teeth, all
restored from SAVED COPIES and re-greened. THE PAIR-COMPOSITION FACT (the
batch's best find): reviving the I4 eviction needed mutations on BOTH
sides at once (glue whole-list paint + pre-car view body) — either half
alone is INERT, because the new view's legacy door writes only the
ANONYMOUS bucket and absorbs the old glue call. A single-side "restore the
old call" control is a FAKE tooth. THE HARNESS INCIDENT (the named class,
paid again): the first control stand reverted mutants with
`git checkout -- TARGET` — three files carrying this car's UNCOMMITTED work
went to HEAD and were re-applied from the transcript; a second stand's file
list parsed EMPTY (`cut -f3` against `# FILE=`), mutated with no backup and
"restored" nothing, and produced four verdicts over a polluted tree until
the anchor counts and the post-restore mutant greps caught it. THE LAW,
restated where it already lives: a mutation harness backs up the file's
CURRENT BYTES, restores from the COPY, asserts the mutant text absent, and
FAILS LOUDLY when its own bookkeeping fails.

THE CLOSE: the two package literals + pydemo's fourth went 1.24.0 → 1.25.0
(MINOR — additive Python-visible growth on an already-bound class; the
SHELF literal STAYS 1.2.0 — the new surface is VIEW, the shelf's own doors
are untouched), the wheel rebuilt green (smoke + parity, Qt delta empty),
pydemo's headless smoke green (the `uv lock --upgrade-package qmn-native`
hash trap, hit and known), the packaging smoke ran THREE consumer legs
green with ZERO `internal_diff` hits, tst_codeeditor reads 321 passed /
0 failed / 2 skipped (the 2 the standing X11 pair), tst_ide 105 / 0 / 0,
and ctest STAYS TEN at 10/10 (one full-run `diff` cap timeout under build
load was re-checked the U2-3 way — Release CONFIRMED at the cache FIRST,
then standalone 29/0 and a full green re-run; wall-clock, never a budget).
NAMED ABSENCES the next car reads: bookmarks are NOT built (the number
column's decoration is the reserved seat, the owner's answer); the
tooltip's words are the VIEW's own (English severity words + the producer's
message verbatim + `[source]`) — app-chrome phrasing stays an app question;
and the live QToolTip widget is never pinned in ctest.

---

## CAR M — the demo mirror (OPENED 2027-01-01; lifts GATE 3's S2 deferral; the Py half is an OWNER QUESTION at this opening)

The owner's GATE 7 seed named this car; naming the work LIFTS the S2
DEFERRAL (the revisit rule in `PLAN-archive.md`'s S2 section: "if a real
Python consumer shows up, S2 un-defers as pre-booked, unchanged" — the
owner's pick IS that showing-up). The pre-booked contract stands: pydemo
mirrors qmn-demo DOOR-FOR-DOOR — the same CLI flags, the same Russian UX,
the same status-bar routes, tour legs mirroring S1's pin list.

**THE OPENING AUDIT (measured at this opening, before any code).** THE
GAP: pydemo today carries `files` + `--exit-after-ms` + the J3 headless
`--diff-hunks` walk + tabs/settings/status bar. qmn-demo carries, on top:
`--diff A B` (the DIFF TRIO UI), `--lsp` (built-in clangd spec +
`.qmn/lsp.json` fold + popup triggers), `--dap <adapter>` + `--dap-arg` +
`--dap-program` (the debug-step doors), repeatable `--grammar` +
`--grammar-id/-symbol/-lang/-lang-for-suffix`, `--tour` (the 14-row
scripted pin table over the frozen built-in corpus), and the
Файл->«Загрузить грамматику…» menu row.

**THE WHEEL AUDIT — every door the mirror needs ALREADY CROSSES (read
off the CAR P codegen log, ZERO new wheel surface expected):** the diff
trio rides `qmn.Monaco.open_diffs` (shipped at M10) — and the F7/
Shift+F7 hunk chords live IN THE VIEW's frozen key table
(CodeEditor.cpp:9802), so Python inherits them for free; the grammar
doors (`registerGrammar`/`loadGrammar`/`grammarAddress`/
`unregisterGrammar`/`setCaptureRole`) are qintptr-type-erased on the
bound class and carry ZERO rejected lines; `ProjectSession`/`LspHub`/
`DapHub` + the four S1 control doors + the answer doors crossed at G3/
E2/S1; the auto-popup rides and the diagnostics paint are GLUE-side, no
`std::function` crosses at the demo's route. THE ATTACH-CTOR lifetime
question (S1-4) is NOT needed here: the trio is ONE editor in diff mode
per tab (`open_diffs`), not multi-view — that question stays open,
unchanged, for whoever wants Python multi-view.

**MACHINES:** M-1 the CLI + the diff trio + the grammar doors (argparse
grows the same flags; Python loads a grammar `.so` via ctypes and hands
the ADDRESS through the bound door — the tour's bogus-grammar leg needs
it); M-2 the `--lsp` + `--dap` rides from the wheel (the built-in clangd
spec + the `.qmn/lsp.json` fold read in Python; the DAP ride legs);
M-3 the `--tour` mirror (S1's pin list re-pinned through the wheel's
doors, honest SKIPs, exit NONZERO at the first failed pin — a LIVE
ritual, NEVER a ctest entry, the S1 law rides). M-4 (the Py half,
test.pypi.org publish) is NOT started — the owner's answer at this
opening decides.

**LAWS THAT RIDE UNCHANGED:** pydemo is a uv project, never built by
CMake; the headless `--exit-after-ms` green run stays the close ritual;
the FOURTH literal + the uv hash trap; tour/dapfake/clangd legs SKIP
honestly and are never ctest; the same Russian UX strings, byte-copied
from MainWindow.cpp where the C++ demo names an action.

**CAR M CLOSED 2027-01-01 at v1.26.0 (the single-car close; machines
M-1/M-2/M-3 landed together, M-4 stays DEFERRED by the owner's А answer
at this opening — the PyPI publish remains a NAMED ABSENCE).** THE
MIRROR IS DOOR-FOR-DOOR AND THE AUDIT PROVES IT: the two `--help` faces
were DIFFED as data — the three findings are NAMED, not smoothed:
`--diff` sits outside argparse in BOTH drivers (a pre-scan token, so
pydemo's usage line missed it — the C++ description sentence was mirrored
into the argparse description; the refusal wording + exit 1 already rode
verbatim from S1-1), `--help-all` is the Qt parser's OWN option
(argparse has no sibling — an honest absence), and `--diff-hunks` is
pydemo's own J3 door with NO C++ CLI face. M-1: the trio (3 tabs, `B ⇄ A`
title, session uris stay 2 — the duplicate uri IS the C++ shape), the
grammar doors (ctypes loads the `.so`, the ADDRESS rides the qintptr
door; the id derivation mirrors the view loader: strip `lib`, non-
alnum→`_`, lower), and pydemo's LOCAL `language_for_suffix` copy DIED —
the session's seeded table is the ONE source. M-2: `--lsp`/`--dap` rides
through the shelf; the DAP session auto-starts at the first tab with the
fixed {2,6} pair BEFORE `startDebugging`, ride actions queue on session
events at a 300 ms beat, `closeEvent` disarms both hubs. THE PREFIX BUG
THE CAR OWNS: the first mirror spelled the status prefixes CYRILLIC
("ЛСП:/ДАП:") — the C++ demo speaks LATIN "LSP:"/"DAP:"; fifteen strings
went byte-correct. THE BYTE-COPY LAW BITES ON LATIN TOO. M-3: pydemo
grew `tour.py` — S1's 14-row pin table re-spoken through the wheel's
doors, the same spin law (processEvents + 20 ms + deadline), raw QKeyEvents,
the table on stderr, exit NONZERO at the first failed pin, NEVER a ctest
entry. THE MIRROR WITNESS IS A DIFF, NOT A CLAIM: under identical
scoping (`QMN_TOUR_NO_LIVE_DAP=1`) the two drivers print TABLES THAT ARE
BYTE-IDENTICAL (`diff` clean, 13 PASS + 1 SKIP, both exit 0), and on the
FULL live faces both drivers agree leg-for-leg — clangd PASSes with the
same decoration count, and the dap-lldb-dap leg FAILS with the SAME
recorded face on both sides (the tour launches tour.py itself,
unlaunchable without a shebang — S1-4's honest weak point rides into the
mirror UNCHANGED, and QMN_TOUR_NO_LIVE_DAP=1 prints it as a skip). THE
FIXTURE FACT M-2's probe earned: dapfake needs its MODE argument —
a bare spawn answers `initialize failed: process exited with code 2`;
the C++ tour's {steps2, tourPy, 3, 6, 4} list is what the mirror hands.
THREE MUTATION CONTROLS WITH TEETH on the tour pins (caret {2,5}→{2,6},
F7-walk first expectation 1→2, hint {2,1}→{2,2} — each shouted at its
OWN leg: FAIL 11/5/11), reverted clean and re-greened. THE CLOSE:
CAR M touched ZERO C++/binding files (the git-status witness) — the
codegen face is byte-identical BY CONSTRUCTION — and the close moved the
TWO package literals + pydemo's FOURTH, 1.25.0 → 1.26.0, rebuilt the
wheel green (smoke + parity, Qt delta EMPTY), re-ran the pydemo headless
smoke (exit 0) and the tour (exit 0) ON THE FINAL WHEEL, `uv lock
--upgrade-package qmn-native` (the hash trap, hit and known), and full
ctest read 10/10 (one `diff` slot failed the batch and passed standalone
twice — Release confirmed at the site first, the U2-3 law; a timing
class, never a budget). **THE GATE 7 QUESTION IS THE OWNER'S, ASKED AT
THE CLOSE: CAR S, CAR P and CAR M — the three seeded cars — are all
closed. Does GATE 7 close, or grow another car?**

---

# GATE 8 — the PORT train (opened 2027-01-01, owner request)

> **CLOSED 2027-01-02 BY OWNER DECISION** — the two ordered cars shipped
> complete as ordered: CAR L67 (the Linux wheel against PySide6/Qt 6.7.3,
> `1.26.0+qt67`) CLOSED 2027-01-01, CAR WIN (the Windows line) CLOSED
> 2027-01-02 with the END-TO-END green Windows run 74 (`a6e5e7f`) and the
> `win_amd64` wheel as the job's artifact. The gate's ONE named open item
> — test-portability across fonts and Qt versions on the arch/ubuntu CI
> legs — was worked and CLOSED the same day (close block at the foot of
> this section, commit `de4497a`), witnessed by host + the arch twin + the
> ubuntu twin all at 10/10. Asked the Russian gate-close question after
> that, the owner answered the same day: the gate CLOSES, no further car.
> NO version moved at this close (the `+qt67` tag is an identity segment,
> the package stays 1.26.0); NO public C++/wheel surface was added all
> gate. NO LEDGER ENTRY is open at this close. NO TRAIN IS OPEN: the next
> train is the owner's to name. The seeds an opening record would read
> are already written down: U1 virtual space (with its named "SPACE
> INSIDE THE LINE" gate-sized primitive), U3 the diff tab, U4 blame, the
> PyPI publish (M-4, deferred), symbol quick-open behind
> `LspHub::requestWorkspaceSymbol`, and per-producer diagnostics behind
> the LspHub/tasks coexistence limit. The gate's own records (L67 + CAR
> WIN openings/closes and the portability block) stay WHOLE below as the
> design record.

**OPENING RECORD, written before any code.** The owner: «возникла
потребность использовать редактор в другом проекте» — required face:
syntax highlighting, folding, two themes (light/dark); platform PySide6
**Qt 6.7.3**, Linux AND Windows. The three opening questions went out in
Russian and were ANSWERED at the opening: (1) the consumer project is
PINNED to PySide6 6.7.3 — it will not move to 6.12, so a wheel for 6.7.3
IS to be built; (2) Windows — «нужен — записываем работу»; (3) the five
shipped languages + the NATIVE `qmn.CodeEditor` API (the Monaco shim is
not the consumer's route).

**THE OPENING AUDIT (measured at this opening, before any code).** THE
FEATURE HALF NEEDS NOTHING: highlighting (the five grammars), folding
(grammar fold queries + the indent-scan fallback, `toggleFold`), and the
theme presets (`CodeEditorTheme::applyPreset` Light/Dark/Default, `kind()`
tracking) are ALL SHIPPED and ALL ALREADY CROSS the wheel — ZERO new
public surface is expected for the whole gate. The C++ Qt floor is 6.6
(README), so Qt 6.7.3 is inside the floor — but this gate runs the FIRST
real build under 6.7.x, so any C++ surprise is a FINDING recorded at the
site, not a foregone conclusion.
THE WHEEL-PIN FACT (the project's own measured law): a built wheel
carries `libpyside6.abi3.so.6.12` + `libshiboken6.abi3.so.6.12` in its
DT_NEEDED and Qt_6.12 versioned symbol references — ONE wheel per PySide6
SERIES; the 6.12 wheel CANNOT load under PySide6 6.7.3. The ask is
therefore a second wheel built against PySide6 6.7.3 + matching Qt 6.7.3.
THE 6.7.3 PROBE FACTS (fetched at this opening, read-only): the Yandex
mirror serves Qt 6.7.3 desktop linux_gcc_64 under
`.../desktop/qt6_673/qt.qt6.673.linux_gcc_64/`, revision
`6.7.3-0-202409200836`, archives `qtbase-Linux-RHEL_8_8-GCC-Linux-RHEL_8_8-X86_64.7z`
(RHEL 8.8 base — glibc 2.28, BELOW our Rocky 9 floor, harmless) and
`icu-linux-Rhel8.6-x86_64.7z` — the SAME ICU file the 6.12 line already
unpacks. The 6.7 layout is per-module package dirs (6.12's single-package
layout is what aqt 3.3.0 cannot parse — the Dockerfile record). PyPI
carries `PySide6-Essentials==6.7.3` and `shiboken6_generator==6.7.3`
(manylinux_2_28; the generator ALSO ships win_amd64 — the Windows
generator runs natively on Windows: a probed fact at this opening, not
yet spent).

**RISKS READ BEFORE CODE.** (1) SHIBOKEN GENERATION IS NOT THE SAME ON
6.7: the "smart enums emitted inside the owner class's TU" behaviour is
6.8+ (the I5 record); the 6.7 generator may emit a DIFFERENT generated-
file set, and `bindings/CMakeLists.txt` carries a HAND-WRITTEN `_generated`
TU list — a wrong list is the 1.7.0 silent-drift class (configures clean,
compiles nothing, dies at import with an undefined symbol). Counter: the
6.7 build regenerates the TU list from the generator's OWN file list and
asserts it against the copy's CMakeLists BEFORE compiling — the confirmed-
prediction ritual spent by a machine. (2) THE REPO LITERALS STAY UNTOUCHED:
the 6.7 wheel is built from a COPY inside the container (the mutation-
harness law, paid twice in GATE 6/7), where the three pyproject pins (build
requires, runtime `~=6.7.0`, the auditwheel-exclude SONAMEs `.so.6.7`) and
the version identity get rewritten; the shipped repo pins stay 6.12.
(3) WHEEL IDENTITY: two same-version wheels for different PySide6 series
IS the 1.8.0/1.9.0 artifact-ambiguity class — the 6.7 wheel carries a PEP
440 local version (`1.26.0+qt67`) and lands in `dist/qt67/`; pydemo's
fourth literal STAYS on the 6.12 wheel (its venv is 6.12). (4) The one-Qt-
at-runtime rule and its maps-smoke ride the 6.7 line UNCHANGED.

**CARS:**
- **CAR L67 — the Linux wheel for PySide6 6.7.3.** Machines: L67-1 the
  container variant (the Dockerfile parameterized by build ARGS whose
  DEFAULTS keep the 6.12 line byte-for-byte; the 6.7.3 profile names the
  mirror archives above); L67-2 the copy-build: pins rewritten in the copy,
  the generated-TU-list assert, `+qt67` identity, auditwheel repair, and a
  GREEN smoke + parity against the repaired 6.7 wheel IN the 6.7 container
  (that green is the car's close witness; a consumer-facing install line +
  the wheel's location ride the close). No C++ change is expected.
- **CAR WIN — the Windows build line — CLOSED 2027-01-02** (run 74,
  commit `a6e5e7f`: `windows-port67` green END-TO-END - the fourteenth
  fix landed and the last leg, the consumer one-Qt witness, read
  honestly on the runner; the wheel `qmn_native-1.26.0+qt67-cp310-
  abi3-win_amd64.whl` rides as the job's artifact; NO version moved -
  the `+qt67` identity tag is not a package bump; the close record is
  the finding chain below, all fourteen fixed at their sites).
  Its OWN opening record is written
  BEFORE any Windows code, and its opening carries ONE owner question in
  Russian: a PREBUILT wheel (needs a Windows build machine: CI or the
  owner's box) vs a BUILD RECIPE (CMake + the pip pins + the same
  three-copies law) validated by us only on the Linux half. THE QUESTION
  WAS ASKED AND ANSWERED THE SAME DAY (2027-01-01, at CAR L67's run): the
  owner took «готовый пакет» — WE build the wheel (GitHub CI's Windows
  runners are the proposed machine — free, already the fleet's source of
  truth) and hand the consumer the finished file; a build-it-yourself
  recipe is NOT the deliverable. Facts already
  read: shiboken6_generator 6.7.3 ships win_amd64; the Qt floor rides; the
  missing-monospace-font trap is a Linux-image issue Windows does not
  share; Windows has NO versioned SONAMEs, so there the `~=6.7` pin is
  the LAW holding the pairing — recorded honestly as weaker than Linux.

**CAR L67 CLOSED 2027-01-01 — NO version moved** (the `+qt67` local
segment is an identity tag; the two package literals STAY 1.26.0 and the
repo pins STAY 6.12, per the opening law). WHAT SHIPPED: the Dockerfile
is parameterized by build ARGS (PySide6 pin, Qt version, mirror base,
revision, qtbase archive name) whose DEFAULTS keep the 6.12 line — the
control REBUILT the default image from the changed Dockerfile and reads
PySide6 6.12.0, a `/opt/Qt/6.12.0/gcc_64` root resolved through the new
`current` symlink, and 12 ICU libs in its `lib/`; `build_in_container.sh` grew the 6.7.3
profile (image `qmn-binding:qt67`, one image-profile guard that names
the versions it found) and the `--wheel-port67` mode: the COPY flow the
opening mandated, the 6.7 GENERATOR runs FIRST, then
`bindings/port_pins.py` rewrites the copy's pins with EXACT hit counts
and regenerates the `_generated` TU block from the generator's OWN file
list (the diff PRINTED, never swallowed); `bindings/portcmake/` carries
the synthesized CMake package configs. THE MEASURED 6.7.x FACTS a future
port (CAR WIN included) must know: (1) the 6.7.x PySide6/shiboken
wheels ship NO CMake package files at all (the 6.12 wheels carry
`lib/cmake/...`) — hence portcmake: the 6.12 `Shiboken6ToolsMacros.cmake`
copied byte-for-byte plus three minimal Configs, and they must land
under a `lib/cmake/<Package>/` layout (a bare `cmake/<Package>` is NOT
on find_package's search path — measured, first run missed it); (2) the
6.7.x PySide6 include layout is `include/QtCore`, NOT the
`include/PySide6/QtCore` nesting the shipped CMakeLists assumes; (3) the
6.7.3 mirror's qtbase AND icu archives carry their own `<ver>/gcc_64`
paths (6.12's extract FLAT) — the Dockerfile now finds the real root and
moves ICU by locating `libicudata`; (4) `bindings/CMakeLists.txt`'s
Qt floor (6.12) re-pins to the port series in the copy (the root floor
6.6 rides unchanged). THE GENERATOR RISK READ AT THE OPENING DID NOT
MATERIALIZE: the 6.7 generator emitted the SAME 31 TU names as the
hand-written list — but the rejected-function log line count DIFFERS
across generator versions (2229 on 6.7 vs the 1825 the 6.12 line
carried), so cross-version wheel identity CANNOT ride log md5: the
witness is green smoke + parity, which it was. THE ONLY C++
INCOMPATIBILITY IS IN TEST CODE: `tst_codeeditor.cpp` builds
`QDragEnterEvent`/`QDragMoveEvent` through the QPointF ctors Qt 6.12
offers; 6.7.3's header gives those two classes QPoint only (its
`QDropEvent` base IS already QPointF) — every LIBRARY TU compiles clean
against 6.7.3. A wheel ships no test binaries, so the COPY's `tests/`
subdir is dropped from the port build (port_pins does it, assert-hit),
and the Qt-6.12-only test ctor is recorded as a NAMED ABSENCE a future
test-portability car can fix. **CORRECTED AND FIXED 2027-01-01 at the
CI-leg repairs (no car needed - the CI itself asked):** the ctor
reading was HALF TRUE. Measured against the Qt headers of every floor
this project names: the QPointF ctors of THOSE TWO classes exist ONLY
in 6.12+; 6.4.2, 6.7.3 and 6.9.2 carry ONLY the QPoint form (the
`QDropEvent` base's QPointF ctors are a different, wider story - which
is why the sentence above read "only the two classes"). The OLD test
sites had always used the QPoint ctors; the NEWER ones grew QPointF
spelling that compiles only at home. The fix is the portable spelling:
ALL drag-event constructions in `tst_codeeditor.cpp` now use the QPoint
ctors (6 sites; positions there are integer pixels by construction, so
NOTHING numeric moves), and the 6.12 deprecation warning is the named,
accepted cost. Verified: host (Qt 6.12) `tst_codeeditor` 323 passed /
0 failed / 2 skipped, full ctest 10/10; the port build still ships
without `tests/` (unchanged), but the absence is now a COST choice,
not an incompatibility. CONTROLS, NAMED: C-L1 the exact-count
harness bit on its first contact (the SONAME string lives twice in
pyproject — found-2 vs expected-1 died LOUD, then the expectation was
corrected to the measured 2); C-L2 the regen-list fixture claiming
16-of-31 emitted printed all 15 missing names under "LISTED/EMITTED"
(teeth) and the real run read "identical sets" (the witness); C-L3 the
block scanner truncated at a comment `)` — pin-repaired to a LINE rule,
re-verified; C-L4 the image-profile guard: `IMAGE=qmn-binding:0
--wheel-port67` exits 1 naming 6.12.0-vs-6.7.3 (teeth); C-L5 the
consumer highlight leg's vacuity control — the same span read with NO
language answers 0 against 10 spans / 6 kinds with cpp. THE HOST-PYTHON
FACE: PySide6 6.7.3 needs Python >=3.9,<3.13 — the Arch host's 3.14
cannot even install it (the consumer's venv must be <=3.12; the ritual
uses uv's 3.11). CLOSE WITNESSES: the repaired wheel
`dist/qt67/repaired/qmn_native-1.26.0+qt67-cp310-abi3-manylinux_2_34_x86_64.whl`
(sha256 `80e8ba40…add06`) smoke + parity GREEN INSIDE the 6.7 container
(Qt delta empty); the consumer ritual
`bindings/tests/consumer_port_check.py` (LIVE, never ctest) green in a
HOST venv carrying ONLY PySide6-Essentials 6.7.3 + the wheel — five
language legs, numeric highlight, fold toggle, Light/Dark presets,
one-Qt maps read; ctest STAYS TEN entries at 10/10 (141.43 s — this car
carries ZERO C++ source changes, the fleet witness rides). THE
CONSUMER'S INSTALL LINE: `pip install PySide6==6.7.3` plus that wheel
file (or `qmn-native==1.26.0+qt67` once the dist dir is a package
index). **CAR WIN IS THE NEXT CAR** — its owner question was answered
at this car's run (prebuilt wheel), its opening record still must be
written before any Windows code.

**CAR WIN — OPENING RECORD, written 2027-01-01 before any Windows code.**
The owner's question was already ANSWERED at CAR L67's run: the
deliverable is a PREBUILT wheel; we build it. PROBE FACTS READ AT THIS
OPENING: the Yandex mirror's Windows 6.7.3 layout is
`.../windows_x86/desktop/qt6_673/qt.qt6.673.win64_msvc2019_64/` (per-
compiler module dirs — msvc2019_64, mingw, llvm_mingw, arm64), same
revision string `6.7.3-0-202409200836`, base archive
`qtbase-Windows-Windows_10_22H2-MSVC2019-Windows-Windows_10_22H2-X86_64.7z`;
THIS module dir carries NO icu package (the Windows Qt does not ship an
ICU subtree — the Linux image's ICU step has no Windows twin); PySide6-
Essentials AND shiboken6_generator 6.7.3 both ship win_amd64 wheels
(the GATE 8 opening probe). THE BUILDING FACTS the Linux run taught,
read across: (1) the 6.7.x wheels ship NO CMake package files on ANY
platform — `bindings/portcmake/` is the same answer on Windows, and the
macro inside it is a byte-copy of the 6.12 one, version-agnostic by
construction; (2) the CI checkout IS the disposable copy the mutation
law asks for — `port_pins.py` runs against it unchanged (a GH runner
working dir is not a tree carrying the car's uncommitted work); (3)
there is NO auditwheel on Windows and NO vendored DLLs to repair: the
wheel is `win_amd64` native, and Windows carries NO versioned SONAMEs
to exclude — the runtime pairing with PySide6 6.7.x is held ONLY by the
`~=6.7.0` pin, honestly recorded as WEAKER than the Linux SONAME law.
RISKS READ BEFORE CODE: (1) MSVC compiles `src/` for the FIRST time —
everything ever built here is g++/clang; C++20 defaulted comparisons
(the diff records' `operator==`) are supported since VS2019 16.8, and
any MSVC surprise is a FINDING recorded at the site; (2) the vendored
tree-sitter amalgamation under MSVC (plain C11 — expected clean, a
finding if not); (3) the shiboken6 win_amd64 generator over our headers
— the generated-TU set is again READ from the generator's own output
(port_pins' regen assert), never assumed; (4) the headless leg: the Qt
`offscreen` platform plugin exists on Windows, but BOTH existing smoke
scripts read `/proc/self/maps` for the one-Qt law — Windows has no
`/proc`, so the maps leg needs an explicit platform branch (a KNOWN
adaptation named before code, not a surprise found at the run — the
Windows branch reads the loaded-module list instead).
MACHINES: **WIN-1** — a `windows-latest` job in `.github/workflows/
ci.yml`: VS Build Tools are preinstalled on the image, Python via
setup-python (<=3.12), Qt via the mirror archive above unpacked by
py7zr, then port_pins + `pip wheel` and the artifact
`qmn_native-1.26.0+qt67-cp310-abi3-win_amd64.whl`; **WIN-2** — the
witnesses on the runner: install the built wheel into a clean venv
carrying ONLY PySide6(=Essentials)==6.7.3 and run smoke + parity +
`bindings/tests/consumer_port_check.py` green; the car closes on that
green (plus the fleet's usual full ctest on the Linux half — this car
must not break the Linux line either).
THE OWNER-ACT PREREQUISITE, recorded plainly: `main` is 13 commits
AHEAD of `origin/main` locally, and GitHub CI only sees PUSHED state —
the push stays the owner's act as with everything since 1.23.0, so
WIN-1 cannot go green before it.

**WIN-1 LANDED 2027-01-01 (the code; the Windows run awaits the owner's
push).** WHAT LANDED: a `windows-port67` job in `.github/workflows/ci.yml`
(setup-python 3.11 — PySide6 6.7.3 requires <3.13, the L67 host fact;
Qt fetched from the mirror with its `.sha1` VERIFIED — the Windows
module dir names archives `<rev><archive>.7z` flat, and its `.sha1`
files exist, probed before writing the step; unpack by `py7zr`);
`bindings/port_windows.py`, the Windows twin of `--wheel-port67`:
generator FIRST, then `port_pins.py` patches the CHECKOUT in place (the
CI copy IS the disposable copy — stated at the site), regen-list assert
against THIS generator's output, `pip wheel`, tag guards (`cp310-abi3`,
`+qt67`, `win_amd64`), then smoke + parity + `consumer_port_check.py`
against the wheel in a bare venv, from a scratch cwd. THE AUDIT BEFORE
CODE read the actual win_amd64 wheels from PyPI: `shiboken6.abi3.lib/
dll` + `pyside6.abi3.lib/dll` EXIST as MSVC import libs (the portcmake
Config files grew WIN32 branches pointing at them), ZERO `.cmake` files
again (the synthesized configs are needed on Windows too), the include
layout matches the Linux 6.7 shape (`PySide6/include/QtCore` — the same
port_pins rewrite applies), and `pyproject`'s scikit-build section is
platform-neutral (no Linux-only arg to dodge). THE auditwheel absence
is printed LOUDLY by the driver, so the missing repair step is a named
absence, never a silent one. ONE VERIFIED NON-REGRESSION: the one-Qt
observation grew a Windows twin (`psapi` module list instead of
`/proc/self/maps`) in `_smoke_checks.py` AND `consumer_port_check.py`,
and the FULL Linux port67 pipeline re-ran GREEN afterwards (31/31 TU
list, repaired wheel, smoke + parity, Qt delta empty) — the shared
refactor proved its other half. THE WINDOWS LEG ITSELF stays a NAMED
ABSENCE until the job runs on a real runner after the owner's push: MSVC
compiling `src/` for the first time, and the import-lib link of the
generated wrappers, are FINDINGS the run will record at the site.

**THE WINDOWS RUNS ARE RUNNING AND ANSWERING — two findings so far, each
fixed at the site (owner's push 2027-01-01 made the job live; logs read
through the owner's pasted tails - anonymous log download is 403).**
FINDING 1 (`c7302e6`): the win64 6.7.3 mirror archive nests TWO levels
(`<ver>/msvc2019_64/`), and the Qt-root walk must climb FOUR parents from
`lib/cmake/Qt6/Qt6Config.cmake` — `parents[2]` handed the generator a
`.../lib` root and the parse died on `QElapsedTimer file not found`; a
probe guard (`include/QtCore/qelapsedtimer.h` must exist) now refuses a
wrong root BY NAME before the generator runs. FINDING 2: with the root
right, the GENERATOR ITSELF failed — not in our headers but inside
`<type_traits>`/`<variant>` of Visual Studio **18** (2026) STL, which the
6.7.3 generator's bundled libclang cannot parse under `-std=c++17`
(a wall of MSVC-STL static_asserts behind Qt's `qglobal.h` →
`qtypeinfo.h` → `<variant>`). THE READING AT THE TIME — an era mismatch,
pin `windows-2022` — WAS HALF RIGHT AND IS CORRECTED HERE: the VS-2022
run (MSVC STL 14.44) WALL-NARROWED but did not clear — the same asserts
stand in `<variant>`/`<tuple>`. THE MECHANISM WAS CHASED TO THE
GENERATOR'S OWN SOURCE (a 6.7.3 sources clone, `ApiExtractor/
clangparser/compilersupport.cpp`: for MSVC the generator ALWAYS adds
`-fdelayed-template-parsing`; `--clang-option=…` args append AFTER the
built-ins) AND THAT CHASE WAS ALSO WRONG — THE FOURTH RUN PROVED IT:
the cancel flag `--clang-option=-fno-delayed-template-parsing` reached
the parse command line (visible in the log's `cmd[20]=…` line, after
the built-in `-fdelayed-template-parsing`) and THE WALL DID NOT CHANGE,
one assert for one assert. THE FLAG IS GONE from the driver; the
corrected reading comes from the FAILING HEADERS THEMSELVES (fetched
from microsoft/STL, and the runner's MSVC line names the exact build
14.44.35207): STL 14.44 carries the C++23-conformance wordings
`N4950 [declval]/2` / `N4971 [variant.get]` / `N4993 [optional.swap]`
as `static_assert(false)`-style constructs INSIDE the standard headers
(`holds_alternative` puts one in the `else` of an `if constexpr`;
`declval`'s body IS one), which Microsoft's frontend tolerates but the
2023-vintage libclang inside the 6.7.3 generator rejects at parse time.
THE ERA MEASUREMENT, pinned as data: the microsoft/STL tag
`vs-2022-17.6` (the era 6.7.3 wheels shipped in) greps ZERO of the
three markers across `variant`/`tuple`/`optional`/`type_traits`;
`vs-2022-17.14` greps 62. THE FIX IS THE ERA AT THE PARSE LEVEL: the
Windows driver fetches the tag archive and PREPENDS its `stl/inc` as a
user `-I` — user `-I` dirs always precede the auto-detected MSVC/SDK
system dirs, so the standard-header chain resolves to the era set while
vcruntime/ucrt stay the runner's own (the real `cl.exe` COMPILE never
sees the shadow). THE PIN IS SELF-CHECKING: `stl_era_inc` refuses any
fetched set that carries the three markers ("the era pin lost its
teeth") — TWO CONTROLS measured 2027-01-02: C-W1 the real fetch+guard
on vs-2022-17.6 lands clean; C-W2 a fixture copy with `N4971` planted
into `<variant>` makes the guard SHOUT. THE ERA LAW ITSELF SURVIVES,
now sharper: `windows-2022` stays useful for the COMPILE, but an image
name never pinned this wall — clang PROBES the newest installed
toolset regardless of the image — the pin had to move to the header
set the parse reads. THE LOG'S FIRST LINE, ITS OWN FINDING, TRY #1
FAILED AND IS RECORDED: `Unable to locate Clang's built-in include
directory … This may lead to parse errors` is structural (the generator
wheel's `include/` was audited to carry ONLY shiboken's own headers -
and the Linux audit of the SAME 6.7.3 wheel shows it carries no clang
resource headers either: site-packages has none; the Linux log's
silence is the image's system `llvm-config` answering, era-matched,
not the wheel). Pointing the Windows parse at the image's LLVM
(`CLANG_INSTALL_DIR`) was WRONG - the fifth run proved it: the image
ships LLVM 20, and its builtin headers reference `__builtin_ia32_*`
identifiers the 2023 libclang inside the 6.7.3 generator does not
have; the parse died at the error limit on CLANG'S OWN headers
(`uintrintrin.h`, `raointintrin.h`, `mmintrin.h`). THE ERA CUTS BOTH
WAYS. The pin is GONE, and leaving the warning alone is the PROVEN
face: run d495c18 (no builtins dir at all) parsed the very chain that
now failed (`cwchar -> wchar.h -> <intrin.h>`) by resolving
`<intrin.h>` to MSVC's OWN set from VC 14.44, and its only errors were
the STL asserts - the intrin chain was silent there. If the warning
ever turns load-bearing, the era-matched answer is a clang-16-era
builtins set fetched by the driver, NOT the image's LLVM - record
before writing. MEANWHILE THE ERA SHADOW ITSELF IS WITNESSED LIVE: in
that fifth run the assert wall was GONE - the include chains read
`_stl67/STL-vs-2022-17.6/stl/inc\variant` and NOTHING of 14.44's
conformance wording fired, and the SIXTH run (ede07ec, 2027-01-02)
finished the generator end-to-end on the real runner: `Done, 3026ms,
15 warnings (563 known issues)`, the generated-TU witness
`written 31, emitted 31 / identical sets`, and the rejected-function
log read honestly at 2140 lines. (THAT COUNT IS PLATFORM-DEPENDENT and
was NOT compared to Linux's 2229 as an identity: the parse sees
different system headers on the two OSes; the cross-version identity
law at L67 already said it rides smoke + parity, never a log count.)
THE GENERATOR WALL IS CLOSED; THE FOURTH FINDING SITS IN OUR OWN
SYNTHESIZED CMAKE CONFIGS: `str()` of a Windows path embeds
BACKSLASHES, and the synthesized `Shiboken6Config.cmake` wrote
`C:\hostedtoolcache...` literally - CMake reads `\h` as an INVALID
ESCAPE and configure died at `set_target_properties` (three sites).
The fix is `as_posix()` at both substitution sites - forward slashes
are legal for CMake on Windows everywhere - plus a GUARD on the
substituted VALUES. THE GUARD'S OWN FIRST FACE WAS WRONG AND IS
RECORDED: it scanned the finished .cmake text for any backslash and
killed a CLEAN Linux run on the 6.12 macro's legitimate REGEX
`\\.framework` - caught by the local Linux re-verification BEFORE any
CI run, the vacuous-control class spent on its author; the guard now
checks only the paths it injects. TWO CONTROLS, both with teeth
(scratch copies, the REAL `patch_port_cmake`): C-W3 monkeypatches
`sysconfig.get_paths` to a Windows spelling - the guard SHOUTS by
name and ZERO files are written; C-W4 the clean Linux pass writes 4
files, zero backslash PATHS in them. AND THE WALL ITSELF IS NOW
REPRODUCED LOCALLY (C-W5/C-W6): a scratch CONFIGURE-mode project
includes the synthesized config with the WIN32 branch forced parsed -
the backslash fixture dies at the runner's EXACT face (`Invalid
character escape '\h'`), the `as_posix()` fixture parses and runs to
`Configuring done`. WHY NO LINUX RUN EVER SHOWED THIS FACE (learned at
that pair): an untaken `if(WIN32)` body is never PARSED, and script
mode (`cmake -P`) rejects non-scriptable commands BEFORE unescaping
their arguments - so a script-mode probe of these files is a VACUOUS
witness (my first attempt passed the bad fixture), and only real
configure mode sees the truth.
THE FIFTH FINDING IS THE FIRST REAL COMPILER DIVERGENCE IN OUR OWN
CODE (same run, build stage): `src/glue/LspHub.cpp:2514` —
`qMax(0, tail.length())` promotes to qsizetype (Qt's mixed-type qMax,
measured at the header on BOTH Qt series) and feeds the brace-init
`TextPosition{int,int}` — a NARROWING conversion, which MSVC makes a
HARD ERROR (C2398) while GCC only WARNS (`-Wnarrowing`): every Linux
build ever rode the warning silently, only the Windows compiler
refused. THE FIX IS IN THE SHARED SOURCE, not the port copy (this is
conformance, not port surface): cast to int BEFORE qMax — a line's
length always fits in int (QString bounds) — so both operands stay
int on every Qt series and NO compiler sees a narrowing. THE WHOLE
TREE WAS SCANNED FOR THE CLASS BEFORE PUSHING (`g++ -fsyntax-only
-Wnarrowing` over every src .cpp): EXACTLY ONE site; the scanner's
teeth are pinned by a positive control (a fixture carrying the same
shape is flagged 1/1) and the fixed file reads 0. WHY THIS CLASS
LOOKS LIKE A 6.7 BUG AND IS NOT: the SAME source compiles green
against 6.12 here — the divergence is the COMPILER's strictness, not
the Qt series; the record says so because the next MSVC finding will
invite the same wrong guess.
THE SIXTH FINDING (run 19155ee): THE GENERATOR RUNS TWICE, AND ONLY
ONE RUN HAD THE ERA SHADOW. The narrowing fix worked — every library
layer compiled clean under MSVC — and the build then died at its OWN
custom step "Generating bindings for _qmn": `bindings/CMakeLists.txt`
runs shiboken AGAIN inside the wheel build (the shipped pipeline has
always done this codegen-in-build), and while the driver's PRE-PASS
carried `-I_stl67`, that in-build parse did NOT, so it met MSVC
14.44's `<variant>/<tuple>` N4971 asserts head-on (the log's `cmd[26]`
line IS that second invocation - no era `-I` in it). THE FIX: the era
path now rides BOTH parses — the pre-pass by `-I` as before, the
in-build run through `CMAKE_ARGS -DQMN_ERA_STL_INC=<era inc>`;
`patch_port_cmake` inserts into the COPY a cache option that refuses
by NAME when set-but-missing and appends the `-I` to the macro's
include list, and the option is UNSET on Linux (libstdc++ carries no
such asserts, the if() is inert, the Linux codegen command unchanged).
THE CHANNEL ITSELF WAS READ AT THE INSTALLED scikit-build-core 1.2.1
SOURCE, not guessed: `CMAKE_ARGS` is shlex-split (SPACE-separated,
backslashes get eaten - hence `as_posix()` on the path) and only
CMAKE_BUILD_TYPE/CMAKE_INSTALL_PREFIX defines are filtered out, so an
arbitrary `-D` passes through. THREE CONTROLS: C-W8 a bogus era path
dies at the configure named `QMN_ERA_STL_INC is set but does not
exist` (proves the env channel reaches the patched CMakeLists AND the
guard has teeth); C-W9 points the era dir at the MSVC 17.14 `stl/inc`
(62 markers) - the in-build PARSE must break, because if that wheel
build still succeeds the `-I` never reached the parse and the fix is
vacuous (the teeth control for the fix itself); C-W7 the standard
port67 pipeline with the option unset stays green end-to-end. (Same
run re-confirms the pre-pass era face live: 543 classes, 31/31 TUs,
and the whole C++ side now compiles under real MSVC.)
THE SEVENTH FINDING (run 0338a7e): THE ERA CROSSED BOTH PARSES AND THE
WHOLE WRAPPER COMPILED - the wheel build then died at the LINK step of
_qmn.abi3.pyd: `LNK1104: cannot open file 'python3.lib'`, a BARE name
with no path. The producer is CPython's own header: `PC/pyconfig.h`
(read at tag v3.11.9, line 280) embeds a linker DIRECTIVE into every TU
that includes Python.h outside Py_BUILD_CORE, and WHEN Py_LIMITED_API
IS SET the directive is exactly `#pragma comment(lib,"python3.lib")` -
our portcmake configs carry Py_LIMITED_API (the wheel is honest abi3,
not a bug to dodge), so the directive rode into every wrapper object.
FindPython brings the versioned import lib (python311.lib) by FULL
path - and a full-path python311.lib does not answer a bare python3.lib
directive - while link.exe resolves directive names only through
/LIBPATH search dirs, which do not include the toolcache interpreter's
libs\ dir. THE FIX rides the port copy only: `patch_port_cmake` inserts
after the macro call an `if(WIN32)` block that takes the DIRECTORY of
the `Python3_LIBRARY` FindPython already located (Development.Module
REQUIRES the LIBRARY artifact on Windows - read at Support.cmake lines
1672-1675, the same module that attaches it to Python::Module) and
hands it to the linker via `target_link_directories`; a set-but-
unfindable library refuses at configure BY NAME. On Linux the block is
untaken AND UNPARSED (finding 5's lesson), so the shipped pipeline
cannot move - and C-W10 gives the block teeth: extracted from the
PATCHED copy into a fixture project with WIN32 forced ON, configure
mode, the libs dir lands on the target's own link command line (the
`-L.../libs` witness, the exact MSVC /LIBPATH face). C-W11: a missing
libs dir refuses by name at configure; C-W12: the unpatched anchor
region carries no block, so the probe demonstrably reads the patched
text. (C-W10 first ran on two VACUOUS shapes, both recorded: script
mode `-P` REJECTS `add_library` outright - finding 5's script-mode
trap re-paid in a new place - and a probe that only READS target
properties said nothing; the teeth arrived only with a real configure
of a real MODULE target grepping its own link.txt.) THE FINAL WITNESS
IS THE RUNNER: the next run must link `_qmn.abi3.pyd` green - named
absence until then.
THE EIGHTH FINDING (run 6ca51ef): MY OWN GUARD CAUGHT MY OWN WRONG
VARIABLE. The fix reached the real runner and the configure died LOUDLY
by the guard's name: `WIN32 port build: find_package(Python) did not
report Python3_LIBRARY` - because `Python3_LIBRARY` (SINGULAR) is a
variable FindPython NEVER defines; the documented result is
`Python3_LIBRARIES` (PLURAL), which for Development.Module on Windows
is even a REQUIRED_VAR (Support.cmake lines 145-157 build it - plain
path or `optimized`/`debug` keyword pairs - and line 3038 puts it in
the required list), so a successful find_package GUARANTEES it names a
real import lib. The block now strips the keyword pairs, takes the
first path, refuses by name when it is missing or NOTFOUND, and hands
its DIRECTORY to `target_link_directories`. The self-checking shape
paid for itself exactly as I5's impostor-face law says: a silent empty
search dir would have gone all the way back to the LINK wall; the
refusal named the defect at CONFIGURE. CONTROLS RE-RUN WITH TEETH:
C-W10 (the libs dir lands on the target's link command), C-W10b (the
keyword-pair shape reads correctly), C-W11 (a missing file refuses by
name), C-W11c - the IMPOSTOR CONTROL: with only the singular variable
set, the new block still refuses by name (`...: NOTFOUND`), so the
eighth failure can never ride silently again; C-W12 (the unpatched
copy carries no block). The re-run itself caught one more fixture
class: a `sorted(glob())[-1]` picked an OLD fixture tree and the two
refusal legs read VACUOUS - selecting a fixture by CONTENT, not by
sort order, is now part of this harness. Positive witnesses from the
same run: the whole wrapper still compiles clean under MSVC (31/31 TU
sets, 2140 rejected lines, era shadow riding BOTH parses), and the
port's patch pipeline ran whole. The green LINK of `_qmn.abi3.pyd`
remains the named open witness.
THE NINTH FINDING (run c82ae9a): THE RIGHT VARIABLE IS NOT A
GUARANTEE EITHER. The corrected block reached the runner and the guard
shouted again, honestly: `Python3_LIBRARIES does not name an existing
MSVC python import lib: NOTFOUND` - the plural REQUIRED_VAR carried
NOTFOUND while `find_package(Python 3.10 REQUIRED COMPONENTS
Interpreter Development.Module)` had just printed FOUND (Support.cmake
4.5.2 read at the tag: line 1680 makes LIBRARY a Windows Module
artifact, lines 3041-3043 put Python3_LIBRARIES in REQUIRED_VARS - yet
the find passed). That is the THIRD different FindPython face in three
readings (the Module==Python alias, the singular/plural naming, this
NOTFOUND-behind-a-success face), and it settles the design law for
this site: FindPython's variables are NOT trustworthy carriers of the
import-lib fact on this platform; THE INTERPRETER IS. The driver now
computes the dir from its own layout (`py_libs_dir()`:
`<sys.base_prefix>/libs`, the python.org install layout the toolcache
rides, checked at the helper: dir must exist AND carry the
`python3.lib` stub pyconfig.h names - each absence a FATAL by name),
and hands it through the proven `CMAKE_ARGS` channel as
`-DQMN_PY_LIBS_DIR="<as_posix>"` (quoted so a spaces-in-path toolcache
survives shlex). The patched CMakeLists consumes it as a CACHE PATH
option: unset refuses by name, a dir without `python3.lib` refuses by
name, and the dir goes to `target_link_directories`. CONTROLS: C-W13
(forced-WIN32 configure-mode fixture: the dir lands on the target's
link command), C-W14 (option unset - refuses by name), C-W14b (dir
without the stub - refuses by name), C-W12 (unpatched copy carries no
block), plus the DRIVER HELPER probe (good dir passes; missing dir and
missing stub each die by name) - all with teeth, and C-W7 (Linux
port67 unchanged-green). A consequence worth its own line: since
FindPython carried no import lib on this runner, `Python::Module`
attached nothing, and the ONLY supplier of Py_* symbols for the link
IS the directive-resolved `python3.lib` stub - consistent with the
generated code being compiled under Py_LIMITED_API (stable-ABI-only
references), and one more reason the /LIBPATH fix is the load-bearing
leg. The green LINK of `_qmn.abi3.pyd` remains the named open witness.
THE TENTH FINDING (run 87a1781): THE FIX WORKED AND THE WITNESS MOVED.
The runner reached its deepest point yet: the generator finished (2140
rejected lines, 31/31 TU sets identical), EVERY layer COMPILED, `_qmn.
abi3.pyd` LINKED (the ninth fix - the interpreter's own `libs` dir -
paid for itself), the wheel was BUILT (1 136 215 B, tag `cp310-abi3-
win_amd64`, `+qt67` kept) and INSTALLED into the clean venv - and the
smoke died on `import _qmn`: `ModuleNotFoundError: No module named
'_qmn'`. THE FACE: the artifact was spelled `_qmn.abi3.pyd`, and
Windows' import matcher can NEVER match that name to module `_qmn`:
CPython `Python/dynload_win.c` `_PyImport_DynLoadFiletab` holds ONLY
the consuming interpreter's tagged suffix (`.cp311-win_amd64.pyd`)
plus plain `.pyd` - there is NO `.abi3` suffix on Windows at all,
while Linux's `dynload_shlib.c` DOES list `.abi3.so` (measured at the
v3.11.9 tag both pipelines ride) - which is exactly why the shipped
Linux wheel has always named the artifact `_qmn.abi3.so` (7 422 568 B
in the repaired wheel, read from the zip) and never noticed. THE NAME
SOURCE, read at our own files: the portcmake twin's `Shiboken6Config.
cmake` sets `SHIBOKEN_PYTHON_EXTENSION_SUFFIX ".abi3"` (line 35) and
the macro spells `OUTPUT_NAME <target>${SUFFIX}` + WIN32 `SUFFIX
".pyd"` - a spelling the real PySide6 6.7.3 win_amd64 wheels do NOT
use (downloaded and read as witnesses: `Shiboken.pyd`, `QtWidgets.
pyd` - bare, no infix; the `.abi3.dll` files there are DLLs, not
importable extension modules). THE FIX, in the patched copy's if(WIN32)
block only: `set_target_properties(_qmn PROPERTIES OUTPUT_NAME
"_qmn")` - the last call wins over the macro's, the import SYMBOL
(`PyInit__qmn`, from the typesystem package name) is not the file name
and does not move, and Linux keeps `_qmn.abi3.so` untouched (the block
is never parsed there). PLUS THE DRIVER READS ITS OWN ARTIFACT:
`check_wheel_contents` prints every wheel entry and requires exactly
`_qmn.pyd` at the wheel root BEFORE any venv dance - the silent-zero
law spent on the artifact itself, so a wrong spelling dies at the
build step naming itself, not after a full venv setup. CONTROLS: C-W15
(the fixture presets the macro's shape - OUTPUT_NAME `_qmn.abi3` +
SUFFIX `.pyd` - and the block resets the artifact to `_qmn.pyd` on the
configured build graph; TEETH: removing the one line brings
`_qmn.abi3.pyd` back and the pin dies), C-W16 (fabricated wheels: the
`_qmn.abi3.pyd` spelling FATALs by name, `_qmn.pyd` passes), C-W13/
C-W14/C-W14b re-ran with teeth on the GROWN block, C-W12 (unpatched
copy carries no block), C-W7 (Linux port67 unchanged-green). The named
open witness MOVED: the green LINK is WITNESSED (run 87a1781 - the
wheel built and installed whole); the named absence is now the green
IMPORT of `_qmn.pyd` in the clean venv, and the next suspect named in
advance: DLL resolution at import (shiboken6/pyside6 DLLs must come
from the already-loaded PySide6 - the shim preloads QtWidgets/
QtNetwork first, the one-Qt law). (CORRECTION AT THE SITE, made at the
eleventh finding: my "the /proc-maps twin is NOT in the driver yet"
was WRONG - the twin IS in `_smoke_checks.py`, written at WIN-1; it
had simply never RUN, every earlier run dying before smoke.)
THE ELEVENTH FINDING (run 3340ec6): THE TENTH FIX IS PROVEN, AND THE
ELEVENTH ARRIVED AT THE WITNESS ITSELF. The runner printed the wheel
contents the driver now demands: `_qmn.pyd` 6 477 312 B at the root
(the Linux twin in the repaired wheel: 7 422 568 B of `.abi3.so`) -
and `import qmn` went GREEN: the "green IMPORT" absence is now a
witnessed fact. The smoke died one step later, at the one-Qt count:
`OSError: K32EnumProcessModulesEx failed` - the psapi twin of the
/proc-maps witness refusing at its FIRST real run. THE MECHANISM,
read from the ctypes docs (there is no local Windows to reproduce it
- named absence, the runner is this leg's witness machine): a ctypes
function with NO declared `argtypes` converts a Python int argument
to a C `int` - 32-bit - and the x64 calling convention zero-extends
it, so the `GetCurrentProcess()` pseudo-handle `(HANDLE)(-1)` arrived
as `0x00000000FFFFFFFF`: not the pseudo-handle, not a valid handle
either - ERROR_INVALID_HANDLE. THE FIX is the declaration that the
usage asks for: explicit `argtypes`/`restype` on `GetCurrentProcess`,
`K32EnumProcessModulesEx` and `K32GetModuleFileNameExW` (HANDLE-sized
everything), the refusal now carrying `GetLastError` as a labelled
diagnostic. THE RUNTIME TEETH, and why this leg was dangerous: a
blind enumeration returns an EMPTY list, and EVERY one-Qt reading
over it - the copy count, the before/after `Qt delta: []` - goes
GREEN VACUOUSLY, the impostor-green face exactly; so `_loaded_paths()`
now insists on seeing `kernel32.dll` (loaded in every Windows
process) or SHOUTS `module enumeration BLIND` by name - the
zero-with-teeth law spent at runtime on the witness itself.
CONTROLS: C-W17 (static CONTENT pin: the nt branch must carry the
argtypes/restype declarations - drop one and the leg dies; and the
Linux /proc leg reads 43 paths with libc visible, unchanged) plus
C-W7 (Linux port67 pipeline re-run, the smoke file being shared). The
named absence MOVED again: green smoke + parity + consumer check in
the clean venv is what stays unwitnessed - every build-side leg is
now a green witness (generate, patch, compile, LINK, wheel, contents,
install, import).
THE TWELFTH FINDING (run f920a98): THE ELEVENTH FIX IS PROVEN AT THE
RUNNER - the enumeration came alive and printed its honest reading
(`QtCore: [...PySide6\Qt6Core.dll]`, exactly ONE copy, loaded from
PySide6's own directory: the one-Qt law now READS on Windows, and the
cursor/selection signal legs ran green too - the smoke had never gone
this far before. It died at a SHELF PIN, not at the wheel: expected
`file:///tmp/g3-smoke/unclaimed.py`, got `file:///C:/tmp/g3-
smoke/unclaimed.py`. THE FACE: those two shelf legs carry SYMBOLIC
scratch uris that never touch disk - years of green Linux runs over a
never-existing /tmp/g3-smoke are the proof the path door only
NORMALIZES - but the literals were Linux-shaped, and on Windows
"/tmp/x" is DRIVE-RELATIVE: Qt normalized it through the drive. The
wheel behaved (path door -> file:// key, round-trip consistent at
every door in the leg - languageForUri, editorForUri, closeUri,
editorsForUri all agreed); the PIN was the platform-bound part. THE
FIX: each platform gets its own independently written (path, url)
PAIR - the Linux literals stay byte-identical so the standing
witnesses do not move, and the Windows pair uses an EXPLICIT-DRIVE
symbolic path (`C:/qmn-smoke67/...`) which fromLocalFile normalizes
with no cwd or drive guessing. The pair literals are hand-written,
NOT obtained through Qt (no self-confirming pin; the runner remains
the Windows witness). A STANDING LEG MAKES THE CLASS IMPOSSIBLE TO
REGRESS SILENTLY: run_checks now scans its OWN file text and SHOUTS
if a quoted absolute-tmp path leaks into the legs (C-W18) - and the
leg met its own face TWICE on the local runs before the shape held:
a scan pattern WRITTEN as quote-plus-slash-tmp trips over its own
text, because the scan is a text reading, not a parse - the pattern
is now BUILT char by char. CONTROLS: the Linux pair values asserted
byte-identical to the retired literals; C-W18 clean pass plus teeth
(an injected quoted pin SHOUTS); C-W7 Linux port67 re-run green. The
named absence is unchanged: green smoke + parity + consumer check in
the clean venv.
THE THIRTEENTH FINDING (run af5d515): THE TWELFTH FIX IS PROVEN - the
whole shelf block of the smoke ran green on Windows (the G3/E2 pair
legs round-trip over the Windows pairs; the one-Qt witness keeps
reading honestly) - and the smoke died at the DAP spawn leg, where
the wheel and the C++ contract were honest and the PIN was the
platform-bound half: `assert daphub.isDebugging() is True  #
Starting` - on the Windows runner the session had ENDED before
startDebugging returned. THE MECHANISM, READ at qtbase v6.7.3, not
guessed: Windows answers the failed spawn INSIDE the call -
`qprocess_win.cpp` startProcess: `callCreateProcess` fails ->
`setErrorAndEmit(FailedToStart)` nests through
ProcessTransport::onError -> transportError -> RpcClient::markGone ->
DapClient::onGone -> the hub's sessionEnded, all before the door
returns - while Unix DEFERS: `qprocess_unix.cpp` startProcess sets
Starting and registers the childStartedPipe as a QSocketNotifier ("Set
up to notify about startup completion") and the execve verdict arrives
through the event loop (the face Linux has pinned for years). A TRAP
on the way: the blocking status-pipe read in qprocess_unix.cpp sits
in `startDetached()`, NOT in `startProcess()` - reading the wrong
function would have handed over a WRONG mechanism, and that wrong
mechanism died before any fix (the wrong-theory class, paid again in
its usual place). The DOUBLE-FIRE question was checked at the source
BEFORE pinning: `enterFailed` carries the once-per-episode guard
("failed() fires exactly once"), so on Windows the nested chain wins
and the later "transport refused to start" branch is a no-op -
sessionEnded still fires EXACTLY once, with the E2 capture-order
reason (our prefix + Qt's own Windows tail "Process failed to start:
...", non-empty - the tail's presence is the pin, not its wording).
SAME LAW BOTH PLATFORMS: the door ANSWERS True (request accepted, the
spawn verdict is not its answer) and the FINAL face is identical (one
sessionEnded prefix+tail, isDebugging False, empty capabilities);
only WHEN the verdict rides differs - so the intermediate state is
now pinned PER PLATFORM, named (the line-ending treatment, spent on
spawn timing). CONTROLS: C-W19 (content pin: the leg must carry the
platform branch with its two named faces - flipping the nt face back
to the old shape kills the leg; the first window of 900 chars read
VACUOUS because the mechanism comment sits between the door and the
branch - content windows must COVER the mechanism text, another
fixture face named) + C-W7 Linux re-run (the else-branch witness
runs live). The named absence is unchanged: green smoke + parity +
consumer check in the clean venv.
THE FOURTEENTH FINDING (run 66b9fa5): THE THIRTEENTH FIX IS PROVEN -
the WHOLE smoke went green on the Windows runner ("OK: qmn binding
smoke test passed": both one-Qt cores named and EXACTLY ONE copy each
(Qt6Core.dll, Qt6Network.dll from PySide6's own dir), `Qt delta: []`
now an honest reading, the DAP spawn legs green on both-face pins),
and parity went green too ("Monaco parity checks OK", 28 text_changed
announcements, the perf leg reporting). The last leg died:
consumer_port_check.py asserting its OWN `K32EnumProcessModulesEx`
call - THE FACE: the consumer ritual had carried a SECOND, hand-copied
version of the Windows enumeration, and the eleventh finding's fix had
landed in only the FIRST copy. This repo NAMED the class long ago from
the binding world - a mechanism kept in several copies drifts (the
three-copies law) - and here the cheap answer applies: ONE copy,
shared. The sibling helper is now loaded BY PATH via importlib (sys.
path stays exactly what the opening named for this witness: the venv
plus the installed wheel, nothing from the repo tree), and the BLIND
self-test rides into the consumer process with it; the Linux half of
the block (/proc regex) went with it, the now-dead `import re`
dropped. CONTROLS: C-W20 (content pin: the consumer CODE carries no
enumeration at all - and the scan MUST strip comments first: my own
finding-comment quoting the dead assert tripped the naive scan, the
u2G lesson paying rent on brand-new ground; teeth: re-inline a copy
and it SHOUTS) and the Linux consumer ritual re-ran green in the
container (fresh venv, PySide6 6.7.3 + the repaired wheel and nothing
else, one-Qt leg reading honestly: ONE libQt6Core). The named absence
moved to its LAST shape: the green CONSUMER one-Qt leg on the Windows
runner - no further suspect is named; if it lands, every leg of
WIN-1's pipeline is a witnessed fact and CAR WIN closes on the close
record.
A SIDE FINDING THE
SAME PROBE CAUGHT: shiboken writes `mjb_rejected_functions.log` into the
CURRENT directory, not the `--output-directory` — BOTH port pipelines
were reading a path that never existed and printing `0` (the silent-zero
class); both now search the real places and say NO LOG loudly. THE
CLOSED-FORM FIX ON THE LINUX SIDE: the port67 generator now RUNS INSIDE
/tmp/gen67, so its reports sit beside the generated set — one place to
read, the same shape the `--codegen` mode always used; and the run
turned out to be quoting-sensitive: the first fix attempt wrote a
comment with an APOSTROPHE inside the single-quoted `run '...'` script
text, which silently closes the shell quoting — the pipeline died on a
syntax error, caught by `bash -n` BEFORE any run. Law for this file:
comments inside these single-quoted run blocks carry NO apostrophes.
A CONFIRMED FINDING ON THE TWO OLD FAILING LEGS (reproduced, not
guessed, 2027-01-01/02): the `ubuntu` job's image (ubuntu-24.04) ships
Qt 6.4.2 through apt while the project floor is `find_package(Qt6 6.6
REQUIRED)` — the Configure step refuses LEGALLY, a CI-image rot class;
the leg moved to ubuntu-26.04 (Qt 6.10.2, candidate measured). The
`arch` leg's shape was ALSO named by reproduction, in three layers:
(a) the bare `archlinux:latest` container carries NO FONTS, and the
codeeditor leg is pixel-numeric — 14 failures; (b) the font SET is a
contract, not cosmetics: the W1 emoji pins ride the font engine's
FALLBACK chain, so the job now installs dejavu + noto + noto-cjk +
NOTO-FONTS-EMOJI (leg-by-leg: 14 → 5 failures, the emoji font closed
the W1 family pins; the same law the wheel image carries as
dejavu-sans-mono-fonts); forcing a fontconfig `prefer` alias for
monospace made arch WORSE (5 → 7) and was NOT taken — the pins ride
whatever the image resolves, only the font PRESENCE is pinned; (c) one
`tst_lsp` slot (`lspStderrAndProtocolChannelsStaySeparate`) fails on
Qt ≥ 6.10 only: Qt prints a four-line "Detected locale C" warning to
STDERR at startup when the environment is not UTF-8 (measured on
ubuntu 26.04, Qt 6.10.2; a bare `fakeserver stderr` run prints the
marker at line 5, proving the warning is the child's own startup
voice) — and the slot COUNTS stderr lines. The fix rides the I5
environment law — the test that counts a channel owns the environment
that channel rides: `tst_lsp.cpp` pins `LC_ALL`/`LANG=C.UTF-8` once
before QApplication and any spawn (host green, ubuntu 26.04 green).
WHAT STAYS OPEN AND NAMED: the pixel probes still fail SINGLETONS on
the two distro legs (arch: 4 with the font set; ubuntu 26.04: 11 —
they shift with the resolved font AND the Qt version; the host and the
pinned wheel image run them green). Test-portability across fonts and
Qt versions is NOT this gate's work — it is a named open item, and the
`qmn-binding:0-new` image ran 8/10 (codeeditor + ide failing there too,
a Rocky-9 font face, so "the pinned image" is NOT a drop-in CI answer
without work).

**THE NAMED TEST-PORTABILITY ITEM WAS WORKED AND CLOSED 2027-01-02**
(owner ask: «Осталось починить тесты для arch и ubuntu»). Reproduction
FIRST, on the real images (local docker twins of both CI legs, trees
built inside, failure lists captured: arch 4, ubuntu 10 at the pre-fix
tree). THREE mechanisms, ZERO of them in the view — the I5 channel-
ownership law ("the test that counts a channel owns the environment
that channel rides"), spent on paint and on geometry:
(1) THE PALETTE LOTTERY. The theme's Default IS the live palette
(`CodeEditorTheme::ink` reads `palette()` per call), and the offscreen
palette is per-image: this host resolves the DARK face (Window/Base
#323232, Text #ffffff, via the desktop platform theme), both distro
images resolve Fusion's LIGHT default (#ffffff/#000000). Every color
pin in `tst_codeeditor` was written against the dark face — the current-
line wash pin #1F2021 is literally Text@30 composited over the near-
black Base override (1,2,3) and only computes with white Text. Fix:
`tst_codeeditor`'s OWN main pins the measured host palette on the
QApplication before the first editor (the host does not move — these ARE
the host's colors). This alone explains all four arch failures.
(2) LCD SUBPIXEL FRINGES (ubuntu's fontconfig default `rgba=rgb`): the
colored glyph-edge fringes made the zero-ink controls read false red/
green pixels — measured 71 red-dominant pixels on PLAIN text. Fix:
`tests/portable_fonts.conf` (includes the system config, overrides ONLY
rgba→grayscale) + `qputenv FONTCONFIG_FILE` in main BEFORE the QApplica-
tion ctor (the font database is built inside it). arch's default was
already grayscale — which is why its failure list had no fringe class.
(3) FONT-NUMBER FIXTURES: `popupAnchorsTrackCaretFreezeScrollResizeAnd-
Flip` needs line 20 partly past the bottom edge — a fixed 400px height
does that at lh≈19 (host; arch Noto) but NOT at lh=17 (ubuntu DejaVu:
`vsAfterReveal` read 0); the slot now owns its height as `pad + 21*lh
− 4`. `diffWrapOriginalFragmentClicksSelectTheirFragments`: the clamp-
band point `f.textR − 4` sits INSIDE the last cell at cw=8.421875 (30
cells end at textL+252.7, the point at +252) and inside the band at
cw=8.39 — a 1-px fixture slip, and the ONLY face that leg showed on
ubuntu (one failed comparison at the band pin); the point now rides the
fragment's last edge (half-cell right of it, capped inside the window).
TWO THEORIES, one DEAD and one HALF-ALIVE, recorded because each
became code BEFORE the measure settled it: (a) "thin strokes have no
fully-covered pixel in some fonts, so the exact-equality `inkNear`
probes need a coverage tolerance" — HALF ALIVE, and the story of
settling it is the better record: my first verdict said VACUOUS, but
that control was a HARNESS ARTIFACT — it edited BOTH `inkNear` lambdas
yet executed only `diffOriginalChromeSyntaxHighlight`, whose saturated
inks DO have fully-covered pixels in every fleet font. The final
witness then died honestly on the slot the control had never run:
`diffChromePaintPixels`'s probe rides a FIXED ink (200,201,202) over a
FIXED ground (1,2,3) — palette-free, so the palette pin can neither
cause nor cure it — and the exact form still missed on ubuntu: DejaVu
Mono at this size has no fully-covered pixel on thin stems (host
JetBrainsMono and arch Noto both do). The tolerance is RESTORED there:
accept a pixel within 2/3 of the ink-to-ground distance per channel
(coverage >= 1/3) — the ground sits at distance ~199 and every OTHER
fixed role ink of that slot at >= 182, both out of the 132-wide span,
so the probe keeps its negative teeth. The second lambda STAYS exact —
measured green on host + ubuntu + arch there. LAW SPENT: a control must
run the slot that CONSUMES the mutation; my C-P3 spoke about its slot
list, not about the pins; (b) "the half-cell nudge `int(rel*cw + cw/2
+ 0.4)` slides the point across a cell boundary at cw=8.42" — arithmetically
impossible (the nudge cw/2+0.4 < cw for every cw > 0.8), and restoring
the old nudge is green on ubuntu; the cellX rewrite was REVERTED. CONTROL
BATTERY (all on container copies, repo mounted read-only): ubuntu —
C-P1 (unwire FONTCONFIG_FILE → diagnostic + colored legs die), C-P9
(keep the wiring, flip the conf VALUE rgba none→rgb → the same two die:
the wiring AND the value both have teeth), C-P2 (`setPalette`→Q_UNUSED
→ diffChrome + baseStripe die on the light face — the arch faces
reproduced on ubuntu), C-P6 (band point back to `textR − 4` → diffWrap
dies), C-P7 (warm-quad predicate G≥55→G≥90 → paintMatchQuads dies:
41 ubuntu / 56 arch / 51 host), C-P5 (fixture 21→30 rows → vsAfterReveal
FALSE on all three); arch — C-P9/C-P2/C-P7/C-P5 all with teeth. C-P4
ran VACUOUS and IS the dead-theory record (retired, named); C-P3's
first VACUOUS verdict was the wrong-slot artifact above, and the
RE-RUN C-P3' has teeth on its consumer: the exact-equality form in
`diffChromePaintPixels` DIES on ubuntu ('no ORIGINAL glyphs'), stays
green in `diffOriginalChromeSyntaxHighlight`. Every
mutation carries a unique in-file marker and reverts on it; both batteries end
with the marker grep CLEAN, the whole named 11-slot set green and the
FULL ctest 10/10 (ubuntu 26.04/Qt 6.10.2; arch/Qt 6.12.1). THE BATTERY
ITSELF PAID THE HARNESS LAW TWICE BEFORE ANY VERDICT: v1's grep was
`^(FAIL|PASS) +:` and Qt prints `FAIL!  :` (the bang!) — failing legs
were INVISIBLE (false quiet); and the C-P1 revert anchored on an EMPTY
old-string (hits = len+1, the assert died, the mutation LEAKED) — the
ubuntu "baseline" then honestly failed ctest on the leaked state, the
witness catching its own tree. v2 greps `FAIL!`, marks every mutation,
and reverts on the marker. WHAT DID NOT MOVE: version literals (tests-
only change), ctest entries (ten), wheel/bindings/installed surface,
the other nine test binaries (green on both images before and after —
only `codeeditor` was pixel-bound). The CI distro legs' Test step after
the push is the final witness.

**LAWS THAT RIDE:** one CAR = one close = one version move (the `+qt67`
local segment is an IDENTITY tag, not a package bump — the two package
literals do NOT move for this car); opening records before code; owner
questions in Russian; `STATUS.md` updated at every close; this gate adds
NO public C++/wheel surface unless a machine FINDS a need, and then the
three copies law fires as always.

---

## Top risks

> NOTE (2026-11-30): this is the ORIGINAL pre-Gate-1 risk list, kept verbatim as
> history; its items were retired one by one by the gates that closed since —
> risks #1/#4/#5/#6/#8 are closed facts now, and each closed gate carries its own
> risks section (GATE 1–3 in `PLAN-archive.md`, GATE 4 and GATE 5 here). Read the
> GATE 5 risks section above for what is actually live.

1. **Qt drift + host toolchain mismatch** — Arch's system Qt rolls forward
   while PySide6 lags and ships its own. Always build against the venv's
   PySide6 Qt and pin the pair. This already bit once: the pip Shiboken
   generator cannot run on the host at all (missing `libxml2.so.2`) — the
   container fix is Phase 0 / AGENTS.md.
2. **1-based vs 0-based** — silent off-by-one across the whole parity
   surface; conversion only at the binding layer, with its own tests.
3. **Viewport mapping is the scar tissue** — M9 already failed once
   (`2809945`, recoverable via reflog while present) and M13 folding piles a
   second mapping axis on top. Treat E1→E2 as one mapping core: unit-test
   the view-line map as a pure thing *before* wiring the widget, and review
   the old attempt before retrying. Gate 2 mitigation (decided 2026-11-15):
   the train runs wrap FIRST precisely so nothing is built on row math
   before the units settle; the fold∧wrap interaction (partial slot hides)
   is the single known-hard seam and gets dedicated tripwire tests.
4. **Highlight engine — decided** (vendored tree-sitter, v0.27.2). Residual
   risks: adapter byte-unit correctness (mitigation: property tests feeding
   random edits and asserting token spans, `TSInputEdit` in exactly-2×
   units), per-language `.scm` curation load, ABI hygiene only when bumping
   the vendored copy (grammars ≥ 13, runtime ABI 15).
5. **No vision** — every rendering milestone (gutter, ruler, folding,
   h-scroll, later wrap/diff) is proven by numeric/state assertions only;
   precedent is `cellWidthMatchesGlyphEngineAdvance`.
6. **API freeze ordering** — never widen the bound surface before M2 lands;
   never freeze v1 before Phase F's C++-export + wheel work is green.
7. **Gate 1 is long** — the two-gate model's one real downside; the release
   train (alpha wheel + `v0.x` tag per milestone) is the agreed mitigation
   for hobby-scale motivation accounting.
8. **Gate 1.5 widens a FROZEN surface** — the one sanctioned exception;
   discipline: additive-only minors (`v1.1.0`, `v1.2.0`, …), the built-in
   language registry starts EMPTY and the default theme reproduces
   today's pixels exactly, so every upgrade is behavior/pixel-identical
   until the user opts in; binding + wheel re-run per milestone; the
   synthetic-hover offscreen routing is probed BEFORE M22's tests are
   trusted.

Out of scope by design: vim mode (setter exists and warns). Soft wrap is
*deferred* to Gate 2, not out of scope.



