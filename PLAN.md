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
CLOSED and NO open entry. **NO TRAIN IS OPEN: the next gate (the owner
has named the train USE) opens only when its opening record is written
into this file, and that writing is preceded by THIS compaction pass.**
Deferred / owner-excluded seeds the opening record will read: symbol
quick-open behind `LspHub::requestWorkspaceSymbol`, per-producer
diagnostics (the LspHub/tasks coexistence limit), the grapheme train
(still owner-excluded per gate), a blame train standing on the exported
`qmn::diff` (exclusion now LIFTED — see the USE opening), GATE 3's
S2/Py, and the inlay-hint fixes (paint-policy + display mode). The
gate history below is read top-down: GATE 1 → 1.5 → 2 → 3 → 4.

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

# GATE 1 — Code Editor v1

## Phase 0 — toolchain unblock (**done**, 2026-11-09)

Host reality: Qt **6.12.0** system + PySide6 **6.12.0** venv (they coincide —
luck, not design), glibc 2.44, Docker works. **Shiboken codegen cannot run on
the Arch host** (pip generator needs `libxml2.so.2`; Arch ships
`libxml2.so.16` — never symlink it). Resolution actually used and now pinned
in `bindings/Dockerfile` + `bindings/build_in_container.sh`: **rockylinux:9
container** (the RHEL9 base manylinux_2_34 is built on) runs codegen,
compile, smoke and wheel; C++ dev + CTest stay on the host. The venv that
bootstrapped it (Arch's system python3 has no pip; `uv` is on PATH):

```bash
uv venv .venv                                  # picked CPython 3.13.18
uv pip install --python .venv "PySide6-Essentials==6.12.0" \
    "shiboken6_generator==6.12.0" scikit-build-core ninja cmake
```

## Phase A — M1b clipboard

copy/cut/paste, middle-click X11 primary, paste replaces selection.
**DoD:** state-based tests for copy→paste round trip, primary selection, and
paste-over-selection; no surrogate pair split.
**Watch:** X11 clipboard under `QT_QPA_PLATFORM=offscreen` may not work —
that test may need a real/Xvfb display (qtmonaco itself uses `pytest-xvfb`).
Gate it rather than making the suite depend on a display.

## Phase B — thin binding spine (**DONE** 2026-11)

Bound exactly one class (`CodeEditor`) + smallest stable surface; the macro
`shiboken_generator_create_binding()` + scikit-build-core produce
`_qmn.abi3.so` + `qmn/` shim; container chain green end-to-end; wheel smoke
asserts exactly one `libQt6Core.so.6` in `/proc/self/maps`. All measured
gotchas (macro signature and its `-I` limits, `CLANG_INSTALL_DIR`,
`libglvnd-devel`, pinned Qt archives, wheel layout) are in **AGENTS.md** —
re-read them before touching `bindings/`. The pair PySide6 6.12.0 / Qt 6.12.0
is pinned there. The bound surface stays *thin* until Phase C lands.

## Phase C — M2 text correctness (must precede binding widening)

Grapheme/word boundaries + IME composition. Use **QTextBoundaryFinder**
(public since Qt 4; `Grapheme`/`Word` BoundaryTypes). History of this line:
README once said "QStringConverter iterators" (wrong: those are codec
classes), and the earlier "correction" to **QTextBoundaryRunner (Qt ≥ 6.9)**
was itself wrong — **no such class exists in any Qt release** (verified
2026-11-09 against the v6.9.0 `src/corelib/text` tree and against the host
Qt 6.12 headers + `nm -D libQt6Core`: only `QTextBoundaryFinder` is shipped).
ZWJ/emoji cluster correctness comes from the ICU backend: Arch's Qt and the
PySide6-bundled Qt are both ICU builds (fallback tables predate the GB11 ZWJ
rule) — keep `find_package(Qt6 6.6)` as is, no 6.9 floor is needed for M2.
Arrow Left/Right move by grapheme clusters; Backspace/Delete remove whole
clusters (superseding the surrogate-pair-only guards, still view-only); word
navigation (Ctrl+arrows, Ctrl+Del) is **editor-style** (word/space/punct
class runs, VS Code semantics; deliberately not the ICU `Word` boundary,
which splits `foo_bar` and stops on spaces), targets snapped to cluster
boundaries. `col` numbering **stays UTF-16 code units** (LSP semantics —
deliberate).
**DoD:** numeric assertions for ZWJ emoji sequences, combining marks,
surrogate pairs; no screenshots (`AGENTS.md`).
**Status: DONE (2026-11-09).** Boundaries + word motion (9 tests: clusters
move/delete as units, mid-cluster carets snap without orphans,
`ctrlDeleteNeverSplitsClusters`) and IME composition (preedit is
display-only at the caret, commit goes through `insertTextAtCaret`;
`ImCursorRectangle` trails the preedit). Phase C complete → binding
widening may start.

## Phase D — editing depth

### D1 — M3 undo/redo, then multiple carets

Undo/redo over the piece table (op log with inverses; snapshots as periodic
compaction). **Multiple carets deliberately inside Gate 1** (decided
2026-11-09): a v1 editor without them looks incomplete; generalize the
selection model to a list. Alt+Click / Alt+Drag add carets; typed edits,
Backspace and selection ops fan out per caret; undo groups one user action
into one step.
**DoD:** undo/redo round-trip property test against a naive reference (same
style as `randomOpsVsReference`); multi-caret state tests (N carets → one
edit → N model edits; caret-normalization on overlapping selection).
**Status: M3 DONE (2026-11-09)** — op log in `TextBuffer` (coalescing by
pr-hole adjacency, bracketed compound groups, 2048-group/32MB caps), view
mirror marks restore caret+selection per step; 11 core tests (incl.
`randomUndoRedoVsReference`, the DoD property test) + 11 widget tests.
Multiple carets: next, D1 stays open until they land.
**D1 COMPLETE (2026-11-09)** — multiple carets landed: Alt+Click/Alt+Drag
gestures, per-slot fan-out for typing/Enter/Backspace/Delete/word-delete/
clipboard/navigation, one bracketed undo group per key press with every
slot restored from the undo mark, normalization rules (stack fold,
contained-selection death, bare-caret-inside-selection death) and 19 state
tests in `tst_codeeditor.cpp`. Documented v1 divergences (overlap keeps the
right edit, no paste line-distribution, no Alt+click remove) are pinned by
tests.

### D2 — M4 syntax highlighting: vendored tree-sitter (engine decided)

Three options were considered; facts verified against tree-sitter v0.27.2
sources (released 2026-11-07):

- **A. KF6 `KSyntaxHighlighting`** — not installed; a KF6 framework dragging
  KDE cmake infra + KConfigCore/KCoreAddons into the dependency set.
  Problematic for the wheel deliverable: PySide6 wheels bundle no KDE libs,
  so we would ship KF6 runtime libs + definition XMLs beside `_qmn`. Only
  attractive if the wheel stops being first-class.
- **B. Own Monarch-style line highlighter** — zero deps, UTF-16 native,
  mirrors the Monaco look (Monarch is Monaco's own engine). But no syntax
  tree: nothing reusable for folding, smart-select, M10 structural diff or
  M8 assist; every language definition ours forever.
- **C. Vendored tree-sitter** (runtime + committed generated `parser.c` per
  grammar) — pure C, compiles straight into the library/`_qmn` (single
  amalgamation TU `lib/src/lib.c` + one `parser.c` per grammar), wheel-safe,
  no runtime deps. Verified fit: `TSInputEncodingUTF16LE` is first-class and
  the lexer advances by encoded-unit size, so a tree-sitter byte offset is
  **exactly 2×** our UTF-16-unit offset (see AGENTS.md) — no transcoding; the
  pull-model `read` callback hands out piece-table chunks (QString data *is*
  UTF-16LE on LE) zero-copy. Incremental built-in: `ts_tree_edit` +
  reparse-with-old-tree, `ts_parser_set_included_ranges` for
  viewport-scoped parses. (`TSParseOptions.progress_callback` was on this
  list as a time-slicing mechanism; measured later it is cancel-only —
  cancelling returns NULL and throws the parse away, no resumable state —
  so it buys nothing for our latency story.) ABI 15 runtime accepts
  grammars ≥ 13; pin the vendored copy, commit generated parsers (CLI only
  needed to regenerate).

**Decided: C** — pin v0.27.2, with a thin engine seam so grammar-less modes
(plain text, …) keep a trivial fallback. A and B stay as the recorded
rationale.

First steps: vendor `third_party/tree-sitter` (v0.27.2, verified archive);
grammars python + json + javascript first (c later), generated `parser.c`
committed; `HighlightEngine` seam in `src/view/` (core stays untouched —
tree-sitter never enters `src/core/`). The open threading sub-decision was
settled by bench, not taste — numbers and verdict in the DONE block below.
**DoD:** capture ranges from `.scm` queries map to model offsets under
numeric assertions (feed edits, compare token spans to a reference on
`QString`); incremental reparse stays O(edit neighborhood), proven by the
bench tool on a big file.

**Status: M4 DONE (2026-11-10)** — vendored tree (see
`third_party/tree-sitter/VENDORED.md` for pins + measured API gotchas:
inconsistent point/byte pairs in `TSInputEdit`/`TSRange` poison the parser;
`TSPoint.column` is byte-based = 2× our units). Engine per plan; core got
QtCore-only hooks only (`setEditObserver` fires exactly one `EditEvent`
per primitive piece-table mutation, `pieceAt`/`PieceView` zero-copy
reader). DoD met by 12 M4 slots in `tst_codeeditor.cpp` (exact span
tables for all three grammars, pattern tie-breaks, window clipping,
surrogate pairs, incremental quotes+undo, ink/geometry pixel scans, and
`largeDocViewportPolicyKeepsSpansExact` pinning the policy contract).

Threading/perf sub-decision, **bench-settled** (4k-line synthetic docs,
dev machine, `tools/bench_ts_split.cpp` + `tools/bench_highlight.cpp`):

| grammar    | cold full parse | incremental reparse / keystroke | full-doc query        | viewport parse+query |
|------------|-----------------|----------------------------------|-----------------------|----------------------|
| python     | ~24 ms          | 22.9 ms (subtree reuse ~nil — indent external scanner) | 6.2 ms (37k captures) | ≤0.7 ms |
| json       | 17.3 ms         | 1.08 ms                          | 11.2 ms (36k capt.)   | ≤0.6 ms |
| javascript | 32.2 ms         | 3.3 ms (7.2 ms when edits hit keywords) | 22–24 ms (196k captures!) | ≤1 ms |

Verdict: **no threads for editor v1** (deferred to M13 — folding needs
full trees anyway, and the snapshot-copy handoff cost measured trivial;
a concurrent parser would also need read-only piece-table views). Full
incremental reparse fits the 16 ms frame for json/js but not python, so
`HighlightEngine` is adaptive instead: full-incremental until the
*measured* parse exceeds the 8 ms budget, then viewport-range parses
anchored at the nearest col-0 non-blank line above the viewport
restores top-level context for column-sensitive grammars (python);
capture scoping via `ts_query_cursor_set_byte_range` is always-on once
the document ≥ 16k UTF-16 units and a viewport has been painted.
Scroll re-parses the window in 0.04–0.5 ms. Correctness: the window
tree's captures inside the window are **identical** to the full tree's
(bench, all three grammars) and the public-API contract is pinned by
`largeDocViewportPolicyKeepsSpansExact` — spans served from the window,
by re-query on the current tree, or by exactly one synchronous
full-document escalation when a programmatic request reaches past the
window (then the next paint flips back to Viewport).

### D3 — M5 decoration layers + line-number gutter + markers

Decoration API is the **design-forward bridge to Gate 2** (decided
2026-11-09): three consumer classes must be expressible without new view
primitives — (1) gutter glyph layer (diagnostics icons, breakpoint dots,
fold triangles), (2) whole-line layer (current line, highlighted lines,
stack-frame line), (3) inline text layer (underlines/wavy lines, inlay
hints rendered after/between text). Gutter: line numbers with the
qtmonaco modes (off/on/relative/interval, `set_line_numbers_mode`), current
line, M4 markers ride layer (1).
**DoD:** state tests — decoration add/update/remove round-trips, gutter
width growth at 9→10 lines, relative-mode math; renderer stays
viewport-only (no off-screen cost beyond the ruler's scaled view).

### D4 — M6 find/replace

Inside Gate 1 because Chromium-Monaco ships its own find widget — a drop-in
user must not lose it. Ctrl+F bar, `QRegularExpression`, match highlights
via decoration layer (3), `F3`/`Shift+F3`, replace + replace-all with
confirm step.
**DoD:** match ranges as model ranges (numeric assertions incl. surrogate
safety); replace-all is one undoable D1 action.

## Phase E — viewport mapping (one deliberate effort, two steps)

### E1 — M7 overview ruler + M9 horizontal scroll (**done**, 2026-11-10)

Both halves shipped (M7 ruler in `7d4b656`, M9 h-scroll right after).
NOTE: the planned "study the failed `2809945` attempt" step was explicitly
overridden by the owner — M9 was implemented **clean-slate** instead and
landed green in one pass (123-slot suite, zero regressions). Deliverables: h-scrollbar + caret-keep-visible on
long lines, `set_scroll_beyond_last_line_enabled` flag, M7 overview ruler
(`set_minimap_enabled` maps onto it — decided) showing the full-document
minimap of lines/markers/folds.
**DoD:** numeric viewport assertions (x-offset after arrow/scroll, caret
scroll-into-view), ruler geometry state tests; no off-screen paint cost.

### E2 — M13 code folding (**done**, 2026-11-10)

Shipped with the single **view-line map** as designed: hidden runs live in
a prefix table (`HiddenRun{first,last,hiddenBefore}`), and paint, caret
nav (arrows + Page keys step slots), selection, gutter, ruler, v-scroll
space and hit tests all route through it. Fold sources: tree-sitter `@fold`
captures (py/js/json, windowed at paint, whole-doc only on explicit
actions); the indent fallback runs in grammar-LESS modes only — the
first cut unioned it everywhere and js/json got python-style
indent pseudo-blocks (owner fix, 2026-11-11; the multiline bracket
folds the fallback used to fake are now real grammar captures). UX: 18px gutter fold zone with ▾/▸ triangles
(clicks toggle, caret untouched) + Ctrl+Shift+[/] and Ctrl+Alt+[/] chords;
ONE reveal guard (programmatic moves into a hidden line open the fold;
drags across folds never do). Fold state rides edits via the buffer
observer (shift/die rules, undo-consistent; the fold itself is not an
undoable action — v1 stance); an edit that kills a fold's SOURCE
(grammar capture / indent pair) AUTO-EXPANDS the collapsed fold on the
next paint — owner symmetry ask, 2026-11-11 — the source re-check rides
the paint-window fold-cache recompute, keeping it O(viewport).
Suite: 136 slots (13 M13), spike smoke
on 22k lines stays O(viewport).
Fold ranges from tree-sitter `@fold` captures per grammar + an
indent-based fallback for grammar-less modes. Fold/unfold via gutter
triangles (D3 layer 1) and keyboard. This is where lines *disappear* from
the viewport: introduce a single **view-line map** (model line ↔ visible
line, fold ranges) and route *everything* through it — painting, caret
navigation (folds jump as units), selection, gutter, ruler, h-scroll from
E1. Folding is only correct if E1's mapping landed first.
**DoD:** numeric state tests — visible-line count after fold, map lookups
across fold boundaries, caret jump over a fold, unfolded content unchanged,
ruler reflects fold ranges; large file stays O(viewport) via D2's
included-ranges story.

Post-1.0 addendum (2026-11-12, owner bug): the map's cached slot total
went stale for FOLDLESS docs — `shiftFoldStateForEdit`'s
`collapsed_.isEmpty()` fast path never refreshed `foldVisibleTotal_`, so
Enter at EOL painted nothing on the new last line (caret included) until
some fold op rebuilt the runs. Fixed there; tripwired by
`foldlessEditKeepsPaintSlotCache`. Coverage gap acknowledged: the 13
M13 slots all exercised folds OPEN (which rebuilds on every edit), so
the DoD never probed the foldless fast path.

### E3 — usability polish (M14–M19, pre-freeze; owner package 2026-11-11)

Owner-requested usability bundle, deliberately BEFORE the Phase-F freeze:
every item below adds public API, and post-freeze view surgery is a
Gate-1 design bug per the PLAN rules. Decisions taken with the owner:
long-line ruler is a FIXED column (default off), settings move into a
`CodeEditorOptions` QObject child (existing setters stay as thin
delegates — qtmonaco parity names untouched), current-line highlight
defaults ON with a stronger style (enum), Ctrl+D rides the existing
multi-caret machinery. Bundles (one commit each, tests per bundle):

- **M14 Tab indent + Enter auto-indent.** Tab inserts spaces to the next
  tab stop (`tabStopWidth`, default 4 — soft tabs; pasted `\t` glyphs
  render to the same stop grid via `QTextOption`), Tab/Shift+Tab block
  indent/outdent across every line a selection touches, Enter copies the
  header line's leading whitespace and adds one level after a trailing
  opener `{([:`. `setTabChangesFocus(bool)` (default false) keeps
  keyboard users able to leave the widget (a11y lever).
  **M14 COMPLETE (2026-11-11)** — landed as specced plus two refinements
  proven in test: block indent covers ALL selection middle lines (end
  line excluded only at col 0), Enter at col 0 stays plain, and Enter's
  pair split (`{|}`, `}|{`, `{|` at EOL CONJURING the missing closer,
  `|}` at col 0) parks the caret on the child line via a per-slot
  `caretTrim` on the fan-out commit; Alt+Enter is a plain-`\n` escape
  hatch. 10 new slots, 146/0/2 suite, spike smoke green.
- **M15 caret/mouse gestures.** Two-tap smart Home (first-non-blank ⇄
  col 0; End stays EOL); double-click selects the word (M2 word
  boundaries), drag then extends word-by-word; triple-click selects the
  line (repeat wraps to the next); Ctrl+D adds the next occurrence of
  the word under the caret as a caret slot (word only, never regex; no
  match → select-word first, VS Code order).
  **M15 COMPLETE (2026-11-11)** — landed as specced, no new public API;
  test-proven refinements: smart Home is POSITION-DERIVED (zero editor
  state, resets on any other motion), double-click/word-drag ranges are
  ONE pure class run via a right-pivoted `wordSelRange` (naive
  wordLeftCol+wordRightCol pairing spans two runs at a class boundary —
  wordLeftCol is Ctrl+Left navigation, not a selection bound), chains
  ride event timestamps + landing spot (Qt folds fast click runs into
  DblClick events; a re-press resets), Ctrl+D is Ctrl-only and has a
  CONVERSION branch (caret at its word start turns the primary into the
  word selection instead of stacking a duplicate slot). 6 new slots
  (152/0/2) + a TextPosition QDebug streamer in the test file.
- **M16 context menu + text DnD.** Right-click QMenu (Cut/Copy/Paste/
  Select all, paste-clipboard vs primary), enabled-state per selection;
  internal drag of a selection via `createMimeDataFromSelection` +
  `startDrag` (move by default, Ctrl copy, Alt copy — decided: Ctrl
  copy like Qt widgets), external text drops accepted
  (`Qt::TextDrop`/`qmn-internal-mime` marker), drop caret tracked,
  autoscroll during drag rides the M1 helper.
  **M16 COMPLETE (2026-11-11)** — landed as specced, no new public API;
  deviations recorded by measurement: hand-rolled press-hold arm inside
  the live selection replaces the QAbstractScrollArea drag hooks (press
  does NOT collapse; <startDragDistance moves swallowed; release
  collapses at the release point); mime = text + private
  `application/x-qmn-selection` marker (`hex(this):start:end`, Move
  preferred, Ctrl drop degrades to copy); internal-move gate = own id
  AND marker offsets == live primary selection (foreign/stale degrade
  to copy); drop STRICTLY inside the source range = caret no-op, the
  overlapping del+ins pair never reaches `applyBlockEdits` (contract:
  non-overlapping edits); urls payloads ACCEPT as text (Qt mirrors the
  uri-list into `text()`); menu factory + caret rules are a protected
  test seam (QMenu::exec blocks offscreen tests); offscreen traps:
  `QClipboard::mimeData()` is null until first fill (null-guard!),
  Qt 6.12 `QApplication::notify` routes synthetic DragMove/Drop only to
  the QDragManager currentTarget (accepted DragEnter first), and
  `QDrag::exec` returns NoAction synchronously. 9 new slots (161/0/2).
  **Post-1.0 DnD polish (2026-11-12)** closes two gaps with no public
  API change: the drop-target CARET is now painted (the "drop caret
  tracked" the spec always promised was only the re-derived drop offset —
  enter/move park private document-coordinate state, painted with the
  caret's 2px rule without blink gate, cleared by a new `dragLeaveEvent`
  override and by `dropEvent` itself), and Shift-at-drop forces COPY
  (target-side Shift-aware acceptance at all three protocol stages —
  the answered action is what `drag.exec()` sees, so the source-side
  Move-delete stays disarmed — plus move-recognition bypass at drop;
  Qt's own Shift-inversion is only a source-side default choice, not
  something the target can rely on). 2 new slots (186/0/2).
- **M17 font/zoom API.** `setCodeFont(QFont)`/`codeFont()` recompute
  cell/line metrics + invalidate every geometry/fold cache (today
  metrics die at construction — QWidget::setFont silently desyncs);
  zoom = a factor over the base font: `zoomIn()/zoomOut()/resetZoom()`
  + Ctrl+= / Ctrl+- / Ctrl+0 and Ctrl+wheel. Shiboken-clean (QFont is
  a registered PySide6 type).
  **M17 COMPLETE (2026-11-11)** — landed as specced; effective font =
  `scaleFontForZoom(baseFont_, zoomFactor_)` mirrored into
  QWidget::font(), PreferNoHinting imposed inside the helper so
  changeEvent's internal-vs-external test reproduces it exactly; a
  FOREIGN raw setFont REBASES (new base at factor 1.0). Chords are
  explicit gates, not QKeySequence::ZoomIn/Out (offscreen defaults
  bind only "Ctrl++"/"Ctrl+-" and miss Ctrl+=, measured); Key_Period
  is the Ctrl+Numpad0 reset spelling (Qt 6.12 has no Key_Kp* —
  numpad reuses the codes + KeypadModifier, tolerated; Alt excluded).
  Ctrl+wheel = FONT zoom (sub-notch accumulator, max 5 steps/event,
  scroll fully suppressed, plain wheel resets the acc). Chrome
  geometry stays live off cellWidth_ (no extra invalidation);
  docWidthPx_ stays ambient (M14 precedent). Zoom chains are exact
  in binary (1.25 = 5/4), tests never round-trip through 0.8.
  Offscreen trap: QWheelEvent's Orientation ctor is GONE in 6.12
  (single 10-arg ctor) and an explicit null device segfaults the
  QSinglePointEvent ctor — lean on the default. 6 new slots (167/0/2).
- **M18 COMPLETE (2026-11-11): auto-close pairs + long-line ruler +
  current line.** Typing
  `([{`'` wraps the selection, inserts the pair at a bare caret, and
  skips a typed closer when it is already there; backspace on a paired
  empty pair removes both. `setLongLineRulerColumn(int)`/`0=off` paints
  a fixed guide line at the column (rides h-scroll, chrome-independent);
  `CurrentLineMode { Off, Background, BackgroundFrame }` replaces the
  bool (bool setter kept as delegate), default `Background`, wash ink
  strengthened.
- **M19 COMPLETE (2026-11-11): `CodeEditorOptions` (settings object).**
  Child QObject returned by `CodeEditor::options()`; every knob (gutter
  mode, current line, ruler column, tab stop, scroll-past-end,
  ruler/minimap, readonly, auto-indent/auto-close flags,
  tab-changes-focus…) lives there with notify-on-change; CodeEditor
  listens and applies. Existing flat setters become ONE-LINE delegates
  (API never breaks); NEW settings exist only on the options object.
  Shiboken: plain QObject, plain Qt types, enums as nested Q_ENUM —
  wrappable without typesystem surgery.
  LANDED AS: mirror-proxy (dev decision, deliberate deviation from the
  literal "options-as-store / CodeEditor listens" wording above): the
  editor is the single source of truth — options setters delegate INTO
  the editor's existing setters (validation/clamping/invalidation
  inherited, getters never stale), and the editor's setters emit the
  options' `*Changed` signal — one notify per change through EITHER
  door, silent on same-value re-sets. Flat setters kept verbatim (they
  ARE the store); new knobs (autoCloseEnabled, readOnly) live only on
  options. Same DoD: 10 knobs + signals, Shiboken-clean, no Q_PROPERTY.
- **M11 COMPLETE (2026-11-11): QAccessible bridge.** Full text interface
  over the final frozen surface: role EditableText, document/caret/
  selection queries through the M13 view map, characterRect/offsetAtPoint
  geometry, editable-text methods, live TextCursor/TextSelection/
  TextInsert/TextRemove events.
  LANDED AS: all of the above plus documented contracts — offsets are
  the RAW TextBuffer frame (UTF-16 code units incl. '\n', no trans-
  lation layer); selection is the ONE primary (extra carets AT-in-
  visible, Gate-1); Word boundaries are line-local ('\n' ends the
  hunt); Line/Paragraph before-frame is the Qt default's EXACT frame
  (verified against 6.10's textLineBoundary helper), NoBoundary-before
  yields the prefix where Qt fails (friendlier, documented); Sentence
  delegates to the Qt base; Remove events carry POSITION only (no MB
  payloads); editable methods honor M19 readOnly and move the primary
  caret; factory key taken from `staticMetaObject.className()` (Q_OBJECT
  in a namespace = QUALIFIED name — a hand-spelled "CodeEditor" never
  matches); events gated on `QAccessible::isActive()`; attributes()
  empty (no syntax roles across the boundary until Gate 2). 4 new
  slots (181/0/2).

Order above = dependency order (options object LAST so the new knobs of
M14–M18 land in it once; a11y LAST-LAST so it mirrors the frozen API).
Each bundle: ctest green + spike smoke on `big_py.py` unchanged.
New API discipline: plain Qt types at the boundary (Shiboken), behavior
defaults documented on the setters (freeze-bound).

## Phase F — ship v1 (gate exit) — ✔ COMPLETE (v1.0.0, 2026-11-12)
- **Python:** cibuildwheel matrix on `manylinux_2_34_x86_64` (match PySide6's
  own baseline) + `auditwheel` repair; real **abi3** wheel tag (`cp310-abi3`,
  Python floor 3.10); pin `PySide6>=6.12` in wheel metadata; the `cp311`
  cosmetic tag from Phase B dies here.
  ✔ (measured): abi3 tag is honest — the build was always abi3
  (`Py_LIMITED_API=0x030a0000` inherited from `Shiboken6::libshiboken`);
  repair is wired into `build_in_container.sh --wheel` (pinned
  `--plat manylinux_2_34_x86_64`, excludes = PySide6-provided + host libglvnd)
  and the CI `wheel` job produces the artifact from the pinned container;
  metadata pins `PySide6-Essentials~=6.12.0` (the versioned SONAMEs
  `*.abi3.so.6.12` + `Qt_6.12` refs demand the patch series);
  `install.components=["python"]` keeps the C++ install tree out of the wheel.
  The `[tool.cibuildwheel]` section is staged for a future PyPI flow — its
  before-all must bootstrap Qt 6.12 (the PySide6 wheels ship no Qt headers).
- **C++:** `install(TARGETS)` + exported namespace `qmn::` +
  `qmnConfig.cmake`/version-file + public-header review (re-check
  Shiboken-wrappability) + an example consumer built against the *installed*
  package. Today the repo has no install/export at all — this is what makes
  "usable from C++" real.
- **Parity surface (Gate-1 rows bound at freeze):**

  | qtmonaco API | our state today | where |
  |---|---|---|
  | `set_text` / `get_text` | `setPlainText` / `toPlainText` | ✔ bound (shim) |
  | `insert_text` / `delete_line` | view doors `insertTextAt`/`deleteLineAt` (NOT the core `insertAtOffset`/`removeRange` — those skip the view's caret/undo/surrogate machinery) | ✔ bound |
  | `set_cursor` / `current_cursor` | `setPosition` + `revealAt` / `position` | ✔ bound (shim keeps the 1-based dict from `cursorMoved`) |
  | `set_language` / `get_language` | none | D2, ✔ bound (unknown id → native plain-text fallback, Python signal still echoes the request, qtmonaco-style) |
  | `set_highlighted_lines` / `clear_highlighted_lines` | none | D3, ✔ bound |
  | `set_line_numbers_mode` | gutter not built | D3, ✔ bound (string→enum on the shim, ValueError on unknown) |
  | `set_theme`, `set_readonly` | none | D2–D3, ✔ bound |
  | `set_scroll_beyond_last_line_enabled` | not implemented | E1, ✔ bound |
  | `set_minimap_enabled` | no minimap by design | E1 ruler (**maps to it**, decided), ✔ bound |
  | `set_vim_mode_enabled` | out of scope | binding **warns, never implements** — ✔ stub exists |
  | `open_diffs` | none | **Gate 2 (design decided 2026-11-15)**: M10 door `setDiffDocuments` + shim; binds at the diff car; until then the honest AttributeError stands |
  | LSP hooks (`update_workspace_configuration`, `add_action`, lsp header) | none | **Gate 2 (design decided 2026-11-15, M8 machine 7 SHIPPED 2026-11-19)**: config-buffer door (`setStoredWorkspaceConfiguration` — the view holds it OPAQUE, the app-side hub pushes it) and `addContextAction(id,label)` (**renamed from the planned `addAction`**: that name would hide `QWidget::addAction`) + the trigger signal, ✔ bound; `set_lsp_header`/`get_lsp_header` stay ABSENT ON PURPOSE (decided 2026-11-19: the header is wire-only prepended text, and a ±H offset tax on all six LSP paths buys nothing a native stack needs — the honest AttributeError stands) |

- **Freeze:** bump `SOVERSION`, CHANGELOG discipline, then the v1 tag.
  ✔ Done at freeze: package VERSION 1.0.0 (SOVERSION is a no-op for the
  static-archive package — deviation documented in `CMakeLists.txt`),
  CHANGELOG `[1.0.0] — 2026-11-12`, pyproject aligned, tag `v1.0`.
  M11 accessibility (QAccessible — a custom-painted widget gives screen
  readers nothing by default) is Gate-1 **polish**, non-gating: ship alpha
  without it, close it before calling v1 "finished".

**Off-by-one trap (deliberate, never accidental):** qtmonaco is **1-based** —
`delete_line(line)` docstring says so; `set_cursor(line, column=1)`,
`set_highlighted_lines(start, end)` and `insert_text`'s default `column=1`
too. Our `TextPosition` is 0-based. The binding converts explicitly, with its
own tests. Match error semantics: qtmonaco raises `ValueError` when readonly,
and `current_cursor` is a *property*.

**Decided divergences (binding-level behavior):**
- **vim** — out of scope forever, but `set_vim_mode_enabled` is *exposed* and
  warns instead of being omitted, so drop-in callers don't hit
  `AttributeError`.
- **minimap** — `set_minimap_enabled` maps onto the E1 overview ruler. No
  Chromium-style minimap is ever built.
- **Gate-2 set, decided 2026-11-15, landing with the owning cars:**
  `add_action`'s `language` precondition is ACCEPTED AND IGNORED (the native
  language scoping on the editor does the job); `open_diffs`'s `options`
  dict is accepted with unknown keys ignored and `renderSideBySide:false`
  unimplemented (side-by-side only in v1); no LSP client class ever crosses
  the wheel — the config door carries compact JSON as `QString` (PySide6
  has no `QJsonObject`), and `set/get_lsp_header` stay pure-Python shim
  text-prepending.

**Gate-1 exit checklist:** ctest green + wheel smoke + C++ consumer smoke +
bench within perf targets (README) on the big file → tag `v1.0`.

✔ **CLOSED 2026-11-12 (v1.0.0 / tag `v1.0`):** ctest 2/2 (textbuffer +
codeeditor); wheel smoke + qtmonaco parity against the auditwheel-REPAIRED
`cp310-abi3-manylinux_2_34` wheel from the pinned container (one libQt6Core
in maps — PySide6's own); consumer smoke against the installed exported
`qmn::` package (41 units, 8 spans); bench **7.2 µs/op** on the 1,000,001-line
document — the README perf table reproduces, after the gate did its job: it
caught M3's undo-capture walk at 37 µs/op and that regression was fixed
(`72fd735`, pruned `textRange` walk + deque undo stack) before the freeze.
The v1 API is FROZEN: Gate-2 work may not require new view primitives.

Post-1.0 addendum (2026-11-12, owner request): **qmn-demo**, the full C++
demo app — tabbed QTabWidget main window, Файл->Открыть… per-file tabs
(suffix->grammar guess), Настройки->dialog applying ten M19 knobs to
EVERY open editor on accept (+ template for later tabs). Lives entirely
in `src/app/` (static lib `qmn_demo_app` + executable); the frozen view
API gained nothing. Offscreen-tested via the menu slots' programmatic
doors (`tests/tst_demo`, ctest now 3/3) — the dialog/QFileDialog exec
path is never entered by tests by design.

# GATE 1.5 — usability interlude (M20–M24; owner proposal 2026-11-12) — ✔ CLOSED (v1.5.0, 2026-11-12)

Owner-requested usability round BETWEEN the gates; the list order below
is the owner's and the dependency chain runs the same way. Post-freeze
discipline: every item EXTENDS the frozen v1 surface, so each milestone
ships as a minor (`v1.1.0`, `v1.2.0`, …) under the release train —
ctest green + wheel rebuilt from the pinned container + qmn-demo wired
is the tag gate. What stays inviolate: NO new view mapping/geometry
primitives — 1.5 adds settings/theme/behavior surface only.

State corrections against the owner's five points (measured in code,
2026-11-12):
- (1) font/size/zoom — the LIBRARY knobs are DONE (M17):
  `setCodeFont`/`codeFont` (the size rides inside the QFont, not a
  separate knob), `setZoomFactor`/`zoomFactor`/`zoomIn`/`zoomOut`/
  `resetZoom` + Ctrl+= / Ctrl+- / Ctrl+0 + Ctrl+wheel. Missing ONLY:
  the M19 mirror (`options()` carries neither knob, so the *Changed
  bus is blind to font/zoom changes) and the qmn-demo wiring (font/
  zoom were deliberately left out of the demo template). M20 = pure
  wiring, no new library machinery. (CLOSED by M20 below, 2026-11-12.)
- (2) indent lines — absent; the only vertical guide today is the M18
  long-line ruler (Text@alpha40, h-scroll-clip recipe). Fully new.
  (CLOSED by M21 below, 2026-11-12.)
- (3) fold gutter — click-to-fold EXISTS (M13): a left click inside the
  strip toggles the fold STARTING on that row, caret never moves,
  Alt+click keeps its multi-caret meaning, marker-less rows fall
  through to caret placement. What does NOT exist: any hover state (no
  setMouseTracking, no QHoverEvent handling) and no deepest-fold
  targeting. M22 builds hover + innermost targeting on top of the
  existing hit handler.
- (4) language — today a bare grammar id: `setLanguage`/
  `availableLanguages()` over HighlightEngine's configure-time
  parser+.scm table; ZERO per-language properties. The suspected
  HighlightEngine connection is real — the id IS its key — so the
  property registry belongs beside that table.
- (5) theme — absent but pre-claimed everywhere: chrome paints mostly
  from live QPalette roles (Base/Text/Highlight/PlaceholderText), and
  every hardcoded ink (fold triangles, breakpoints, severities, find
  quads, overview stripes, `HighlightEngine::colorFor` = "v1 fixed
  theme") carries a "set_theme routes it" tripwire comment;
  `kOverviewRulerWidth` is "fixed until set_theme". Themes cover
  COLORS only — metrics stay constants.

- **M20 COMPLETE (2026-11-12): font/zoom onto the settings surface.**
  Mirrored the two M17 knobs onto `CodeEditorOptions` exactly as
  specced (the store stays in the editor, the options object mirrors,
  the editor emits so the bus is never blind) — final signal names are
  `codeFontChanged`/`zoomFactorChanged`, getter-named like the rest of
  the M19 bus, replacing the tentative `optionsFontChanged/
  optionsZoomChanged` spellings of the plan. Emission covers ALL doors:
  both flat setters, the chords riding `setZoomFactor` (the emitted
  value is the CLAMPED truth), and the foreign `QWidget::setFont`
  REBASE path in `changeEvent` (per-half emits: base/zoom each
  announced only if it moved; the self-doors' FontChange lands in the
  non-rebasing path and stays silent there, so nothing double-fires).
  qmn-demo's template grew QFont + zoom fields (defaults via a shared
  `demoDefaultCodeFont()` recipe copy — the drift tripwire now compares
  whole QFont definitions), the dialog grew the QFontComboBox + px
  spin + zoom double-spin group, editing only family/px/factor while
  the seed font carries the rest through (round-trip QFont equality;
  `setCurrentFont` deliberately avoided — fontconfig rewrites alias
  families like "monospace"). Offscreen-safe; DoD met: mirror shows the
  post-rebase truth, demo tests extended in the existing shape.
- **M21 COMPLETE (2026-11-12): indent guides.** Options-only knob
  `indentGuidesEnabled` (M19 rule: new settings live ONLY on the options
  object). Painted inside the existing line loop: one 1px vertical guide
  per tab-stop strictly inside a line's leading-whitespace span; a
  literal tab covers every stop it crosses (VS Code rule); ambient
  decoration — no cache-key change, no scroll-range change, h-scroll-
  clipped like the M18 ruler, collapsed interiors paint nothing because
  the view-line map already routes them. Ink Text@alpha40; joins M24's
  role sweep with its own role. DoD: pixel band scans at known stop
  columns (ink at every interior stop for BOTH tab- and space-indented
  leads, none past the first non-ws char, none on empty lines), OFF
  kills all ink, negative-h-scroll clamp. Landed as specced: the guide
  set per line is {k·stop : k·stop < W} ∪ {the stops literal tabs land
  on}, W = the tab-EXPANDED rendered leading-ws width — so "\tx" lights
  column 4 while the same-width "    x" lights nothing (the VS Code
  asymmetry the tab clause carries); guides are per-line 1px segments
  (band height, unlike the full-height ruler) painted in the text slot
  loop UNDER the caret/glyphs, ink + gutter/ruler clip copied verbatim
  from M18, and the leading-ws scan is windowed + early-exiting like
  indentOfModelLine (kIndentWindow cap; stops past the window's right
  edge never computed). tabStopWidth_ is read LIVE each paint — the M23
  fan-out seam. Tests: `indentGuidesKnobOnOptions` (default ON, one
  emit per real change, same-value silence) +
  `indentGuidesPaintBandsAndHScroll` (pixel band scans over the
  tab/space/mixed/empty grid, OFF frame kills every lit column, ON-vs-
  OFF diff frames at h=60 show the shifted columns and ZERO diff left
  of contentLeft — the negative clamp — and a −100 public-door set
  clamps to 0 with the grid back at its unscrolled columns);
  `optionsMirrorsKnobsAndNotifies` grew the third options-only spy.
  One existing probe needed a pin: `paintClusterWindowXOffsetProbe`
  asserts its 200-space lead stays EXACTLY base, so it now pins the
  decoration OFF next to the M18 wash pin (same spirit, same comment
  slot). qmn-demo: `EditorSettings.indentGuidesEnabled` (13th knob) +
  the "Вертикальные линии отступов" checkbox in "Текст и отступы";
  defaults tripwire + customSettings extended.
- **M22 COMPLETE (2026-11-12): fold-gutter hover region + innermost-fold
  click.** No new public API at all (the probe-free DoD held): tracking +
  pixels + click state proved everything. The mandated offscreen probe
  ran FIRST and re-shaped the seam: Qt 6.12 REMOVED the QWidget hover
  virtuals (qwidget.h keeps only a `class QHoverEvent;` forward decl —
  the override attempt fails to compile), so QHoverEvent/WA_Hover are
  dead ends: the seam is `setMouseTracking` + the already-overridden
  `mouseMoveEvent` with a `Qt::NoButton` branch (the tracking gate IS
  the fold-strip gate: ctor + setLineNumbersMode flip both together).
  Hover state is anchored in MODEL rows (`hoverFoldRow_` + resolved
  start/end — the M16 drop-caret pattern: scrolling keeps the painted
  region glued to the fold for free); `innermostFoldAt(row)` resolves ON
  DEMAND at hover-move and FRESH at click-press (never on the paint
  path, the click never trusts the prior hover): a fold STARTING at the
  row wins (foldEndForLine's tightest end = exactly what the click will
  fold), else the nearest start above covering the row — indent mode
  scans model rows above (kFoldHoverScanCap 2048), grammar mode
  reverse-walks `highlight_->foldsFull()` (start asc/end desc ⇒ reverse
  visits each group's ends ascending, first end > start IS the tightest
  end — mirrors foldLine's same-start rule; groups short of the row are
  unreachable folds and the walk moves on). `foldables_` stays the
  windowed paint cache untouched; enclosing folds above the viewport are
  the resolver's scan's business, not the cache's. Invalidation is the
  buffer edit observer (the universal choke: typing/paste/undo/DnD/
  setPlainText alike) + every fold mutation door (foldLine/unfoldLine/
  revealLine/expandAll; collapseAll/toggleFold ride them) + ANY press
  (the dragLeave lesson: the clear never RELIES on a leave arriving) +
  the new `leaveEvent` override. Paint fills only the hovered fold's
  strip cells (x ∈ [textLeft−fz, textLeft), slots clamped to the window;
  hidden interior rows (visibleIndex −1) shrink a COLLAPSED fold's
  region to its start row by the map alone); ink is a fixed cool
  `QColor(150,150,150,46)` next to foldInk (R==G==B keeps the warm/red
  decoration predicates green; M24 routes it as a role). Click
  semantics widened deliberately from marker-row-only: a mid-fold click
  toggles the covering fold (caret NEVER moves), uncovered rows keep the
  caret fall-through, Alt+click/dbl-click/context-menu guards untouched.
  Tests: `mouseClickFoldZoneToggles` rewritten for the new rule (mid-
  fold toggle w/o caret move + fall-through asserted on an uncovered
  row); `foldHoverRegionPaintsAndClears` (single clean strip column
  xL−fz+2 — measured metrics dodge triangle/digits/hairline — exact-
  rect fill means covered slots read exactly lh band pixels of the
  blendOver(Base,150,150,150,46) predicate, everything else zero; all
  invalidators probed incl. the shrunken collapsed region and the
  press-clears-then-strip-press-toggle combo, and a wheel leg (one
  notch = 3*lh px) proves the MODEL-row anchor in pixels — the lit set
  travels with the fold, slot 3 lit and slot 9 (starting exactly where
  the fill ends) dark; the leg also caught that the probe column must
  be RE-DERIVED per document (the gutter widens with the digit count:
  46→55 for two-digit numbers));
  `foldHoverTrackingGatedByFoldStrip` (hasMouseTracking flips with the
  chrome; a FORCED sendEvent hover stays inert while the strip is gone:
  ZERO whole-frame diff — no repaint fires);
  `foldClickResolvesInnermostFold` (indent nest head/[0..4]/[1..3]: mid-
  fold folds the INNER, start-row self wins, subsumption through the
  door, fall-through caret) and `foldHoverGrammarInnermostClick`
  (python (0,4)+(2,3): hover pixel row-2/3-only proves innermost-over-
  outer on the reverse-walk; mid-inner click folds inner; next row
  resolves the outer (inner group's tightest end stops short — walk
  skips it) and folding subsumes the collapsed inner; fall-through on
  the grammar path too). qmn-demo: no new knob, nothing to wire.
- **M23 COMPLETE (2026-11-12): language-scoped properties.** Generalized
  the id into a small registry beside HighlightEngine's grammar table:
  per-language settable properties, first = `tabStopWidth`. Resolution
  while a language is active: LANGUAGE override (when set) > editor
  options > factory default — exactly Monaco's `[languageId]` model,
  which is what the owner asked ("языковые свойства перекрывают настройки
  редактора"). Tri-state WITHOUT std::optional crossing the boundary
  (Shiboken): the public child QObject `view/LanguageProperties.hpp` —
  set/clear + has-getters, -1 un-set sentinel on the getter AND the
  `tabStopWidthChanged(int)` signal (same-value sets + double clears
  silent), plain Qt types. `CodeEditor::languageProperties(id)` hands
  out lazily-created editor-owned children keyed by the SAME
  normalization HighlightEngine::setLanguage applies (trimmed +
  lowercased; the empty key = the plain-text state), connect-on-creation
  to the one fan-out seam. The effective value fans out to EVERY
  tab-width consumer: `tabStopWidth_` became the EFFECTIVE stop (all
  six live reads unchanged: soft-tab insert, the geo-slot tab-stop
  render grid, autoIndent math x2, guide stops, outdent) and
  `refreshTabStopWidth()` (override > template; on a real change: the
  pre-M23 setTabStopWidth body verbatim — resetGeoCache +
  updateScrollBarRange + update) runs from any override change, from
  `setLanguage`, and from the template door; `setTabStopWidth` now
  stores `tabStopWidthOption_` (the TEMPLATE; the options mirror reads
  it through friendship, so the bus and the demo settings round-trip
  never see a per-language number — the DoD's applyEditorSettings rule
  holds because `EditorSettings` goes through that mirror). The
  built-in registry starts EMPTY — upgrades stay behavior-identical,
  per-language defaults are IDE-side later. `availableLanguages()`
  unchanged; language-aware autoIndent (e.g. Python colon indent) is
  a named future hook, NOT in scope. DoD: met by
  `languagePropertiesTriStateAndSharedRegistry` (sentinel/signal,
  normalization identity, parenting, empty built-ins + unchanged
  availableLanguages), `languageTabStopOverrideFansOut` (insert count +
  xForCol literal-tab advance flips prove the geo wipe + autoIndent
  stop math), `languageTabStopOverrideGuideStopsPaint` (M21 pixel idiom:
  every guide column shifts with the override/clear),
  `languageTabStopFollowsLanguageSwitch` (flips with the active grammar,
  both normalization sides, unknown-id + empty-key rules) and
  `languageTabStopRidesAboveTemplateAndSettings` (template moves under
  the override, bus + mirror stay template-based, fall on clear).
  qmn-demo: no new global knob to wire (the dialog stays global by DoD).
  Binding re-run green is owner-side at tag time.
- **M24 COMPLETE (2026-11-12): themes.** One theme object landed exactly
  as specced: the public child QObject `view/CodeEditorTheme.hpp` (on
  the install allow-list, CodeEditorOptions/M23 pattern: back-pointer to
  the editor, ctor only stores it). Shiboken-safe surface: a 28-value
  `Role` enum + QColor get/set/clear/has + a `TokenKind`→QColor map +
  Q_OBJECT `themeChanged()`. Tri-state maps: an explicit QColor paints
  VERBATIM, an un-set entry falls back to the historical table — live
  QPalette nudges (Selection=Highlight@90, band=Highlight@45, wash=
  Text@30, frame=Text@90, sep/guides/ruler=Text@45/40/40, gutter digits
  =PlaceholderText) AND the fixed constants (fold gray 150, fold-region
  tint 150@46, find oranges, the severity family via `severityInk
  (Severity)`, ruler chrome + viewport frame). `Preset {Default,Light,
  Dark,Custom}` is a KIND TRACKER: any manual set/clear moves it to
  Custom, `applyPreset` replaces the whole map and announces exactly
  once (default "palette" = the empty map = today's live-QPalette
  behavior; Light/Dark are explicit pinned pairs, Dark's token map =
  today's fixed one — a test asserts value-equality with
  `HighlightEngine::colorFor` per kind). The editor gained the
  `theme()` door; its `themeChanged` connection wipes the GEO CACHE
  before repainting (token ink rides the cached format ranges — chrome
  reads live and needs no wiping), and `formatRangesForLine` consults
  `theme_->tokenColor(kind)` before `HighlightEngine::colorFor` (the
  invalid→skip-span rule unchanged). Every "set_theme routes it"
  comment resolved: the anonymous-namespace fixed-ink helpers (severity/
  find/breakpoint/ruler/fold/fold-region) are GONE, all paint sites read
  `theme_->ink(Role::…)`; the find QUAD wash layers its own paint-time
  alpha 80/130 on top of the role ink (documented). Deliberate scope
  note: the find bar and the DnD drag chip are separate widgets — they
  keep riding plain QPalette (documented in code). Metrics:
  `kOverviewRulerWidth` stays a constant (chrome geometry is not a
  theme knob). qmn-demo: 14th knob `EditorSettings.themePreset`, dialog
  "Тема:" combo (Default/Light/Dark rows — Custom is never a row; a
  Custom seed clamps to Default), applySettings SKIPS `applyPreset`
  when the kind already matches (no map-wipe/repaint per dialog accept),
  collectSettings reads the live `kind()`. DoD met: six new slots —
  `themeObjectTriStateSignalsAndKindTracker` (signal discipline + kind
  tracker + map namespaces), `themePresetSwapsGroundAndDarkTableMatches
  Engine` (ground probe BEFORE any preset + Light/Dark ground flips +
  Dark==engine table per kind), `themeRoleSwapFlipsBaseAndTextInk`
  (Base/Text swap), `themeTokenOverrideFlipsCommentInkAndRestores`
  (known-span token ink moves + only Comment moves + clear restores —
  no manual invalidation, so this also proves the geo wipe),
  `themeSeverityOverrideMovesDiagnosticInk` and
  `themeChromeRoleOverridesFlipFoldBreakpointFindProbes` (fold/breakpoint/
  severity/find-quad inks invert their M5/M6/M7/M13 probe predicates
  under role overrides and restore live on clear) — and the upgrade
  tripwire: the DEFAULT (empty-map) theme reproduces the pre-M24
  suite's pixels, proven by every untouched paint test passing
  unchanged (206 passed / 2 skipped, ctest 3/3).
  Binding re-run green is owner-side at tag time.

Phase DoD: each M2x tagged with ctest green + wheel rebuilt from the
pinned container (the binding picks up the options-mirror/theme/
language doors); qmn-demo wired per milestone; README/AGENTS gate
wording kept honest. Gate 2 opens when M20–M24 close.
✔ CLOSED 2026-11-12: all five cars landed (M20 06bf7b3, M21 7f4b8b8,
M22 3fbf574, M23 3291e4e, M24 7370598) and the untagged train ships as
ONE minor — tag `v1.5.0` (package VERSION 1.5.0, CHANGELOG cut, ctest
3/3 at HEAD: 206 passed / 2 skipped). The wheel rebuilt from the pinned
container AT the tag is the owner's release step; it carries the
options-mirror/theme/language doors into Python for the first time.
**Gate 1.5 CLOSED — Gate 2 may open.**

# GATE 2 — IDE surface (opened 2026-11-15) — ✔ CLOSED (v1.9.0 + v1.9.1, 2026-11-21)

Everything here is a *consumer* of the frozen v1 widget API; none of it may
require new view primitives (if it does, that is a Gate-1 design bug to fix,
not a Gate-2 workaround). The design knots below were decided 2026-11-15 in
planning, with the Vala/GTK4 IDE `iide` (`/home/kai/kaigit/iide`) mined for
prior art; its own `RECOMMENDATIONS.md` doubles as our anti-pattern list.

**Train ordering (decided): wrap → diff → LSP → DAP.** Wrap is literally M9's
deferred half — by the gate rule above that is a Gate-1 debt, and it is paid
BEFORE anything builds on row math: the diff alignment rows live in slot
space, so a late wrap would force a full revalidation round on diff tests.
The wheel-parity leftovers ride their owning cars, they are not a car of
their own. (AMENDED 2026-11-21: the glue-shelf train G1+G2 — see "The glue
shelf + ProjectSession" below — was ordered BEFORE car 4 by the user, since
the DAP glue lands ON that shelf.)

**Status at the 1.8.0 close (2026-11-19): wrap (M25), diff (M10 cars 1–3) and
LSP (M8 machines 1–7) are SHIPPED.** DAP is the one car left open, and the
deferred slivers ride it or their own follow-ons: M8b (signatureHelp, inlay
hints, foldingRange over the M13 fold API, pull diagnostics via the
registration registry), M10b (inline word-level diff, wrap×diff budget math,
original-side wrap), and the two pre-existing defects recorded verbatim below
(the undo-mark drift on type-over-selection, the overview-ruler perf cliff).
**The first deferred sliver is already BUILT (2026-11-19, right after the
close, no version bump): the glue-side popup TRIGGERING.** The hub owns the
DECISION, the view popups stay display-only: `LspHub::setPopupTriggers(editor,
bool)` (opt-in per OPEN document, OFF default = zero wire-byte change for
every existing test) taps `editApplied`/`cursorMoved` per registration; typing
a unit debounces `kCompletionTriggerMs` and classifies at fire time
(identifier -> Invoked, an advertised `triggerCharacters` char ->
TriggerForCharacter, anything else fires nothing), a superseded in-flight
completion is `$/cancelRequest`'d (`LspClient::cancel`, local -32802, the late
reply never clobbers a newer popup), and hover asks after `kHoverTriggerMs` of
idle NON-typing caret moves — skipped while completion owns the popup.
Completion rows decode to `{label, detail}` capped at 100; hover contents
pass VERBATIM (no markdown rendering, PLAN's popup shape); the hover frame is
the server's `range`, else the word at the caret, against the syncer MIRROR.
`tst_lsp` grew 62 -> 66 slots on the fakeserver's new `hoveron`/`reqlog`/
`cancellog`/`completiondelay=` flags (plain-`features` pins byte-identical).
The LIVE demo path shipped with it: `qmn-demo --lsp` (hub OFF by default —
`tst_demo` never spawns a server; clangd is not a CI guarantee), which wires
openDocument + `setPopupTriggers(true)` for every c/cpp tab on the hub's
built-in clangd spec.

**The second deferred sliver is BUILT (2026-11-21, no version bump): the
completion ACCEPT.** The VS Code shape (the user's choice): while the list
is visible the view routes Up/Down/PageUp/PageDown/Home/End to the ROWS
(the caret never moves), Enter/Tab accept, and a mouse release ON A ROW
accepts — a press alone only SELECTS. The one recorded DEVIATION from the
m6 display-only contract: the completion list loses
`WA_TransparentForMouseEvents` (rows became click-targets); a press on the
popup CHROME, a press on the editor, and any other key still dismiss both
popups, and Esc hides ONLY the list (a visible hover deliberately survives).
The view NEVER inserts: `CompletionItem` gained the additive `TextEdit
textEdit` field (all-zero default, carried OPAQUELY) and the view emits
`completionAccepted(index, item)` exactly once per accept (hide BEFORE
emit, so a glue re-show rides a closed popup). The insertion lives in the
hub: the `completionAccepted` tap connects for EVERY registration but the
trigger `on` bit + registration liveness + an all-zero-payload refusal make
anything unintended a silent no-op; the edit goes through the frozen
`applyTextEdits` door — one accept = one undo group, the syncer rides
`textChanged` like any local edit (server arrival proved by CONTENT: the
fakeserver hover echoes the word only a delivered didChange can spell),
and NO auto re-fire (the multi-unit accept edit is not typing). The hub
decodes the wire `textEdit` in both legal shapes — plain `{range,newText}`
and the insert/replace alternative ranges, PREFERING `insert` (anchored at
the request position) — and otherwise synthesizes `insertText`-or-`label`
as a zero-width insertion at the caret captured at trigger FIRE time;
`initialize` now advertises completion `insertTextFormat` 1 (PLAIN TEXT,
`snippetSupport` false — the popups have no snippet engine). The new field
+ signal ride ALREADY-BOUND classes: the three-copies stayed untouched, and
`CompletionItem` got a `Q_DECLARE_METATYPE` (signal parameter, the
`cursorMoved` precedent; container codegen rejected-log: unchanged
QFlags-only noise). Tst grew: codeeditor 254 -> 256 slots, lsp 66 -> 69
(the fakeserver decorates its EXISTING items — every row-count/label pin
holds — with the three payload shapes: plain textEdit, the insert/replace
pair one unit APART to pin the insert-preference, and insertText-only; the
sync-arrival slot arms `setDebounceMs(50)` so the accept's didChange sits
in the server long before the 500 ms hover ask reads it).

**The third deferred sliver is BUILT (2026-11-21, no version bump): the
SHARED hover popup — diagnostics ride the hover.** The user-decided shape:
ONE popup, the caret-line's decoded DIAGNOSTICS lead it (one line each:
the severity word, then the `[source]` label when the producer sent one,
then the message — multi-line messages print their FIRST line only, the
popup is a strip, not an output panel) and the server's hover contents
append at the end. Match = the range OVERLAPPING the caret's LINE (a
column mismatch never hides a current-line entry; the view's set is
sorted, so rows read top-left). `Diagnostic` grew the additive `source`
label — carried OPAQUELY (the painter ignores it, the round-trip getter
echoes it, Python sees it through the already-bound record, three-copies
untouched); the hub decodes the wire `source` and re-encodes it into the
codeAction `context.diagnostics` ONLY when non-empty, so machine 5's
scan-compare stays byte-symmetric (the fakeserver grew the `diagsource`
flag: both sides label, or neither does). The diagnostics half needs NO
provider and NO wire byte: the pushed set already lives in the view's
decoration state — with no hoverProvider the hover question is refused
LOCALLY and the popup fills from the diagnostics right away (pinned: the
reqlog spy sees ZERO hover REQs and the server stays READY). The recorded
DEVIATION from m6's contract: a null/empty hover result no longer HIDES
while the diagnostics half carries the popup — the hide survives only for
the EMPTY composition (clean caret line + no contents = m6 as shipped).
The FRAME: the server's `range` still wins, else the diagnostics frame
(the record CONTAINING the caret, else the first overlapping its line),
else the word at the caret, else zero-width — the wire parts decoded
against the syncer's MIRROR as always. The fakeserver's marker scan
(`diags`) feeds one error + one warning on line 0; three new lsp slots
(69 -> 72) pin the merged label text, the provider-free path and the
clean-line plain contents; the codeeditor round-trip grew the `source`
echo inside `decorationsRoundTripUpdateRemove` (no new slot).

**The fourth deferred sliver is BUILT (2026-11-21, no version bump): the
MOUSE-pointer hover.** The view grew the additive door `setMouseHoverEnabled`
(OFF default; enabling ORs a mouse-tracking bit of its own onto the M22
fold-strip condition) + the signal `mouseHovered(TextPosition)`: a
motionless button-less pointer inside the TEXT region fires it EXACTLY once
after `kMouseHoverDwellMs` (500 — the same hover cadence the glue's caret
trigger uses). This is dwell CHROME on the display side: the view only
REPORTS the point under the pointer (the existing `positionAt` math at FIRE
time, so a scroll under a still pointer hovers what sits under it NOW; the
caret and selection never move) and shows NOTHING. Reporting STOPS over
either popup (a visible hover stays in place — the m6 popup never chases
the mouse — and the completion list owns the moment), over the gutter +
fold strip, the overview ruler and the diff ORIGINAL window, and on the
widget's leaveEvent or any press. The hub route: a `mouseHovered` tap (the
completionAccepted pattern: connected for EVERY registration, the `on`
bit + registration liveness + the completion-owns-the-moment rule make
everything else silent) lands in `fireHoverAt` — the shared-hover
composition core, REFACTORED so both routes ride it anchored at the hover
point, the caret path keeping a thin fire-time wrapper (which also clears
the mouse cache: a caret popup is a different region). A hub-side cache
skips the ask when the pointer re-settles on the SAME point while that
hover is still visible (no second wire ask for one dwell-region). Two new
slots pin it: codeeditor 256 -> 257 (the door-OFF silence even when a move
ARRIVES via sendEvent — the gate is the view's own, not Qt's tracking
filter — the {0,6} report, once-per-stillness, the caret/selection inert,
the gutter/popup/press/leave cancels) and lsp 72 -> 73 (the fakeserver
hover echo `HOVER foo off=12` proves the ASK rode the pointer point, not
the parked caret; a same-cell re-settle keeps the reqlog at ONE hover REQ).
The door + signal ride the ALREADY-BOUND CodeEditor: three-copies
untouched, the `static constexpr` dwell constant stays C++-only exactly
like `kOverviewRulerWidth` (Python sees the pair + the signal, probed in
the container).

**The test-infra flake fix rides this sliver (2026-11-21): the fakeserver
watchdog 20 s/25 s -> 120 s/60 s.** A loaded full-suite run stretched the
lsp binary 35 s -> 150 s and the capability-slot server died at the OLD
20 s lifetime watchdog while its 30 s QTRY doors were still legitimately
open — `exitCodeOf(0) == 3` read as a contract failure but was starvation
(the af0ff35 lesson applied to the leftover half: af0ff35 raised the DOOR
budgets, the SERVER lifetime was missed). The deaf-mode 60 s keeps its
roomy margin over the pinned 10 s initialize timeout; a truly hung session
still dies LOUD (exit 3 + stderr) far inside ctest's 1500 s default. Under
pathological synthetic load (six pinned busy-loops) even a 30 s door can
legitimately expire — the pin then reads as a clean QTest timeout, never
as a confusing exit-code oracle.

**The fifth deferred sliver is BUILT (2026-11-21, no version bump):
GRAMMAR EXTENSIBILITY — a runtime, process-wide grammar registry.** The
user-decided shape: (1) registration BY ADDRESS + a .so loader; (2) id
conflict = UPSERT with a LIVE rebind (a custom `python` MAY shadow the
vendored one); (3) the capture-role override doors ride the SAME sliver.
Six additive static doors on the ALREADY-BOUND `CodeEditor` (three-copies
untouched, rejected-log: unchanged QFlags-only noise):
`registerGrammar(id, qintptr languageAddress, highlightsQuery, foldNodeNames)`,
`unregisterGrammar(id)`, `grammarAddress(id)`, `loadGrammar(fileName,
symbolName)`, `setCaptureRole(id, captureName, TokenKind)` +
`clearCaptureRole`. The address is TYPE-ERASED to `qintptr` (a Python int)
so `tree_sitter/api.h` never enters the public header (Shiboken rule +
the PRIVATE qmn_ts link); Python calls it with `grammarAddress("python")`
out of the box. The mechanics: `HighlightEngine`'s frozen static `kRegistry`
array became a function-local-static `QVector<LangEntry>` (id, language
POINTER, owned query bytes, fold-node list, role-override map) seeded from
the vendored five, plus a generation counter; every engine carries
`regGen_` and `refreshIfNeeded` runs `reconcileRegistry` when it lags —
ONE integer compare on the paint fast path, no new mapping/geometry door.
A write reaches attached editors on their NEXT pass: same language
pointer -> the tree and the line index SURVIVE (query/capture-roles/folds
rebuild only), a DIFFERENT pointer -> `ts_parser_set_language` + tree drop
+ full reparse, entry GONE -> the editor falls to plain text and
`language()` empties (the unplug is next-pass, not door-synchronous —
pinned). `registerGrammar` VALIDATES the language through a scratch
`ts_parser_new`+`set_language` AT THE DOOR (version/ABI checked before
any paint can touch it; a zeroed TSLanguage reads version 0 and is
refused CLEANLY); what no door can validate is the pointer VALUE — the
contract says the address comes from `grammarAddress`/`loadGrammar`/one's
own compilation. Empty query = parse-only mode (folds/line tracking ride
the tree, no colors); foldNodeNames filter through `composeFoldQuery` as
always; role overrides ride ABOVE the fixed `kindForCapture` table AT
QUERY-BUILD time (unknown names GAIN a role, known names change it,
`Text` = paint nothing). `loadGrammar` honors the ecosystem convention
(`tree_sitter_<base>`, explicit symbolName overrides), KEEPS EVERY loaded
handle open forever (grammar unloading dangles — the ecosystem bans it)
and returns 0 on load/symbol failure. The new slot
`grammarRegistryRegistersUpsertsRolesAndUnplugs` (codeeditor 257 -> 258)
drives the whole surface — including a REAL second python parser: the
vendored `parser.c`+`scanner.c` compiled a SECOND time as a SHARED test
fixture (`qmn_pygrammar`, distinct pointer -> pins the live-swap reparse),
plus `qmn_fakegrammar` (libbogus.so: loads, calls, REGISTERS-AS-REFUSED) —
both wired via `target_compile_definitions` paths like the fakeserver
precedent, neither installed (not in any export set; consumer smoke
clean). The tests dir needed its own `enable_language(C)`: third_party's
enablement lives in ITS directory scope and sibling subdirs never see the
language-rule variables. The process-wide table is GUI-thread discipline
like everything here (no atomics); every id the slot mints is unregistered
again, and the vendored five ids stay byte-untouched for the other slots.

**Known pre-existing bug (recorded 2026-11-15, deferred to its own small
car):** bracketed type-over-selection in `insertTextAtCaret` (the
`beginEditGroup` bracket around `deleteSelection` + insert, found via a
typeover through the accessible `replaceText` door) pushes TWO undo groups
(serial +2, depth +2) for ONE `reconcileUndoMarks` call, so `undoMarks_`
lags the core's history by one entry. Debug-only symptom: the
`Q_ASSERT(undoMarks_.size() == buffer_.undoDepth())` trips in
`accessibleTextOffsetsMapDocumentAndDriveCaret`; it REPRODUCES ON CLEAN v1.6.1
main (verified by stash), release builds stay silent but caret marks drift
(undo restores a stale caret position). This is frozen Gate-1 undo mechanics —
fixing it is deliberately NOT folded into an M25 car; it gets its own fix car
with its own tripwire.

**Known pre-existing perf cliff (recorded 2026-11-16, deferred to its own
car):** the overview-ruler stripe loop (v1.6.1 code, unchanged by M25 except
the lines→slots unit) calls `buffer_.offsetOfLine` once per stride sample,
and `offsetOfNthNewline` scans WITHIN the holding piece from the piece start —
on a ONE-PIECE (loaded, not typed-into) document that is O(doc). Measured on
a 12k-line/6MiB single-piece doc: ~1 ms per call x ~400 samples = ~230 ms
per paint, IDENTICAL with wrap ON and OFF (bit-parity holds; the wrap layer
itself stays inside its 8 ms escalation budget — the M25 resize-storm test
measures the wrap legs with the ruler OFF and says so). A production user
resizing a big loaded file pays this in shipped v1.6.1 too. The fix belongs
to the core's line index (per-piece newline position lists or a line cache),
not to the wrap layer — its own car with a bench tripwire, never folded into
M25.

### CodeDocument (new public view QObject; lands first inside M25)

Decided 2026-11-15 (owner proposal). `src/view/CodeDocument.{hpp,cpp}`: a
QObject that OWNS the `TextBuffer` (the editor's `buffer_` value member
becomes a pointer — the one honest piece of view surgery in Gate 2, guarded
by the 210-slot `tst_codeeditor` suite); `CodeEditor::document()` returns the
editor-owned document (lifetime pattern = `options()`, non-null, attached in
the ctor). Public: `setPlainText/toPlainText`, read-only line getters,
`setDocumentUri(QString)/documentUri()`, modified = `markSaved() ->
isModified()/modificationChanged(bool)` (v1: reset ONLY by explicit
`markSaved()` — the undo-back-to-baseline refinement waits on a core undo
hook, documented interim), `documentSaved()`-style signals stay consumer
concerns (real I/O is theirs). Signals: `textChanged()`, **`editApplied(int
start, int end, QString inserted)`** — offsets in the PRE-OP frame, exactly
LSP `contentChanges` semantics; one emit per primitive mutation including
undo/redo replay; emitted after the mutation, before the `textChanged()`
ping; plain Qt types so it Shibokens free. Contract: **one editor per
document in v1** — two editors on one buffer would fight over the single
core edit-observer (the highlight engine's slot); multi-view editors are a
separate future machine that needs a core multi-observer first, and the
diff car does NOT need it (two documents in one widget, not two widgets on
one document). Language stays on the VIEW (a render property; moving
languageId to the document touches `LanguageProperties` machinery — not in
this car).

### M25 — soft wrap (car 1; includes the CodeDocument migration)

- **Units (the one sanctioned contract change):** no new public doors.
  `visibleLineTotal()` counts VISUAL SLOTS; `visibleIndexOfModelLine()` = the
  line's FIRST slot (-1 hidden); `modelLineForVisibleIndex()` maps a slot to
  its owning line (continuation slots → the same line); `firstVisibleLine/
  visibleLineCount` stay row-windowed; `totalHeight() = 2·padding +
  visibleLineTotal()·lineHeight`. CHANGELOG carries this as a semantic
  (unit) change, `parity_monaco.py`'s `lh` scroll math is revalidated.
- **One slot-space table:** `HiddenRun` moves to slots; fold∧wrap stays ONE
  table — `foldLine` hides the slot range `[slot(start+1) .. slot(end+1))`
  and may clip a wrapped line's slots PARTIALLY (decided over the
  "hide-the-whole-line" simplification). Blank alignment rows (car 2) will
  be the positive-weight direction of the SAME table.
- **Behavior:** WordWrap; unbreakable tokens OVERFLOW (never char-break);
  wrap width = viewport minus gutter/padding/fold-zone; when wrap is ON the
  h-scroll doors degrade to no-ops; continuation rows get full width (visual
  indent = a later `options()` knob, not in this car); current-line wash
  covers ALL slots of the line; fold markers ride the first slot, the
  hidden-run ellipsis the last visible slot before the range; caret up/down
  keeps column proximity across slots.
- **Cache:** GeoSlot grows wrap segments, keyed `(line, text, width)`;
  resize invalidates LAZILY per viewport with the HighlightEngine budget +
  escalation pattern. Perf gate: wrap-OFF cost must be byte-identical to
  v1.6.1 (early-out), per-keystroke budgets unchanged.
- **Knob:** `softWrapEnabled` in `CodeEditorOptions` (14th) — EditorSettings
  + dialog + `tst_demo` drift tripwire move together.
- **DoD:** pure view-line-map tests BEFORE wiring (the E1→E2 lesson, risk
  №3); numeric tripwires — slot-sum identity, caret-y = slot·lh, hit-test
  correctness mid-wrap, up/down column proximity; resize storm on the perf
  doc inside the escalation budget.

### M10 — diff view (car 2)

- **`src/diff/`** — new QtCore-only layer: Miller–Myers over hashed lines
  (pure, headless, tested like `tst_textbuffer`; ctest grows a 4th test
  `diff`) producing hunks + the alignment table. **Layering decision
  (2026-11-16, owner):** `qmn_view` PRIVATE-links `qmn::diff` — diff is a
  pure QtCore layer like `core`, NOT a network layer, so the
  "never in the view" isolation applies to protocol/LSP/DAP only; no diff
  type appears in ANY public view header (the doors take `CodeDocument*`/
  `QString` + view-nested types only, so they stay Shiboken-wrappable and
  the link never propagates to consumers' compiles; installed-package
  export mirrors the `qmn::internal_tree_sitter` mechanism: link-only
  internal target). The demo/app side still owns *when* and *what* to diff.
- **Doors (widget-shaped parity, because qtmonaco's `open_diffs` is a
  method OF the editor, not a container):** `setDiffDocuments(CodeDocument*
  original, CodeDocument* modified, language)` + a plain-QString overload,
  `clearDiffDocuments()`, `isDiffMode()`, `nextChange()/previousChange()`
  (over the existing `revealAt`). In diff mode: caret/undo/`textChanged`/
  `cursorMoved`/`toPlainText()` all speak the MODIFIED document (qtmonaco:
  `_value = modified`); original is selectable-for-copy but never editable;
  find/fold/`setHighlightedLines` apply to modified; `readOnly` applies to
  modified (original is always read-only, same as Monaco).
- **Paint:** two content columns + a gutter per column + the connector
  strip; ONE row axis — `visibleLineTotal()` = aligned rows, blank rows are
  the positive-weight extension of the HiddenRun machinery in slot space
  (no second map).
- **Theme:** additive `Role` entries `DiffAddedBand/DiffModifiedBand/
  DiffDeletedMarker/DiffConnectorFill/DiffChangeGutterMark` — severity
  colors are NOT overloaded for diff.
- **Live update:** `editApplied` (the signal's car is THIS one, not M8 —
  the diff needs re-key deltas just as badly as the syncer does) → hunks
  debounced-recomputed in v1 with a budget, caret-anchored re-alignment (no
  row jumps); incremental application and word-token inline highlight are
  M10b.
- **Descoped (honest):** the tree-sitter structural-alignment pass moves to
  a follow-on car — line diff is the permanent basis and the permanent
  fallback; AST alignment can only ever be a REFINEMENT and physically
  cannot live in `src/diff/` (vendored tree-sitter is `qmn_view`-private).
  Inline/unified diff mode and Monaco `options` mapping: out of v1,
  documented.

- **Car-round ownership + axis decisions (2026-11-16):** the editor's OWN
  attached document IS the modified side — caret/undo/find/fold/
  `textChanged`/`toPlainText`/`readOnly` speak it natively, zero surgery;
  the original is a **detached (standalone) `CodeDocument`** — the new
  no-editor ctor installs its own core edit-observer, so its `editApplied`/
  `textChanged`/`modificationChanged` fire (this replaces M25's "detached
  documents are silent" note, which already reserved the diff car). The
  pointer door requires a detached `original` and keeps it NON-OWNING (a
  `destroyed()` hookup clears diff mode); a `modified` pointer different
  from `document()` is a one-shot text feed through the editor's replace
  machinery (the editor's model stays the single writable truth). The
  string door feeds both sides (the original into a lazy editor-owned
  child standalone doc). `language` = ONE language for the whole diff
  view (routes through `setLanguage`).
- **Row axis (the M25 machinery generalized):** aligned rows are the slot
  space, exactly one live space at a time (diff > wrap > fold/plain):
  blank cells are weight-1 pseudo-rows with no backing line (the
  positive-weight twin of the fold `HiddenRun` machinery — same prefix-sum
  algebra, keyed by ROW not line, no second map); a collapsed fold zeroes
  the weight of every row whose MODIFIED line it hides (the original
  twin hides with them — honest v1); soft wrap is **inert in diff v1**
  (the wrap seam keeps fed so the map stays alive for the diff-off world;
  two-column wrap budget math is a follow-on car). `visibleIndexOfModelLine`
  / `modelLineForVisibleIndex` speak MODIFIED lines over that axis
  (blank-slot inverse = nearest visible modified line, nearest-below
  first). `nextChange`/`previousChange` use the strict-edge rule (from any
  line at/inside a hunk, next goes to the NEXT hunk) and do NOT wrap
  around at the document edges (documented divergence from Monaco's
  cyclic navigation).
- **Live update (v1 mechanics):** every primitive mutation of the modified
  buffer (the editor's observer pass) and every `editApplied` of the
  original doc → a 120 ms single-shot debounce → FULL recompute with the
  engine's auto budget → caret-anchored scroll restore (the caret keeps
  its screen row; a caret inside a vanished line degrades to nearest-
  line clamping). Fold-map changes re-key the row axis WITHOUT recompute
  (prefix tables only).
- The `diff` engine result never leaks through the header: the state sits
  behind a forward-declared `DiffState` (defined in the .cpp, holds the
  engine records + the row prefix tables + the modLine→row map).
- **Machine 3 — the two-column chrome (decided + built 2026-11-17).** The
  ORIGINAL side enters the widget THROUGH THE GUTTER: `gutterWidth()` grows
  by `diffChromeWidth()` and the x-frame tiles the gutter with zero slop
  (`pad` = `gutterInnerPad()`, `bpPad` = the v1 breakpoint slot, `fz` =
  `foldZoneWidth()`):
  `[padding_, +bpPad)` breakpoint slot (v1) | the fold zone FLIPS from the
  gutter's right edge to its LEFT one — the new door `foldZoneLeft()` =
  `padding_+bpPad` (flush, no inner pad) — | ORIGINAL digits column
  (`diffChromeDigitsCol` = orig-digit-count × cell + 2pad; the ORIGINAL
  document decides the digit count, it never reflows) | ORIGINAL text read
  window (`diffChromeTextCol` = the 50/50 split:
  `clamp(round((width() − 2·padding_ − gutterV1Width() − digits − gap) / 2),
  12..60 cells)`, so the read window and the MODIFIED text region come out
  the SAME width up to ≤1px qRound slop — the live-check fix of
  2026-11-17 replaced a flat 0.30 × width(), which left the left half
  visibly narrower; never document- or hScroll-dependent; the read
  window has NO horizontal scroll, clicks clamp to its last reachable
  col) | CONNECTOR strip (`diffChromeGap` = max(10, 1.5 × cellW)) | the
  MODIFIED number column `[stripRight, contentLeft())` keeps v1 verbatim
  (digits + both pads, right-aligned at `textLeft − pad`). `stripRight ==
  origTextRight + diffChromeGap()` (== chrome block's end); `diffChromeHit`
  = `[foldZoneLeft()+fz, stripRight)` — the modified number column stays
  OUTSIDE the hit zone, so v1 gutter clicks (breakpoints, caret-to-col-0)
  keep their exact v1 semantics. The three public geometry doors
  (`diffChromeTextCol/DigitsCol/Gap`, summed by `diffChromeWidth()`) are
  the single definition `diffFrame()` lays out and `gutterWidth()` sums —
  no mapping/geometry PRIMITIVE added (Gate-1.5 additive precedent).
- **The ORIGINAL column is a read-only canvas with ONE data path** (the
  public door `originalSelectionText()`): click/drag/double-click selection
  in ORIGINAL coordinates + `copy()`. Selection state = anchor+caret (v1's
  `anchor_/caret_` mirror) with an offset-sorted pair derived by the ONE
  writer; a plain chrome press sets anchor==caret (a placement), Shift
  moves the FAR end from the anchor only when the chrome already owns a
  caret (a first Shift+click into an empty column places), drags extend
  from the anchor. Chained double-clicks run v1's 3-step chain verbatim
  in ORIGINAL space: dclick#1 word, dclick#2 whole line + trailing
  newline, dclick#3+ grow one line per click with v1's edge-flip rule.
  Routing: a press outside the chrome block drops any live original
  selection (the selection focus rule); the chrome swallows right-clicks
  and its own context menu (the selection stays live — Ctrl+C is its
  exit); ANY key press drops it EXCEPT the Copy shortcut and bare
  modifier presses (Shift must be holdable for Shift+click); `cut()`
  drops it and runs v1's verb on the MODIFIED side (the ORIGINAL is never
  cuttable, its document is untouchable); `paste()` is deliberately NOT
  exempt (it speaks the clipboard into the modified buffer).
- **Paint split:** `drawDiffChromeUnder` (after the selection quads,
  before the gutter pass) paints the MODIFIED bands (`rowKind`: replace →
  ModifiedBand, pure insert → AddedBand, pure delete → no band — the
  hatch is its marker) and an OPAQUE Base ground over the chrome block
  (the v1 current-line/highlighted-lines wash spans x=0..width() and
  paints BEFORE this pass — the read side gets its own frame; the fold
  zone stays OUTSIDE the ground and rides the v1 wash verbatim);
  `drawDiffChromeOver` (after the text loop) paints the connector
  wedges, the 45° delete hatch + row frame over the blank MODIFIED number
  cell, the 2px `DiffChangeGutterMark` bar at the strip's right edge for
  replace rows, and the original-selection wash/extent hairlines (clamped
  to the read window). Geometric AA is off (no render hints), so the
  pixel tripwires assert exact role colors.
- **The read window speaks the SAME token roles (live-check follow-up,
  2026-11-17):** the chrome's text pass is syntax-highlighted through a
  SECOND `HighlightEngine` instance (`origHighlight_`) over the ORIGINAL
  buffer — same grammar, same protocol: created fresh in `beginDiffMode`
  (attach → `setLanguage` rebuilds its line index from the fed text),
  dropped by `clearDiffDocuments()` (it borrows the original's buffer),
  fed incrementally by the original doc's `editApplied` fan (the same
  connect that restarts the diff debounce), and windowed by paint from
  the ORIGINAL line range of the rows about to be drawn (not the
  modified-side model window). Drawing rides v1's FormatRange protocol
  verbatim (theme token map → `HighlightEngine::colorFor` fallback →
  skip invalid, grapheme-snap; uncolored runs and language-less sessions
  keep the GutterDigits pen, the single-pen path). Word-level INLINE
  diff coloring stays M10b's. Tripwire:
  `diffOriginalChromeSyntaxHighlight` (Keyword+String inks in the read
  window + the live-edit re-color through the original doc's own door).

### M8 — protocol core + LSP (car 3) — ✔ CLOSED 2026-11-19 (package 1.8.0)

✔ **CLOSED 2026-11-19 (1.8.0, all seven machines landed):** 1 protocol
7212000 → 2 `LspClient` + fakeserver 86fdeed → 3 syncer + position converter
99e14d1 → 4 the `LspHub` app glue 089159f → 5 the write path f25640c → 6 the
popups + `willSaveWaitUntil` 449e11c → 7 the qtmonaco parity wrap 23c537a.
Gates at the close: ctest 5/5 with the `lsp` binary at 62 slots (grown inside
ONE entry, per the 2026-11-17 amendment) and `tst_codeeditor` at 254; the
consumer packaging smoke green against the WIDENED export set
(`qmn::protocol` + `qmn::lsp` are real exports, `qmn_glue` is app code and
ships nothing); the pinned container's `--wheel` green (codegen clean, smoke +
qtmonaco parity against the REPAIRED 1.8.0 wheel); and the manual close-car
clangd probe **PROBE-OK (7 steps)** against clangd 23.1.5 — the first run of
this ritual, exactly as PLAN's 2026-11-18 decision required it. Two car-sized
lessons survive in the code: the layer rule is now literal (nothing under
`src/protocol|lsp` knows a widget, the hub is a CLIENT of both sides), and the
fakeserver's exit code is an oracle no assertion can fake — it caught our own
encoder counting CODE POINTS where the model counts UTF-16 CODE UNITS. What
M8 deliberately did NOT do, all recorded above: no `set_lsp_header` pair, no
semanticTokens painting (decoder-only), no markdown in the popups, glue-side
popup TRIGGERING left to the app — that last one is WIRED post-close (see the
status paragraph above: `setPopupTriggers`, 62 -> 66 slots). DAP (car 4) is
the one Gate-2 car left open.

Machines built (2026-11-18): 1 `src/protocol/` ✅ → 2 `LspClient` + fakeserver
oracle ✅ → 3 document syncer + position converter + the `sync`-mode fakeserver
✅ (lsp binary at 39 slots; the crashonce one-shot is HARNESS-side — the
fakeserver flag is per-process, so only spawn #0's argv carries it) →
4 app-layer glue ✅ (2026-11-19): `src/app/glue/LspHub` (a NON-exported
`qmn_glue` static lib — app code like `qmn_demo_app`, package surface
unchanged): server matrix + `.qmn/lsp.json` deep merge + lazy start +
`editApplied`→`applyDelta` + the diagnostics decode into
`CodeEditor::setDiagnostics`. lsp binary at 46 slots and now
widget-carrying (`QTEST_MAIN`, offscreen, links `qmn_view`). Two lessons
this car paid for: **the hub destructor owns the stop barrier** (a bounded
`kStopBarrierMs` pump — without it `~QProcess` SIGKILLs a server that never
answered its `exit`, "QProcess: Destroyed while process is still running");
and the fakeserver's OWN encoder counted CODE POINTS where the model frame
counts utf-16 CODE UNITS — one character per surrogate pair of drift, caught
by the two-sided design on the first utf-8 diagnostics run. Machine 5
(the WRITE path — feature request doors + the four-shape `WorkspaceEdit`
decoder + an ALL-OR-NOTHING applier + the view door `CodeEditor::applyTextEdits`
+ the fakeserver `features` mode) ✅ (2026-11-19): lsp binary at 57 slots,
ctest still 5 entries. It is also the FIRST M8 machine to widen the VIEW
surface — the binding's three copies grew the nested `TextEdit` record
(typesystem entry + a `_generated` TU name; the codegen CLI rides the
already-listed `CodeEditor.hpp`), `--codegen` rejected-log clean for
`applyTextEdits`, and the door was probed from the container build tree
(list in, bottom-up walk, ONE undo group reverses it). The hover/completion
POPUPS and `willSaveWaitUntil` slide to machine 6 — the write path ships
without them. Rules machine 5 decided (in code now): every feature door
flushes the syncer first and refuses LOCALLY (SERVER code `-32601` on the
reply, id 0) when no spec claims the language, no live server serves the
uri, or the capability is absent — nested gates included
(`completionProvider.resolveProvider`); the applier gates EVERY uri of a
decoded edit before touching anything — structure operations (create/rename/
delete file) hand to the app whole, version-pinned `documentChanges` are
checked AFTER a flush (version == what the server holds), cross-wire
(`servingClient`) guard, readOnly and overlapping-range refusals — and then
applies per document via the `beginServerEdit`/`endServerEdit` pair
(N documents = N undo steps); the hub answers the server's OWN
`workspace/applyEdit` with the truth (`respondApplyEdit`) and relays
`window/showMessageRequest` WITHOUT answering — the first answer to
`respondShowMessageRequest` wins over the client layer's Null default, and
the fakeserver judges both halves from its side (`APPLYREQ-OK`,
`APPLYCHECK-OK`, `APPLYREFUSE-OK`, `MSGREQ-OK`/`MSGREQ-NULL-OK` ride the
didSave-marker + stderr channel, since client→server answers are traffic
the test cannot see).
Machine 6 (the POPUPS + the `willSaveWaitUntil` save path) ✅ (2026-11-19):
  lsp binary at 60 slots, ctest still 5 entries. The VIEW side (surface
  widened additively again): nested records `CompletionItem{label,detail}` +
  `HoverRange{startLine,startCol,endLine,endCol}` and six doors
  (`showCompletionList`/`hideCompletionList`/`completionListVisible`,
  `showHover(range,plainText)`/`hideHover`/`hoverVisible`); the popups are
  `FindBar`-style view-internal widgets in CodeEditor.cpp — display-only and
  FOCUS-INERT (`Qt::NoFocus` + `WA_ShowWithoutActivating`, and
  `WA_TransparentForMouseEvents` on the list AND its viewport, else the list
  swallows the click and the auto-hide contract breaks on REAL clicks —
  QTest-on-the-popup alone never catches that), a selectable hover label
  would too; press on EITHER popup dismisses BOTH. Anchors ride EXISTING
  geometry only (the a11y characterRect y-formula + `xForCol`): the
  completion anchor freezes at SHOW time, scroll/resize RE-PLACE a visible
  popup, the wheel never hides one (documented choice), the shared placer
  FLIPS above when the below branch overflows; empty payload HIDES, re-show
  REPLACES in place. +3 tst_codeeditor slots (the visible-door pins need
  `editor->show()` — `isVisible()` is false under a hidden ancestor, the M6
  findBar trap again). The SAVE path is HUB-side, not syncer-side: the
  `textDocumentSync` OPTIONS-OBJECT gate (`willSaveWaitUntil:true` — the
  integer change form can never carry it) → flush → request (reason 1) →
  the reply decodes as bare `TextEdit[]` OR `WorkspaceEdit` → the applier
  (its `endServerEdit` full sync rides BEFORE the didSave, so the server
  saves the EDITED model) → didSave → `markSaved` rides the REPLY; refusal
  or failure never vetoes the save; no capability = byte-identical
  synchronous door. The fakeserver `wswu` flag declares the options object
  and runs the drills (bare list replies applied to its own model + the
  `g_applyVerify` oracle reused; the REFUSE drill answers a
  WorkspaceEdit naming a not-open uri — honest deviation: the spec's
  result is `TextEdit[]|null`, only this shape can carry a refusal the
  uri/version guards act on); tripwires exit 2 if a wswu request reaches a
  server that never advertised it or if didSave overtakes the sync
  (`WSWU-SAVE-OK`/`WSWU-REFUSE-SAVE-OK`). The binding's three copies grew
  BOTH records (typesystem + two `_generated` TU names, 14→16; the codegen
  CLI rode the already-listed `CodeEditor.hpp`) — and the drift tripwire
  earned its keep: forgetting the CMake TU entries configured CLEANLY,
  ninja silently skipped compiling them, and smoke died at import with
  `undefined symbol: init_qmn_view_CodeEditor_CompletionItem`. Probed from
  the container build tree (shown editor): the doors bind camelCase and
  work; records are built default-ctor + field assignment — kwargs being
  silently swallowed is shiboken UNIVERSAL (PySide6's own
  `QPointF(x=1.5,y=2.5)` reads back 0.0/0.0, and our v1.5 `TextPosition`
  behaves identically), not a machine-6 regression.
Machine 7 (the PARITY WRAP — qtmonaco's `add_action` +
  `update_workspace_configuration`) ✅ (2026-11-19): lsp binary 60→62 slots,
  tst_codeeditor 252→254, ctest still 5 entries. The VIEW side (surface widened
  additively): doors `addContextAction(id, label)` +
  `storedWorkspaceConfiguration()`/`setStoredWorkspaceConfiguration(QString)`
  and signals `contextActionTriggered(QString)` +
  `workspaceConfigurationChanged()`; custom items append BELOW a separator
  under the built-ins in registration order, re-adding an id REPLACES its
  label and keeps the slot, an empty id is a local refuse, and the read seam
  is `QStringList contextActionIds()` — deliberately NO new bound record type
  (a record would grow the binding's three copies for one string). Naming
  divergence (decided): the door is `addContextAction`, NOT `addAction`,
  which would hide `QWidget::addAction(QAction*)` from every C++ consumer.
  The qtmonaco `language` precondition stays a SHIM-only accepted-and-ignored
  parameter — the native editor is already scoped per document. The VIEW is
  the OPAQUE BUFFER (it never parses, never applies — the glue is the only
  reader); the HUB owns "buffered until init": `LspClient::ready` pushes the
  buffer for that spec's registrations, `openDocument` pushes after `open`,
  and the live re-push connect's context is `reg.syncer` so it dies with the
  registration and a re-OPEN cannot double-send. Two refusals are LOCAL and
  silent: an EMPTY buffer means "never configured" and sends NOTHING (an
  empty `settings` object would claim "no settings", a different thing), and
  a buffer that is not a JSON object has no legal params shape. The
  fakeserver `config` flag judges the wire from its side — config before
  `initialized`, or absent/non-object params, or an absent/empty `settings`,
  is exit 2 — and echoes every accepted object as `CONFIG-<n> <compact json>`
  through `window/showMessage`, so order AND payload are pinned byte for
  byte; the second slot runs machine 4's crash ladder (buffer set while the
  client is FAILED → nothing travels → the app's `restartServer` re-reads the
  VIEW, not a hub-side cache). No new bound type, so no codegen run owed for
  this machine. Shim side: `add_action(action_id, label, language=...)` and
  `update_workspace_configuration(dict)` (dict → sorted compact JSON, the
  exact string the hub pushes), relaying `context_menu_action_triggered(str)`
  and `workspace_config_updated(bool, str)` — where `True` means the buffer
  was accepted LOCALLY, not that a server confirmed it (v1 has no round-trip
  to report, decided divergence). And `set_lsp_header`/`get_lsp_header` stay
  ABSENT ON PURPOSE: qtmonaco's header is text prepended to the document ON
  THE WIRE ONLY, while all six native LSP paths rest on the invariant "the
  server's document IS the editor's document" — caret requests, response
  ranges, syncer deltas and undo would each pay a manual ±H shift, and the
  all-or-nothing applier + version pins turn any off-by-one into silent
  feature death; server context belongs in `initializationOptions`, the
  workspace configuration, or a second document.

- **Layers:** `src/protocol/` (QtCore+QtNetwork, zero view — Framing with
  full header-block parse + 64 MiB upper bound that fails as a transport
  error, not an allocation; ProcessTransport via QProcess stdio;
  TcpTransport; RpcClient = id allocation + pending-map + per-door timeouts
  (initialize 10 s, feature doors 5 s, NOT a blanket 15 s) + `$/cancelRequest`
  on supersede/timeout + a write queue whose errors SURFACE + the two-phase
  stop barrier + pending-eviction with a `TransportClosed` error) →
  `src/lsp/` (LspClient, document syncer, position converter, server
  matrix) → `src/dap/` (car 4, same RpcClient/transports, DAP envelope
  `seq/request_seq/command`). New export sets (planned: `qmn::protocol`,
  `qmn::lsp`); the protocol layers NEVER know CodeEditor/CodeDocument —
  "zero widget dependency" holds literally; glue (diagnostics→
  `setDiagnostics`, syncer↔`CodeDocument::editApplied`) lives in the app
  layer. QtNetwork joins `find_package` (qt6-base is already a CI dep).
- **Server→client rule "always answer, never lie":** implement
  `workspace/applyEdit` (→ glue), `workspace/configuration`,
  `workspace/workspaceFolders`, `window/showMessage` (→ SIGNAL, visible —
  not a debug print), `window/logMessage`/`$/logTrace`, `$/progress` +
  `workDoneProgress/create`; unknown request → `-32601`, unknown
  notification → ignored. **`client/registerCapability` gets a real
  capability registry** (decided 2026-11-15 over the `-32601` shortcut: the
  server drives; statics are not declared where dynamic registration is
  expected; unknown registration method → error response). v1 registration
  sources: completion/hover/definition/references/codeAction/formatting/
  rename/textDocumentSync-change.
- **semanticTokens (decided 2026-11-15):** the WIRE + decoder ships (full
  tokens, legend, relative encoding, `resultId`, server-side dynamic
  registration) but we NEVER REQUEST them (no static capability, no accept
  of unregistered pushes for painting — decoded and kept as data only).
  tree-sitter stays the paint master; a blend option is a future car.
- **Position units:** declare `positionEncoding:"utf-16"`, honor the
  server (clangd → `utf-8`); the utf-8/utf-32 column converter lives in
  `src/lsp/`; spec default when absent = utf-16. Round-trip tests on
  Cyrillic/emoji/surrogates per encoding against fake servers; live clangd
  is a manual probe only (CI has no clangd).
- **Lifecycle:** lazy start on first `didOpen` per language; one client per
  server spec (multi-document, VS Code shape); crash → auto-restart ONCE
  with backoff, then FAILED + `restartServer()` door; after re-READY a
  **re-didOpen self-heal** re-syncs every document; per-server PROTOCOL and
  STDERR logs stay separate channels.
- **Syncer contract:** deltas batch into ONE `didChange` `contentChanges`
  array (spec = sequential application, no coalescing by design); 400 ms
  debounce + a typing cap; version increments per flush; FULL fallback
  (range-less didChange) on any desync detector and after server-primed
  edits — the syncer suppresses the queue during its own WorkspaceEdit
  application, then sends one full-text sync (iide's
  `suppress_lsp_echo`+`force_full_sync` pair, living on the syncer side so
  the view stays dumb); `didOpen/didSave/didClose`, `willSaveWaitUntil` when
  the server declares it.
- **Feature doors v1:** publishDiagnostics (push), completion (+resolve),
  hover, definition, references, codeAction + edit application (all THREE
  WorkspaceEdit shapes incl. the clangd `command.arguments[0]` form; edits
  applied DESCENDING inside ONE undo group), formatting, rename (single-file
  applies, multi-file hands the structure to glue). M8b: signatureHelp,
  inlay hints, foldingRange (the M13 fold API takes an LSP provider), pull
  diagnostics (enabled by the registration registry). Not now:
  didChangeWatchedFiles, willRename/didRename.
- **Config:** built-in server matrix with initialize templates + the
  `${WORKSPACE_ROOT}` macro, deep-merged `.qmn/lsp.json` (objects recurse,
  arrays replace whole) loaded BEFORE anything starts; `setWorkspaceRoot()`
  is an app decision.
- **Hover/completion popups:** view-INTERNAL popup widgets (the M6 `FindBar`
  precedent) fed through record-struct doors (`showCompletionList`,
  `showHover(range, plainText)`, hide + auto-hide on key/mouse); anchors use
  the EXISTING `xForCol` machinery — no new geometry primitives; plain-text
  content, no markdown renderer. All triggering is glue-side (`cursorMoved`/
  `editApplied`).
- **Fake servers (the CI gate):** `tests/fakeserver/` — a C++ LSP server
  spawned via QProcess; recorded-transcript replay PLUS a smart mode with a
  true server-side text model that rebuilds from our `contentChanges` and
  answers VERIFY per flush — deltas are validated before the wire. The
  harness copies the EXACT initialize templates (iide lesson: a harness that
  diverges from the template lies). Live clangd = `tools/probe_clangd.sh`,
  not a gate — but a CLOSE-CAR RITUAL (decided 2026-11-18): the probe must
  run green against the dev machine's clangd before M8 closes, result
  recorded in the CHANGELOG entry (manual close-car gate, never a CI gate —
  clangd versions drift and CI has no clangd). ctest grows test 5 `lsp` (AMENDED 2026-11-17:
  `tests/tst_lsp.cpp`, STARTS at machine 1 guiless with the protocol
  framing/RpcClient tests and grows machine by machine — no further ctest
  entries inside M8; the fakeserver lands at machine 2 into the same
  binary. AMENDED AGAIN 2026-11-19 by machine 4: the hub slots drive a real
  `CodeEditor`, so that ONE binary is now widget-carrying — `QTEST_MAIN` +
  `QT_QPA_PLATFORM=offscreen`.)

### The glue shelf + ProjectSession (post-M8 train, DECIDED 2026-11-21; design record)

The user-decided shape: (1) glue becomes a REAL second shelf — an exported
`qmn::glue` with its own semver; (2) ProjectSession's scope is DOCUMENT
SESSION + hub (uri ↔ editor ↔ syncer ↔ language, language resolution, spec
resolution) — NO disk I/O, NO file watching, NO workspace folders; (3) the
shelf is BINDED into the wheel too (accepted cost: `RpcClient::Reply` and
`QJsonObject` cross into Python, and the three-copies widen for the first
time beyond the view).

**G1 — the promotion surgery (no new API).** `src/app/glue/` moves to
`src/glue/` (the layer dir the M8 plan reserved); the target name stays
`qmn_glue`. It becomes a real export on its OWN export set: a second
`install(EXPORT qmnGlueTargets NAMESPACE qmn::)` +
`cmake/qmnGlueConfig.cmake.in` (`find_dependency(qmn)` BEFORE
`include(qmnGlueTargets)` — the config guarantees load order, which is what
satisfies CMake's cross-export-set link warning). Own semver MECHANICS: a
third version literal `set(QMN_GLUE_VERSION …)` in `src/glue/CMakeLists.txt`
(NO nested `project()` — it would reset `PROJECT_VERSION` and poison the
`QMN_PACKAGE_VERSION` define, whose contract is the PACKAGE version: the
hub's `initialize.clientInfo.version` must not start reporting the shelf
version). `write_basic_package_version_file(COMPATIBILITY
SameMajorVersion)` for the shelf; the shelf version starts at 1.0.0 (the
hub is NEW as public surface, though internal since M8). qmn's own
`qmnConfig.cmake` does NOT load glue — separate find, separate decision.
The layering clause INVERTS: `src/glue/` is a real layer (client of
core+view+protocol+lsp, QtCore/Widgets; never any app/demo type), and the
old M8 amendment ("`src/app/glue/` is the ONE app target allowed to know
lsp/protocol") becomes "app targets link the `qmn_glue` target; no glue
type ever appears in an app-defined header other than the forward-decls
already there". AGENTS.md gets the rewritten clause + the third-literal
rule. Includes `app/glue/LspHub.hpp` → `glue/LspHub.hpp` (hub .cpp,
MainWindow, tst_lsp); `examples/consumer` grows a glue consumer TU
(doors compile, NOTHING spawns — clangd is not a CI guarantee).

**G2 — `ProjectSession` (a glue QObject).** The registry of open documents
(uri → editor + languageId) that today lives three times over (MainWindow
tabs, spike's map, every consumer's own). The built-in suffix table mirrors
the spike/demo `languageForSuffix` copies (`.h` resolves to cpp — this
widget's home is C++/Qt; spike KEEPS its copy, it is a bench harness and
stays qmn_view-only); `setLanguageOverride(suffix, id)` + a NEW optional
top-level `"languages": {suffix: id}` key in `.qmn/lsp.json` (the hub
ignores it; the session reads it and hands `servers` to
`LspHub::loadConfigFromJson`). `openDocument(editor, uri, languageOverride)`
RESOLVES the language, calls `editor->setLanguage`, registers, and (hub
attached) calls `LspHub::openDocument` for the specs that claim the id —
one call owns the whole open. The session NEVER OWNS editors (observes
`destroyed()`, the hub's auto-unregister precedent) and never shows UI.
`closeDocument`/`openUris`/`languageForUri` complete the surface. New ctest
entry `glue` (offscreen, drives REAL `CodeEditor`s; no server spawn — a
spec-less hub's `openDocument` false is the honest no-op pin).
MainWindow's tab-open path rewires to the session (tabs stay a demo
presentation detail).

**G3 — the shelf at the wheel boundary (bindings).** `_qmn.abi3.so` absorbs
glue/lsp/protocol statically (the view/core precedent — no runtime .so
proliferation; QtNetwork comes from the PySide6-bundled Qt, in Essentials).
Bound: `LspHub` (+`ServerSpec` record), `ProjectSession`, and the minimum
protocol payload the feature callbacks need (`RpcClient::Reply`) — the
FIRST typesystem/CMake/codegen-CLI edit beyond the view types, rejected-log
audit mandatory. The `TransportFactory` std::function seam stays C++-only
(the `PerfStats` precedent: raw seam, honest absence). (AMENDED 2026-11-21
by the G3 design pass below: the callbacks never cross, so neither does
their payload — `RpcClient::Reply` stays unbound after all.)

**Ordering (user, 2026-11-21): G1+G2 NOW; this PRECEDES car 4 (DAP)** — the
DAP glue (breakpoint/frame feeds onto the decoration API) lands ON this
shelf, so the shelf must exist first. G3 follows once the C++ surface is
settled.

**BUILT 2026-11-21 (G1+G2 shipped together, host ctest 6/6, container +
both consumer smokes green; the shelf opens at 1.0.0, the package version
UNtouched — post-1.8.0 sliver pattern).** G1 shipped as recorded, plus one
decision the record didn't state: the hub's namespace moved `qmn::app` ->
`qmn::glue` (it was never public before, so this is not a break; app code
and tst_lsp follow). The consumer smoke grew a SECOND TU
(`examples/consumer/glue_smoke.cpp`, its own `find_package(qmnGlue)`) and
CI runs both smokes — it pins the cross-export-set load order FOR REAL
(`qmnGlueConfig` find_dependency(qmn) before qmnGlueTargets: the generated
`INTERFACE_LINK_LIBRARIES "qmn::view;qmn::lsp"` resolves cleanly, zero
CMake warnings). G2 shipped with the recorded scope plus the surfaces the
record only implied: the full session doors are attachHub/hub,
setWorkspaceRoot/workspaceRoot (FORWARD to the attached hub: one root, both
sides), loadConfig/loadConfigFromJson, languageForSuffix/setLanguageOverride
(case- and dot-insensitive, an EMPTY id REMOVES a mapping — configs may
unmap a built-in), openDocument/closeDocument/closeUri, openCount/openUris
(insertion order)/languageForUri/editorForUri/uriForEditor (linear: a
session holds tens of documents), documentOpened/documentClosed (the seam a
tab strip rides), and `setPopupsOnOpen` (default ON: the M8 popup-trigger
pair now arms INSIDE the session on a hub-accepted open — the demo's
explicit setPopupTriggers call is gone). Decisions born in the build: (a)
ONE document per uri — a different editor claiming a registered uri is the
honest FALSE (the LSP didOpen-twice rule), the same editor+uri is an
idempotent true; the demo's duplicate-path tab keeps its grammar via an
explicit suffix-table fallback; (b) the session NEVER fights the app: an
unresolved suffix never touches the editor's language (the user's own
setLanguage stays honored); (c) attach-after-open does NOT retro-open
documents (no lazy spawn behind anyone's back) but DOES forward the root
and REPLAY the last config body read, so the demo's --lsp-after-first-open
path still gets its servers — one config file, one reader (the session),
the hub's own loadConfig stays for hub-only users; (d) the demo's session
is ALWAYS on, --lsp only attaches/detaches a hub, and MainWindow.cpp's
local languageForSuffix copy is GONE (the spike keeps its own, bench-only).
The 6th ctest entry `glue` (offscreen, REAL editors, zero spawn: the
attached-hub slots open only languages NO built-in claims — the claimed
path stays tst_lsp's fakeserver turf).

**G3 design pass (DECIDED 2026-11-21, BUILT SAME DAY; the first three-copies edit
beyond the view).** Read against the REAL shelf surface, not the outline:

*The drop list — decided by the existing clause, not newly.* `LspHub`'s
public half is studded with the machinery AGENTS already declares unbound
by design ("the `PerfStats` and the SlotEdit/UndoMark/**std::function**
machinery"): `setTransportFactory`, and all EIGHT feature doors
(`requestHover/Definition/References/Completion/CodeActions/Formatting/
Rename` + `resolveCompletionItem` — their `FeatureHandler` arg), plus the
three unbound-type returners `syncerFor`/`clientForUri`/`clientForSpec`
(binding `LspClient`/`DocumentSyncer` would recursively drag the protocol
closure into the wheel for no Python use), plus all FOUR `apply*` doors —
they die on the defaulted `LspClient* servingClient = nullptr` tail even
though every other parameter is plain `QJsonValue`/`CodeEditor*` (the
`perfStats()` precedent: an unknown type ANYWHERE in the signature drops
the function silently into `mjb_rejected_functions.log`). The amendment to
the outline: with the callbacks never crossing, `RpcClient::Reply` has NO
door left to travel in — it stays unbound; the payload follows if/when the
callbacks cross. What Python LOSES: app-driven feature calls (hover on
demand, the rename flow, formatting, codeAction picking, applying a
reply-held WorkspaceEdit). What Python KEEPS — the entire AUTOMATIC half,
which is the bulk of the UX: config fold (session + hub), lazy server
start, didOpen/didChange/didSave incl. the `willSaveWaitUntil` detour,
pushed diagnostics as decorations, the M8 popup triggers (the session
ARMS them on hub-accepted opens by default), completion accept -> the
hub-side insertion, and server-primed `workspace/applyEdit` (answered
all-or-nothing hub-side; `applyEditRefused` reports). No live demand asks
for more, qtmonaco parity never did (`set_lsp_header` stays an honest
`AttributeError`), and the named extension path stays cheap: signal-relay
feature doors added to the SHELF (additive, shelf semver minor 1.1.0;
`Reply` is a plain 5-field record and becomes a `value-type` the moment a
door carries it) — DEFERRED, not refused. The `showMessageRequest` relay
signal crosses, its ANSWER route (`clientForSpec()->respond...`) does not:
the LspClient default answers for Python apps; documented, not bridged.

*Bound set:* `qmn::glue::ProjectSession` ENTIRELY (every G2 door already
speaks QString/QStringList/int/bool + `CodeEditor*` + `LspHub*` + the
`QJsonObject` body door; PUBLIC ctor — the app builds sessions),
`qmn::glue::LspHub` minus the drop list (root pair, `loadConfig`/
`loadConfigFromJson`, `setServerSpec`/`serverSpec`->`QJsonObject`,
`specNameForLanguage`, the open/close/save triple, `restartServer`, the
debounce pair, `setPopupTriggers`/`popupTriggersEnabled`, ALL seven
signals — QString/int/QStringList payloads plus `serverShowMessageRequest`'s
two `QJsonValue`s), and the nested `LspHub::ServerSpec` `value-type`
(fields name/program/args/languages + the `initializeTemplate`
`QJsonObject`). Lifetime: both classes are Python-built and Python-owned;
the session->hub pointer is raw NON-owning with the destroyed() hook, so a
GC'd hub leaves `session.hub()` reading nullptr — GC order is safe by the
G2 design, documented for the shim docstring.

*The JSON pin (first time anything crosses the wheel):* `QJsonObject`/
`QJsonValue` as DIRECT params have never been exercised here (the view
surface is QString-pure; QVariant-based APIs convert dicts, direct wrapper
params may NOT). PINNED AT THE BUILD (2026-11-21) — the reality is stranger
than EITHER planned branch: PySide6 6.12's own typesystem declares
`QJsonObject` a **PRIMITIVE type** (typesystem_core_common.xml), so there is
NO `QJsonObject` Python class to import AT ALL (QJsonArray/QJsonValue/
QJsonDocument are classes; QJsonObject is not). The Python **dict IS the
JSON object**: the generated doors convert dict↔dict DEEPLY — both
directions, params AND struct members (`loadConfigFromJson({...}) is True`,
`serverSpec()` returns a plain dict, `ServerSpec.initializeTemplate` accepts
one). Neither the planned shim fallback NOR the assumed `fromVariant` bridge
is needed (the latter has no class to hang off). NO string-body C++ door was
added — the ±H-offset lesson of m7 stands (wire-shaped taxes on doors for
binding convenience never pay), and it turned out nothing was even missing.
The smoke pins ARE the record; `QJsonValue` stays a bound class (the signal
params), so BOTH shapes cross now.

*Three-copies + pipeline (both AGENTS drift traps bit HERE, all three
edits + the codegen audit are MANDATORY):* (1) typesystem: a second
`<namespace-type name="glue">` sibling under `qmn` (Shiboken 6.12 still
forbids '::' in name attributes; the nested mirror shape is the view
precedent); (2) `bindings/CMakeLists.txt`: `HEADERS` += the two glue
headers, `_generated` += the PREDICTED TU names — `qmn_glue_wrapper.cpp`,
`qmn_glue_lsphub_wrapper.cpp`, `qmn_glue_lsphub_serverspec_wrapper.cpp`,
`qmn_glue_projectsession_wrapper.cpp` — VERIFY against the `--codegen`
file list before compiling (1.6.1 drift = "specified but not defined"
configure error; 1.7.0 drift = clean configure, silent no-build, import
explodes on `undefined symbol: init_qmn_...`); `LIBRARY_TARGET` stays
`qmn_view` + `target_link_libraries(_qmn PRIVATE qmn_glue)` (static
absorption: glue+lsp+protocol+core ride INTO the .so, no runtime .so
proliferation); `find_package(Qt6 ... COMPONENTS Network)` + the Network
include dirs join the -I loop (protocol's `TcpTransport` carries a real
QTcpSocket). (3) the hand-reproduced `--codegen` CLI in
`build_in_container.sh`: header list += the same two headers. Rejected-log
audit after codegen: the NEW expected entries are exactly the 16 dropped
doors (1+8+3+4) with unknown-`std::function`/unknown-`qmn::lsp` reasons,
and the VIEW half of the log stays byte-comparable to the baseline (the
QFlags noise) — anything else in the log is the 1.7.0 class of silent
drop. The parser also sees `lsp/LspClient.hpp` transitively (the hub
header includes it for the `Reply` typedef) and a forward-declared
`TextPosition` — both merge against the already-parsed view headers;
codegen pins it. PINNED AT THE 2026-11-21 RUN: the codegen file list matched
the four predicted TU names EXACTLY (module init symbols
`init_qmn_glue_LspHub`/`_LspHub_ServerSpec`/`_ProjectSession`); the rejected
log held exactly the 16 doors beyond the usual Qt/`tr`/private-helper noise
(and the bound half never appeared in it); and the signals ride
`PySide::Signal::registerSignals` — the meta-object route, so all SEVEN hub
relays and both session seams cross with NO per-signal generated code.

*Wheel/runtime plumbing:* auditwheel excludes += `libQt6Network.so.6` in
BOTH places (the sh list + pyproject `repair_command` — AGENTS sync rule);
the shim imports `PySide6.QtNetwork` BEFORE `_qmn` (QtWidgets does NOT
load QtNetwork, and the one-Qt-at-runtime rule means the DT_NEEDED
soname must resolve against the preloaded PySide6-bundled copy);
`__all__` += `LspHub`, `ProjectSession` (flat attrs over the
`_ext.qmn.glue.*` namespace shims, the view precedent; `ServerSpec` rides
nested on `LspHub`); `qmn.Monaco` stays UNtouched — the shelf is beyond
parity and the parity file gains NO glue checks. The wheel smoke checks
(move into `_smoke_checks.py`, both smoke scripts ride them): import the
pair, build session+hub, attach, `specNameForLanguage("cpp") == clangd`
(the built-in pin), the SESSION-side `openDocument` TRUE for an
unclaimed language with the hub's honest false BEHIND it — visible as
triggers staying DISARMED (`popupTriggersEnabled` False; pinning the hub
door's own false needs no server to exist — the container has no clangd,
the same zero-spawn discipline as ctest), the uri/registry round-trip doors,
and the maps-assertion EXTENDS to libQt6Network (single copy). The shelf
version becomes REAL: the wheel starts carrying `qmn::glue 1.0.0` (its
own semver now has users), while the hub's `initialize.clientInfo.version`
keeps riding the PACKAGE version — the third-literal contract survives
the wheel. Host builds are unaffected (bindings stay `QMN_BUILD_PYTHON=ON`
container-only; the CI `wheel` job runs the grown `--wheel` pipeline).
BUILT 2026-11-21, all green in one pass: the `--codegen` audit above, the
build-tree smoke, and the full `--wheel` pipeline — auditwheel-repaired
`manylinux_2_34` wheel (the QtNetwork exclusion live in BOTH lists), smoke
+ qtmonaco parity run against the INSTALLED wheel with the repo off
`sys.path`, single QtCore AND single QtNetwork in the maps pins. The JSON
crossing pinned as the dict/primitive-type reality (amended paragraph
above); `Monaco` and the parity file untouched, exactly as decided.

### DAP features (car 4)

Same RpcClient/transports, DAP envelope only. The widget half is ALREADY
DONE (D3: breakpoint glyphs, current-line, `setInlayHints` named for DAP) —
inventory confirms zero view work; verified-breakpoints surface as a
decoration restyle through the existing doors (iide ignored
`body.breakpoints` — we don't). Fake DAP adapter in the same harness style.

**Car 4 (DAP) design pass (DECIDED 2026-11-21, building).** The stub above
survives whole — this pass expands it into machines and records the
decisions the machines force. Four machines, the lsp-binary pattern
throughout: ctest grows the 7th entry `dap` (`tests/tst_dap.cpp`,
offscreen) and GROWS machine by machine; `tests/dapfake/` is a support
binary (NOT an entry) with argv modes + the exit-code oracle + stderr
markers judging its own transcript (the fakeserver style, verbatim). The
base protocol is IDENTICAL (Content-Length framing) — JsonFraming and both
transports ride unchanged.

**D1 — the envelope seam (src/protocol, surgery not API).** Everything in
RpcClient except the WIRE SHAPE is envelope-agnostic: id/seq allocation,
pending map, exactly-once fulfilment, per-door budgets, the cancel-then-
ignore-late rule, the two-phase stop, the gone-latch. The wire shape is
NOT, and RpcClient.cpp hardcodes the LSP one today — the stub's "same
RpcClient" always meant this seam, and iide's self-flagged "Lsp/Dap RPC
duplication" is exactly what D1 kills (one mechanism, two codecs). New
`protocol/EnvelopeCodec.hpp`: a pure-virtual interface on QtCore types
owning — outbound request/response/error builders, notification-vs-event
normalization (DAP `type:"event"` = the notification shape: method := the
`event` name, params := the `body`; the unknown-notification rule carries
across unchanged), the response match key (`id` vs `request_seq`), the
success/error read (`error.code` vs `success:false` + the optional
positive `error.id` table), the cancel shape (`$/cancelRequest`
notification vs the `cancel` REQUEST whose own reply lands on the
unmatched-response ignore path), the mechanical UNREGISTERED-answer
(-32601 vs `success:false` "Unknown request: X" — "always answer, never
lie" rides the codec), and the stop-barrier vocabulary (`shutdown` +
`exit` vs `disconnect {restart:false}` and NO exit message; the kill
escalation stays the Transport's). Id allocation stays RpcClient-owned
(DAP seqs are per-direction and monotonic — the same counter fits;
inbound request ids are adapter seqs, `canonicalId` already handles
ints). `JsonRpcCodec` = the extracted current logic, the ctor-default:
the old ctor keeps working, so the machine tripwire is that the ENTIRE
existing tst_lsp binary lands GREEN with ZERO slot edits (byte-identical
LSP traffic); the new slots (codec round-trips, DAP envelope decode,
malformed still firing per codec, local-vs-wire code banding) grow
`tst_dap` — guiless until a machine needs a widget. Reply.code banding
pinned honest: local `kErr*` are envelope-independent; wire codes are
codec-owned (JSON-RPC negatives vs DAP's positive `error.id`s, 0 when the
adapter omits it) — never conflated (the file header's iide anti-pattern
rule, extended to the second envelope).

**D1 BUILT 2026-11-21**: host ctest 7/7 — the tripwire held exactly as
designed (the pre-existing tst_lsp binary + the fakeserver oracles passed
with ZERO slot edits; only RpcClient.hpp's include chain forced a recompile),
and the new `dap` entry landed as the 7th ctest test with 15 D1 slots green.
Two seam details the build settled (additive, consumer-invisible): an EMPTY
object from `buildNotification`/`buildInvalidIdAnswer`/`buildUnregisteredAnswer`
means "this envelope answers nothing here" and RpcClient writes NOTHING (the
DAP-shaped leniency; JsonRpcCodec never builds an empty one, so LSP bytes
unchanged), and `openIncoming_` became a map id→FULL REQUEST object (DAP
responses echo `command` + the inbound seq, not just the id — JSON-RPC reads
its id back out of the same object, byte-identical). The test-local
`TestDapCodec` in tst_dap.cpp is the blueprint machine D2 promotes into
src/dap as the production `DapCodec`. D2-era correction (decided with the
real handshake, and the reason D1's record said what it said): DAP's
outbound one-way EXISTS — it is the `initialized` EVENT — so
`buildNotification` gained a `qint64 seq` param right at the seam's
landing; RpcClient allocates it from its own counter ONLY when
`responsesCarrySeq()` (JsonRpcCodec ignores it, LSP notify bytes stay
unchanged), and the empty-answer skip rule stands as written — the
test-local codec deliberately keeps its empty one-way as the skip pin.

**D2 — `src/dap/`: `DapCodec` + `DapClient` (new `qmn_dap` static, the
`qmn::dap` export rides `qmnTargets`, the lsp CMake pattern verbatim).**
The layer rule holds literally: `src/dap/` knows ONLY `src/protocol/`.
Handshake: transport up → `initialize` request (args `{adapterID,
clientID, clientName, clientOS, locale, linesStartAt1, columnsStartAt1}`
— the declared 1-based pair IS the spec default, so every
wire↔model conversion lives at the glue boundary, −1 in / +1 out; the
design pass also sketched a `clientCapabilities:{}` member, but the
build settled on NOT sending the member at all (honest-absence style:
we declare no reverse-request capabilities; their relays answer
honestly anyway) — every key the CALLER passes outranks the default)
→ READY means adapter-alive-but-UNconfigured; the `initialized`
EVENT opens the configuration gate and spec ordering is ENFORCED:
configuration commands early are refused locally (id 0 + reason, the
hub featureGate precedent). Then `launch`/`attach` (app-carried args;
10 s budget like initialize — the adapter may build) — the standard
order, the deprecated launch-inside-initialize shape is not spoken. The
initialize response's `body` is stored as the CAPABILITY BAG; a
`capabilities` event re-stores it; capability-gated doors
(`supportsTerminateRequest`, `supportsEvaluateForHovers`,
`supportsConfigurationDoneRequest`) refuse locally with the reason.
Request doors = the raw `request(command, arguments, handler, timeout)`
(the LspClient precedent: the client owns the SESSION, the hub composes
commands); event/answer routes = SIGNALS from day one (the G3 lesson —
meta-object crossings only): `ready()`, `adapterFailed(reason)`,
`dapEvent(name, body)` — ONE generic event signal (stopped/continued/
output/breakpoint/loadedSource/terminated/processExited/capabilities all
ride it; per-event signals would scale binding cost with the spec) —
plus the reverse-request RELAYS: the design pass planned a named pair
(`terminalRequest(id, params)`, `startDebuggingRequest(id, params)`),
but the build settled on ONE generic `dapRequest(request)` signal —
same binding-cost logic as the event signal, and the answerer needs the
request's OWN seq to key its answer, which the full request object
carries (a bare (id, params) pair would strand the pairing key); the
client answers an unanswered relay HONESTLY FAILED (`success:false`,
"not handled: X", error.id 0 — the unregistered-error shape, inventing
no code) the moment the relay returns — the showMessageRequest-wins
order, an app that answers DURING the signal wins (first-answer-wins,
RpcClient refuses the second). A reverse request that arrives UNDECLARED is a wire bug on
the adapter's side but lands on the same lenient path (the tolerant-
inbound precedent). LIFECYCLE DIVERGENCE (decided): debug adapters get NO
auto-restart — an LSP server is a stateless reader whose re-spawn
replays didOpen for free, but respawning an adapter mid-session RE-RUNS
the debuggee and its side effects; death lands FAILED and the only way
back is a fresh startDebugging (a new SESSION, never a resurrection).
dapfake lands with this machine (the machine-2 precedent): C++
`tests/dapfake/` spawned via ProcessTransport by a TestHarness factory;
modes carry the machine tests (lifecycle, breakpoints-verify-move,
steps, reverse-requests, dying).

**D2 BUILT 2026-11-21**: ctest 7/7 (the `dap` entry GREW to 25 slots = 15
D1 + 10 D2, all green; `qmn_dap` STATIC + `qmn::dap` export rode
`qmnTargets` on the lsp CMake pattern, and the packaging smoke re-ran
with the two new headers under `include/qmn/dap/` + `examples/consumer`
configuring and building clean). The layer rule holds literally:
`src/dap/` includes ONLY `src/protocol/`. What the build settled:

- The machine FORCED five new protocol-seam doors (all additive, all
  JSON-RPC-inert — LSP traffic stays byte-identical, the whole pre-
  existing tst_lsp binary again passed with ZERO slot edits):
  `setAnyNotificationHandler` (the event relay) and `setAnyRequestHandler`
  (the reverse-request relay — the handler MUST answer, RpcClient then
  refuses second answers); a static ANSWER SHELF
  `registerMethod`/`registerMethodFailure`/`unregisterMethod` consulted
  BEFORE anyRequest_/the mechanical unregistered answer (dapfake's
  progressStart leg PROVES the shelf outranks the relay: `{}` answered
  without ever reaching `dapRequest`); `setOnCancelRequested` — an
  inbound-cancel HOOK firing from BOTH the Notification and the Request
  dispatch paths (DAP cancels as a request AND as the `$/cancelRequest`
  notification; the Request path registers `openIncoming_` first so the
  hook can answer with its own seq); `cancelPending(id, code, message)`
  fulfilling a LOCAL pending request with NO wire write; and the codec
  gained `cancelCommand()` (JsonRpcCodec keeps `$/cancelRequest`,
  DapCodec says `cancel`) + `cancelTargetId(message)` (absent target →
  0 → honest "cannot be cancelled" answer). One new LOCAL failure code
  `RpcClient::kErrCancelledByPeer = -33104` — deliberately NOT the LSP
  wire's -32802 and never a fabricated wire error.
- `DapCodec` = the promoted TestDapCodec blueprint plus the spec-shape
  upgrades: UNDEFINED args/body members are OMITTED (not sent as null —
  the shape real adapters emit), an error `data` that IS AN OBJECT
  MERGES into the error table (DAP has no nested `data` member; a
  non-object data has no legal spelling and is dropped), cancel is a
  REQUEST carrying `arguments.requestId`, `shutdownParams()` =
  `{restart:false}` with NO exit frame (`hasExitNotification()` false —
  the stop barrier skips that leg), and `classify` normalizes `event`→
  Notification and demands the seq (a DAP message without seq is not an
  envelope).
- `DapClient` = the LspClient lifecycle MIRROR (NotStarted/Starting/
  Ready/Stopping/Stopped/Failed, manual `restartServer()` no-op from
  Starting/Ready/Stopping): the pinned handshake initialize (10 s
  `kInitializeTimeoutMs`, NOT the feature default) → success → `initialized`
  EVENT → Ready; capabilities = the initialize RESULT whole object, a
  `capabilities` EVENT RE-STORES (not merges) it while still riding the
  `dapEvent` relay; NO auto-restart is pinned-by-oracle three ways
  (initfail, deaf-timeout, dead-mid-session all land Failed with
  `spawnCount == 1`, and restartServer() then starts a FRESH session —
  ready() fires again, dapfake exits 0 twice on the clean path);
  inbound `cancel` fulfils the local pending EXACTLY ONCE with
  kErrCancelledByPeer, answers `success:true`, and the adapter's LATE
  answer to the cancelled request is swallowed by the pending map;
  before Ready every feature door answers EXACTLY ONCE with local
  kErrNotRunning and the transport factory is NEVER touched.
- Recorded deviation: the design sentence's "configuration commands
  early are refused locally (the hub featureGate precedent)" did NOT
  land in DapClient — the client's only gate is Ready-vs-not; the
  configurationDone ORDER is D3's hub job (explicit `configurationDone()`
  decided for the hub, no auto-fire). The named relay pair's death into
  ONE `dapRequest(request)` signal is marked in the design text above.
- dapfake for D2: modes `basic` / `initfail` / `dead` / `deaf` /
  `events` / `reverse` / `cancelreq`, exit code = the far-side oracle
  (handshake order, the initialized-event presence, client-seq
  monotonicity, every ANSWER SHAPE it validates itself; exit 2 on any
  lie, watchdog exit 3), stderr-vs-stdout channel split pinned from
  both sides. The design's `breakpoints-verify-move` and `steps` modes
  stay DEFERRED to D3 (dapfake grows with the hub machine — the stub's
  list survives whole).

**D3 — `DapHub` ON THE GLUE SHELF (src/glue; additive growth,
`QMN_GLUE_VERSION` STAYS 1.0.0).** Named for the protocol like its
sibling (the shelf = LspHub + ProjectSession + DapHub); `qmn_glue` links
`qmn_dap` too. The G2 registry earns its keep: `attachProject
(ProjectSession*)` resolves every DAP `source` (its `path`, or
sourceReference → path through the hub's own store) against the session's
uri map (exact, then bare-path normalization both sides, the
languageForUri precedent); a frame in a source NO session editor covers →
`sourceUnresolved(source, frame)` RELAY — the hub NEVER reads disk (the
G2 no-disk-I/O rule; the app opens an editor and `openDocument(editor,
uri)` registers it, destroyed() auto-unregisters per the hub precedent).
Breakpoints: the APP owns the truth (a breakpoint UI is app scope); the
door `setBreakpoints(editor, lines)` stores, sends DAP `setBreakpoints`
({source,path}, `[{line: l+1}]`) and re-feeds decorations from
`body.breakpoints` — **verified lines ride
`CodeEditor::setBreakpointLines` (a dot says executable) and unverified
ones become Warning `Diagnostic` decorations** (message from the reply's
`message`/`instruction`, `source = "dap"`) — the stub's decoration-
restyle clause given its shape, and the iide "ignored body.breakpoints"
anti-pattern dies here; the VERIFIED LINE MAY MOVE (desired 5 answers 7)
so the dot lands on the ACTUAL line and the desired→actual map rides the
store. Breakpoints are line-anchored (no anchor layer exists in the
model), so an edit of a bound document RESENDS setBreakpoints with the
syncer-shaped `kBreakpointResendMs = 400` debounce — line-number honesty,
recorded. `breakpoint` events update the verified store and refeed
through the same doors. The stopped feed: `stopped` → v1 SINGLE-THREAD
(threadId = the last stopped one; a threads UI is a recorded deferred
sliver) → `stackTrace` → top frame → `setSelection(frame, frame)` (caret
jump; line−1, column−1 clamped — recorded limitation: DAP columns are
adapter-unit-dependent, we declare+assume UTF-16 units, ASCII-line
tripwire pins hold the boundary) + a `setHighlightedLines(line,line)`
band, cleared on `continued`. Value hints: `variables` of the first top-
frame scope (top level only, `kMaxValueHints = 20` cap), matched as WORDS
on the stopped line, `= value` painted AT (line, word-end col) via
`setInlayHints` — the M5 door finally carries the DAP meaning its name
was minted with. No text sync at all for DAP: adapters see line numbers,
never bytes. `configurationDone()` is an EXPLICIT hub door (the app says
setup ended; gated + skipped per capability). `disconnect()` rides the
codec-shaped stop barrier; `terminate()` is capability-gated; adapter
death clears every feed and relays. The hub dtor pumps the bounded
kStopBarrierMs barrier (the M8 machine-4 lesson, paid twice). Config: NO
built-in adapter matrix, NO `.qmn/dap.json` (decided: an adapter is not a
language server — one session at a time, program/args/launchArgs carried
by `startDebugging(...)`; a dap config shelf is scope creep until a real
consumer shows up). The `setTransportFactory` seam mirrors LspHub's
(C++-only, honest absence).

**D3 BUILT 2026-11-21**: ctest 7/7 (the `dap` entry GREW to 31 slots =
25 D1/D2 + 6 hub slots; the binary FLIPPED `QTEST_GUILESS_MAIN` →
`QTEST_MAIN`, exactly as the D1 header-comment prediction and tst_lsp's
machine-4 precedent said, and `tst_dap` now links `qmn_glue`). What the
build settled:

- The shelf's THIRD member is `src/glue/DapHub.{hpp,cpp}`;
  `qmn_glue` PUBLIC-links `qmn_dap` (the header's `client()` door names
  `qmn::dap::DapClient*`; that door stays C++-only, and the whole hub is
  shiboken-shaped per the D4 record, `QMN_GLUE_VERSION` stayed 1.0.0).
- Two PLAN names RENAMED at the door: `disconnect()` →
  **`stopDebugging()`** (`disconnect` would shadow the QObject statics on
  a QObject subclass — a hazard for every consumer, not a cosmetic
  choice), and `terminate()` → **`terminateDebugging()`**; the design's
  "gated + skipped per capability" became: the door answers the honest
  FALSE when `supportsTerminateRequest` is absent/false AND still rides
  the plain barrier (a terminate that silently did nothing would be the
  worse lie); `configurationDone()` skips ONLY when
  `supportsConfigurationDoneRequest` is EXPLICITLY false (absence =
  send, the DAP spec's own default).
- The caret leg uses **`CodeEditor::setPosition(TextPosition)`** — the
  design said `setSelection(frame, frame)`, but `setSelection` is a
  PRIVATE editor member (recon error); `setPosition` is the public caret
  door and it keeps the ZERO-new-view-doors rule literal. The band,
  dots, diags and hints ride the M5 doors unchanged.
- One machine-caught bug worth its scar: the DAP `StackFrame` identity
  field is **`id`**, not `frameId` (the REQUEST argument is the one
  spelled frameId) — reading "frameId" off the frame would have silently
  killed the value-hint leg.
- `startDebugging(program, args, launchArgs, adapterId="dap")`: ONE
  session at a time (any live state → honest false); launchArgs
  auto-fills `request:"launch"` + `noDebug:false` only if absent; the
  ready() leg sends `launch` FIRST, then re-pushes stored breakpoints,
  then fires `sessionStarted` — so store-BEFORE-start is a legal order.
  `adapterCapabilities()` is a PROXY to the client (no mirrored bag, no
  re-store drift); `terminated` clears every feed + relays
  `sessionEnded("terminated")` but leaves the CLIENT Ready (v1 split:
  the app decides stop-vs-relaunch); adapter death merges into
  `sessionEnded` and `clearAllFeeds` EMPTIES the feed — it does NOT
  repaint dots as warnings (a dead session gets to say nothing; the
  DESIRED breakpoint truth survives for the next session's re-push).
  Two generation guards: `sessionGen_` (every in-flight reply drops on
  start/adapter-gone) and `stopGen_` (stackTrace→scopes→variables chains
  drop on stopped/continued/death — the chains are three legs deep and
  the old tests never had chains).
- `dapfake` GREW the two planned modes: **`breakpoints`** (explicit
  `supportsConfigurationDoneRequest:false` skip-pin, the launch
  spec-fill audit, the uri→localPath `source.path` equality pin, the
  move pin 9→11, the unverified-with-message pin, the id-keyed
  `breakpoint` EVENT, the pass-2 resend oracle + a disconnect that
  exits 2 if the edit-resend never arrived) and **`steps`** (terminate
  caps pair, the `configurationDone`→`stopped`(threadId 7) leg, the
  stack chain audits, the SECOND-scope POISON reference that exits 2
  far-side so a wrong-scope feed can never print tst-side, the first-
  wins duplicate pin, the BOGUS-source `sourceUnresolved` pin, and a
  disconnect that exits 2 unless `terminate` led). One generic `launch`
  arm was added for the OLD modes: the hub ALWAYS fires launch at Ready,
  so basic/dead/events/reverse/cancelreq now answer it ok (the strict
  audits live only in the two D3 modes).
- Tests ride REAL offscreen editors with VIRTUAL `/dapfake/...` paths
  registered through `ProjectSession::openDocument` — ZERO disk touched
  (the tst_glue precedent), and the near-side spawn/exit oracle moved
  onto the hub's `setTransportFactory` seam (`HubSpawns`, declared
  BEFORE the hub: the dtor pump may still fire a closed() lambda). One
  honest note: dapfake's first-call `breakpoint` event lands in the SAME
  frame batch as the setBreakpoints reply, so the slot pins the MERGED
  post-event truth (dots `{10}`, two Warnings, map `{8→10}`) instead of
  a never-settling intermediate.

**D4 — the demo door + the close ritual.** qmn-demo grows `--dap
<adapter-program> [args…]` — GENERIC by design (this host ships
`lldb-dap` AND gdb 18.1 `-i=dap`, so a real adapter is one flag away);
MainWindow forward-declares `qmn::glue::DapHub` behind a unique_ptr so
tst_demo never sees a `qmn::dap` type (the LspHub shape verbatim). Unlike
the clangd door, dapfake IS CI-built, so the door becomes a REAL
tripwire: one tst_demo slot drives the --dap path against
`$<TARGET_FILE:dapfake>` offscreen — the honest difference from the
`--lsp` door's no-spawn rule, and its reason, recorded. Close-car ritual
(the clangd-probe precedent: manual, never CI): `tools/probe_dap.sh`
compiles a small C++ program and drives the REAL adapter through the hub
(script tries lldb-dap first, gdb -i=dap second): one real breakpoint at
a known line, continue, stopped, a variable value back — result recorded
in the CHANGELOG close entry. The wheel: DAP does NOT cross in car 4 —
deferred G3-style until the shelf's C++ surface settles; but every D3
door is designed SHIBOKEN-SHAPED from day one (signals for answer
routes, QJsonObject bodies = plain dicts per the pinned G3 reality, the
factory seam honestly absent), so the follow-on is a three-copies growth,
not a surgery.

Frozen-surface check: ZERO new view doors — the stub's inventory survives
the design read (`setBreakpointLines`/`setDiagnostics`/`setInlayHints`/
`setHighlightedLines`/`setSelection`/`applyTextEdits` carry every feed);
the protocol surgery is ADDITIVE for consumers (ctor overload + interface
header; the default keeps every LSP byte identical); the layer clauses
hold (dap = protocol-only, never view; the DAP glue sits ON the shelf
where DAP was always told to land); `examples/consumer` grows the
DapHub doors TU (doors compile, NOTHING spawns). Gate 2 closes after this
car — the version close ritual (BOTH package literals at once) is the
close's decision, not this pass's.

**D4 BUILT (2026-11-21) + the two live-adapter amendments it forced.**
The door SHIPPED as designed with one CLI DEVIATION: `--dap
<adapter-program>` + repeatable `--dap-arg <arg>` + `--dap-program
<program-to-debug>` — the designed `--dap <adapter> [args…]` greedy tail
cannot tell adapter args from the launch target, the repeatable flags
keep both honest (recorded deviation; `MainWindow::setDapAdapter(program,
args, launchProgram)` is the programmatic door, OFF by default, hub
auto-starts at the first armed tab, ONE attempt per armed hub). The demo
stores model bps {2,6} BEFORE `startDebugging` (D3's store-before-ready
legality, walked) and every shelf answer route is wired to the STATUS
BAR (Russian strings) — sessionStarted / launchRejected / sessionEnded /
debugStopped / debugContinued / sourceUnresolved. The shelf GREW one
additive door: `launchRejected(message)` relays a Ready-leg launch
refusal (error answer OR the 5 s command timeout) and KEEPS the session
(terminated's recorded split again). tst_demo GREW three slots over the
REAL door — the tripwire spawns `$<TARGET_FILE:dapfake>` (mode
`launchreject` for the refusal slot): the recorded honest EXCEPTION to
the `--lsp` no-spawn rule, dapfake is CI-built (offscreen exit codes
prove nothing — the pgrep sample was the spawn proof during development).

The close-ritual probe (`tools/probe_dap.cpp` + `tools/probe_dap.sh`,
ad-hoc g++ like bench_model, `-no-pie` per the non-PIC archives rule,
never a CI gate) caught REAL spec bugs the fake had blessed — dapfake
had mirrored the WRONG shapes and the tests went tautological:

- Amendment to D2 (the HANDSHAKE DIRECTION): the client-sent
  `initialized` EVENT D2 shipped is OUT of DAP spec — `initialized` is
  the ADAPTER'S event (unlike LSP, where the client-sent one is correct:
  `src/lsp/` untouched). gdb 18.1's python DAP server CRASHES on a
  client-side event frame (`KeyError: 'command'` → "DAP: terminating")
  and no real adapter emits `initialized` early enough to WAIT for
  either (lldb writes it mid-`launch`) — so Ready rides the initialize
  RESPONSE ALONE, the client sends NO event frame (the `event()` door
  stays pinned open but v1 sends nothing through it), and the adapter's
  `initialized` simply rides the generic dapEvent relay. dapfake now
  writes its OWN `initialized` behind every answered initialize and
  EVERY mode exits 2 on a client-side event frame — the crash shape
  pinned as a tripwire so the wrong direction can never creep back;
  the FakePeer handshake slot renumbered (the handshake consumes NO
  client frame any more) and the events-relay slot pins `initialized`
  as the first relayed event.
- Amendment to D3 (the configurationDone ORDER, second live-gdb lesson):
  gating the word on EVERY setup answer DEADLOCKS — the daplog shows
  gdb answers `launch` only AFTER `configurationDone` (its python
  `launch` starts the inferior which waits for the word). The band now
  counts the ANSWERED `setBreakpoints` pushes ONLY (launch deliberately
  OUT), one-shot deferral `cfgDoneWaiting_` settles when the band
  drains. Near-side-only visibility (dapfake's reads cannot see WHICH
  of its answers the hub has processed), so the new FakePeer pin
  `dapConfigurationDoneIsDeferredBehindTheSetupAnswers` scripts the
  answers directly.
- Live wire facts pinned (both adapters green end-to-end, 7 steps each:
  handshake Ready, verified dot at model line 4, stopped shape,
  caret-vs-dot agreement (waitUntil: the stackTrace chain is ASYNC),
  stackTrace→scopes→variables read-back of `answer=41` through REAL
  lldb and REAL gdb, continue reply, terminated→sessionEnded + feeds
  cleared): gdb pre-launch bps answer `verified:false reason:"pending"`
  and UPGRADE the dots via `breakpoint` reason:"changed" verified:true
  EVENTS — D3's id-keyed event machinery already carried it; lldb
  verifies IN the response when bps follow `launch` (bps-before-launch
  proved unreliable: one lldb run never hit the bp); lldb's own
  `initialized` + `capabilities` events arrive late, mid-launch.
`QMN_GLUE_VERSION` stays 1.0.0 (every D4 shelf change is additive); the
PACKAGE close ritual bumps BOTH literals in one commit — car 4 CLOSED.

**Gate 2 CLOSED 2026-11-21** — all four ordered cars (M25 wrap, M10 diff,
M8 LSP, car 4 DAP) plus the glue G-train (G1+G2+G3) shipped; the train
ships as tags `v1.9.0` (the car-4 close) and `v1.9.1` (the hotfix close —
the 1.6.0→1.6.1 precedent, see CHANGELOG). The deferred shelf became
Gate 3's input — the next train was designed the very same day (see
"# GATE 3" below): M8b (signatureHelp, LSP inlay hints,
foldingRange over M13, pull diagnostics), M10b (word-level inline diff,
wrap×diff budgets, original-side wrap), the two verbatim-recorded defects
(the undo-mark drift on type-over-selection, the overview-ruler perf
cliff), DAP-at-the-wheel, a multi-observer core for two editors on one
buffer, and the missing PyPI/Qt-bootstrap half of the cibuildwheel flow.

### Gate 2 at the wheel boundary (rides the owning cars)

Parity tripwire = the qtmonaco `monaco.py` `__main__` block reproduced
door-for-door in `bindings/tests/parity_monaco.py` (its "Gate 2 absent"
asserts INVERT into behavior asserts):
- `open_diffs` → the plain-QString overload of the M10 door (SHIPPED with
  car 2: the shim `Monaco.open_diffs` + the close_diffs/set_text diff-exit
  pair). `uri` params are accepted-and-IGNORED, permanently by design: the
  typesystem removes BOTH CodeDocument ctors (the M10 standalone `()` ctor
  included — Python never builds a document, so there is no Python-side doc
  to URI); `options` dict is accepted, unknown keys ignored,
  `renderSideBySide:false` documented as a divergence (inline mode is out
  of v1). The pointer door `setDiffDocuments(CodeDocument*,...)` stays
  C++-only for the same reason.
- `set/get_lsp_header` — **NOT built, decided 2026-11-19** (this line used to
  plan them as PURE PYTHON: the shim prepending/stripping a header while the
  native model stayed header-free, mirroring qtmonaco's `_value`). The
  reason it was dropped, in one sentence: every native LSP path rests on
  "the server's document IS the editor's document", so a wire-only header is
  a manual ±H shift in caret requests, response ranges, syncer deltas and
  undo — and the all-or-nothing applier + version pins turn an off-by-one
  into silent feature death. The honest `AttributeError` stays; extra server
  context belongs in `initializationOptions`, the workspace configuration,
  or a second document.
- `add_action` — SHIPPED (M8 machine 7) as the view door
  `addContextAction(QString id, QString label)` + `contextActionTriggered(QString
  id)` into the M16 context menu (**renamed from the planned `addAction`,
  which would hide `QWidget::addAction`**); the shim keeps the qtmonaco
  signature and IGNORES the `language` precondition (native language
  scoping does the job) — decided divergence.
- `update_workspace_configuration` — SHIPPED (M8 machine 7) as the view door
  `setStoredWorkspaceConfiguration`
  (compact JSON as `QString`; PySide6 6.12 has NO `QJsonObject` — verified
  in the container) + getter + `workspaceConfigurationChanged()` signal;
  the buffer lives on the view until app-side glue consumes it — qtmonaco's
  buffered-until-init semantics without shipping any LSP client to Python
  (the hub that consumes it is C++ app glue).
  Shiboken fact this rests on: **Python cannot emit a C++ signal**, so every
  parity signal stays Python-declared exactly as the three existing ones.
- Binding routine: two new bound-QObject entries (`CodeDocument`, popup/
  diff record structs) through ALL THREE copies (typesystem / bindings
  CMake / the codegen CLI list) + mandatory `--codegen` rejected-log check
  per door batch (the 1.6.1 drift trap) + auditwheel excludes in their two
  homes.

### Prior art: iide — borrow / anti-pattern

BORROW (their working parts, verified by read): the two-phase stop barrier;
separate protocol/stderr log channels; re-didOpen self-heal after re-READY;
`suppress_lsp_echo`+`force_full_sync` convergence pair; 400 ms debounce +
monotonic version + FULL fallback; descending edit application inside one
undo group; the three WorkspaceEdit shapes incl. clangd's
`command.arguments[0]`; raw-JSON diagnostics echo in `codeAction` context;
initialize-as-template + `${WORKSPACE_ROOT}` + project deep-merge loaded
before session restore; lazy per-language server start; the frozen-delta
(PendingChange) idea — our model is UTF-16 natively so deltas are already
LSP-shaped. NEVER COPY (mostly self-declared in their RECOMMENDATIONS.md):
byte/codepoint/UTF-16 unit mixing on the inbound path (their
`get_iter_at_line_index` at UTF-16 columns); hardcoded codeAction range
`0..99`; the "no diagnostics on line" actions gate; line-only diagnostics
(columns dropped); "first provider only" for definition/rename/formatting;
sequential workspace/symbol fan-out; `registerCapability` acked-and-ignored;
missing `didChangeWatchedFiles`/`didChangeConfiguration`/`didSave`/
`willSaveWaitUntil`; blanket 15 s timeouts + fake `-32801`; no
`$/cancelRequest`; no auto-restart; the god-class `LspClient` and the
Lsp/Dap RPC duplication their own doc flags; write errors swallowed
mid-queue. NEGATIVE CONTROL: iide has NO diff view, NO change gutter, and
never enables wrap (every renderer assumes 1 visual = 1 logical) — the wrap
and diff halves of Gate 2 have NO prior art there and are designed from our
own E1/E2 map.

# GATE 3 — debt paydown and the live showcase (opened 2026-11-21)

**STATUS (2026-11-28): CLOSED, with two cars DEFERRED by OWNER DECISION.**
The ordered train defect pair → M10b → M8b → multi-observer → wheel-2 →
S1 all CLOSED (1.9.2, 1.10.0, 1.11.0, 1.12.0, 1.13.0, 1.14.0 — every
close ritual green, the S1 tour face MEASURED live on this host). S2
and Py are DEFERRED, each carries its deferral record at its own
section below; the deferral argument and the GATE 4 that replaced them
live in the "# GATE 4" section at the end of this file. This is the
sanctioned way an earlier gate releases a later one: the owner's call,
written down, before any later-gate work starts.

Everything in this gate was PRE-BOOKED: each debt item carries its own
verbatim record in the sections above (the two recorded defects, the M8b
and M10b follow-on lists, the CodeDocument multi-observer clause, the G3
rejected-log audit, the staged cibuildwheel config), plus TWO showcase
cars the owner asked for (2026-11-21): a live-verification demo in C++
and its Python analog — the demo layer is where the whole Gate-2 surface
was never checked end-to-end (qmn-demo carries no diff UI, tst_demo has
no diff slots, pydemo lost the mirror the moment `--lsp` landed).

**Train ordering (DECIDED 2026-11-21):** defect pair → M10b → M8b →
multi-observer → wheel-2 → S1 → S2 → PyPI. The argument: the recorded
defects have been rotting in shipped releases since 1.6.1 (they go
first, patch-fast); the showcases SILENTLY pin everything before them,
and S2 (Python) cannot mirror the DAP doors before the wheel car ships.
The frozen-surface rule holds through the whole gate: everything lands
ADDITIVELY (Gate 1.5 precedent); a car that would break a frozen door
stops at the door, like the `visible*` UNITS precedent had a sanctioned
record — nothing here asks for that again.

**Version rhythm (DECIDED):** every car CLOSE bumps the package version
(the Gate-2 precedent: M25→1.7.0, M10→1.8.0-as-part, DAP→1.9.0). The
defect pair is a PATCH (1.9.2 — user-visible bugs in shipped releases),
every feature car ships a MINOR, and the gate closes on the last car's
tag with the usual full ritual (both literals + the wheel half + a green
pydemo — the 1.9.1 addition).

**The two showcase knots (DECIDED 2026-11-21):**
- S1 GROWS `qmn-demo` in place — NO second showcase binary. The
  `qmn_demo_app` static lib + `tst_demo` keep driving it offscreen, and
  the pydemo mirror rule (door-for-door CLI + menus) survives for S2.
- TOUR MODE: both demos grow a `--tour` flag — a scripted door-for-door
  self-check that prints a probe-style pin table and EXITS NONZERO on
  the first failed pin (skips print as skips and keep exit 0). Server-
  backed legs (clangd for the LSP legs, lldb-dap/gdb for the DAP legs,
  dapfake as the CI-shape stand-in) SKIP honestly when the server is
  absent — a tour is a LIVE ritual like `probe_dap.sh` and
  `probe_clangd.sh`, NEVER a CI gate (clangd and debuggers are not CI
  guarantees, the recorded rule).

### Car 0 — the recorded defect pair (target 1.9.2, patch)

Two verbatim records above, one car, both fixes independently testable:
- **The undo-mark drift (recorded 2026-11-15).** Bracketed
  type-over-selection in `insertTextAtCaret` pushes TWO undo groups
  (serial +2, depth +2) for ONE `reconcileUndoMarks` call, so
  `undoMarks_` lags the core's history; the release-build symptom is an
  undo that restores a stale caret. Tripwire: reproduce THROUGH the
  accessible `replaceText` door (the discovery route), pin serial +1 and
  depth +1 and the caret-after-undo.
- **The overview-ruler perf cliff (recorded 2026-11-16).** The stripe
  loop's per-sample `offsetOfLine` scans within the holding piece —
  O(doc) on a ONE-PIECE loaded document (~230 ms per paint measured at
  12k lines/6 MiB). The fix belongs to the CORE's line index (per-piece
  newline position lists or a line cache), NOT to the ruler or the wrap
  layer, and the record says its own car with a bench tripwire — this
  is that car. DoD: ruler paint on a big single-piece doc measured by a
  timing slot in the VACUOUS-PASS style of the two existing
  timing-sensitive tests (failure mode never a false fail), plus the
  textbuffer property suite unchanged.

**Car 0 CLOSED (2026-11-22, 1.9.2).** Both records dead, with dated
corrections: the undo drift did NOT ride the view typeover (a core trace
showed the bracketed typeover pushes exactly ONE group — the record's
"two groups" theory is superseded); the drift is one mark per accessible
`deleteText` call (`replaceText` rides it), fixed IN the a11y door with
`deleteLineAt`'s capture/ride/reconcile pattern, `deleteSelection` staying
a bare helper with the contract recorded in the header; tripwire
`accessibleEditDoorsKeepTheUndoMirrorAligned` (codeeditor 258→259, red on
the old door: caret `{1,0}` vs `{0,3}`). The ruler cliff died in the core
as the record demanded: each treap node carries `nl`, an immutable
buffer-absolute newline-offset list + window `[nlLo, nlHi)`, LAZILY
materialized once per piece at the first line read that lands on it
(the eager line-COUNT scan of v1 stays — A/B found materializing at load
or split regressed setText/first-keystroke instead); splits of a BUILT
piece re-cut windows with one `lower_bound` (also erasing the old
per-keystroke O(half-document) line-count re-scan on loaded docs);
`offsetOfNthNewline` indexes directly. Bench tripwire
`rulerLineReadsStayIndexedOnOnePieceDoc` (vacuous-pass style, best-of-3
600 probes < 30 ms): old core measured 601 ms against that budget, the
new ~9 ms; `newlineWindowsSurvivePieceSplits` pins the window algebra;
`checkSubtree` now verifies every window against the piece text through
the property suite. A/B perf gates held: setText 7.7→8–10 ms, 20k random
ops 12.5→11.7 µs/op mean — and the A/B recorded three traps the shipping
shape had to dodge (QVector::append list storage ~50 ms/build, memchr-per-
hit loops ~12 ms/pass at the bench doc's density, materialize-at-split
first-keystroke spikes); the built scan is one SSE2 cmpeq_epi16 pass +
std::vector, scalar only off-x86. The wheel half of the close ritual ran
(the 1.9.1 lesson): container rebuild/repair/smoke/parity green, pydemo's
fourth literal re-pointed, headless pydemo green.

### Car B — M10b (diff follow-on)

Word-level inline highlight inside hunks, the wrap×diff budget math, and
original-side wrap (the three leftovers named in the README M10 entry
and the M10 close record). The pure engine grows in `src/diff/`
(QtCore-only), the view doors stay additive, `renderSideBySide:false`
stays out of v1 by the recorded divergence. The `open_diffs` shim and
the parity script already pin the semantics this car must not break.

**Machine design (written at car start 2026-11-22, the M8/D-car pattern):**

- **B1 — the word-diff engine (`src/diff/WordDiff.hpp/.cpp`, QtCore-only).**
  A line PAIR goes in, per-side UTF-16 code-unit span lists come out
  (deleted-token spans in ORIGINAL coordinates, inserted-token spans in
  MODIFIED coordinates), plus `changedTokens` (the token edit distance,
  the test oracle) and `budgetExhausted`. Token grammar: maximal
  `[letter/digit/_]` runs, maximal whitespace runs, every other
  CODE POINT its own token (surrogate pairs ride atomically — the view's
  boundary discipline, not the core's, so the diff layer keeps spans
  never-splitting-pairs). Miller trim on the token sequences, then the
  SAME Myers D-loop as the line engine: the kernel moves out of
  LineDiff.cpp's anonymous namespace into an INTERNAL shared seam
  (`diff/MyersCore.hpp`, never a public door, never installed —
  the LineDiff tripwire suite pins the extraction before/after).
  Spans group per change BLOCK (a block has no Equal tokens by
  construction, so each side's span is exactly first-token-start..
  last-token-end), then one ABSORB pass merges spans on one side whose
  gap is whitespace-only (a word move reads as one wash, not three —
  presentation only, `changedTokens` stays the honest token count).
  Budget: per-pair auto cap 256 edits (the (D+1)² trace guard, ~1 MiB
  transient per pair); exhaustion = whole-line spans both sides, VALID
  just coarse — the line engine's fallback discipline verbatim.
- **B2 — the inline wash (view paint, NO new public door).** After every
  `recomputeDiff`, each REPLACE-hunk row pair (rowKind 0, both cells
  live) gets a `WordDiff::compute`; the spans live in `DiffState`,
  invalidated with the engine frame (a fold re-key keeps them). Two NEW
  additive Theme Roles (`DiffAddedWord`, `DiffDeletedWord` — the
  decoration-role additive widening is the M5/M10 precedent, Shiboken
  re-runs on the already-bound Theme class). The modified column paints
  the inserted wash INSIDE the row's band, the original column the
  deleted wash; pure insert/delete rows keep the v1 band-only look (the
  band already covers the whole row there — inline detail would paint
  the same pixels twice). Latency guard: the inline pass is capped
  (pairs + elapsed budget, exhaustion = rows stay bare-band, coarse but
  valid — the engine budget story at the view scale). Pixel tripwires
  ride the established `grab()` + color-predicate discipline.
  **B2 BUILD NOTE (landed green 2026-11-22):** the design's "wash INSIDE
  the row's band" was imprecise and the paint settled the truth — the v1
  MODIFIED band rect rides the NUMBER CELL only (`[stripRight,
  contentLeft)`); the text zone of a replace row carries NO band (its
  only v1 change story is the gutter mark). So the inserted-word wash
  IS the text zone's whole inline story (VS Code-style), painted by
  `runDiffInlinePass` (sync tail of `recomputeDiff`, pair order = row
  order, caps 400 pairs + 150 ms — the cap break leaves the LOWER rows
  bare, the visible top wins first) and painted in `drawDiffChromeUnder`
  right after the band/ground fills: modified side via `xForCol` clamped
  into the modified window, original side via `origXAdvance` clamped
  into the read window. Layering (deliberate asymmetry, v1's): the
  modified selection quads run UNDER the chrome pass, so a spanned word
  covers the selection exactly like the band covers it on its cell; the
  original wash rides the opaque Base ground UNDER the orig selection
  wash, so the read side stays selectable-readable. Engine-exhausted
  and empty-span pairs get NO cache entry (whole-line fallback spans
  would repaint the row's own ground — bare reads better at view size).
  Tripwire mechanics pinned here for reuse: the default-theme glyph
  inks are near-gray, so every AA blend pixel off a ground KEEPS the
  ground's channel deltas — forced probe inks are chosen OFF that delta
  line (the v1 test palette (4,5,6)/(16,17,18) family sits ON the Base
  ground's delta-2 line and would collide with low-coverage glyph AA
  pixels in whole-frame COUNT scans; point probes dodge it, counts must
  not). And the caret row's current-line fallback wash composites to an
  exact documented pixel (`#1F2021`, pinned by `diffChromePaintPixels`)
  — ground asserts never ride the caret row.
- **B3 — original-side wrap + the wrap×diff budget math (the deepest
  surgery).** Soft wrap becomes LIVE inside diff mode on BOTH columns.
  The row axis goes from weight-1 rows to WEIGHTED rows: weight(r) =
  max(slots of the ORIGINAL line at the window width, slots of the
  MODIFIED line at the h-window width), blank cells contribute 1, and a
  fold-hidden MODIFIED line still zeroes the whole row (the decided
  honest-v1 twin rule survives). Unmeasured lines keep the M25
  provisional-1 discipline — the totals stay total and monotone, the
  frontier walker measures rows on the ONE shared axis, one
  `kWrapBudgetMs` per pass covers both sides' measurements. The
  ORIGINAL document gets its OWN wrap-plan cache in `DiffState`
  (a different width than the editor's own `wrap_` tables; it
  full-resyncs on original-doc edits — the debounce already recomputes
  the frame anyway, honest v1). `rowPrefix`/`slotToRow`/`diffRowForSlot`
  go weighted (a weighted row emits its row number once PER SLOT —
  materialized inverse, same O(slots) memory as the wrap world);
  paint/hit/hover/drag on BOTH columns resolve (slot − rowPrefix[row])
  as the fragment index; the ORIGINAL hit chain drops the NoWrap
  `OrigLayout` + window-col-clamp for the wrap plan (the recorded
  "triple-click is the way to take a long line" divergence NARROWS —
  README/AGENTS wording follows at close). Caret anchoring across a
  recompute already speaks screen-ROWS via `rowPrefix` — weights just
  make it true. No new public view door anywhere in the car.
  **B3 BUILD NOTE (landed green 2026-11-22):** the design held, and the
  surgery settled these facts on the way in — record them once:
  (1) `weight(row) = foldHidden(mod) ? 0 : (wrap OFF ? 1 :
  max(1, modSlots, origSlots))`, every unmeasured line provisional-1 —
  the axis stays honest-monomotone exactly like M25's world. The engine's
  fits test is ABSOLUTE (`xAt(col) ≤ rowOrigin + width`): a continuation
  row gets the FULL window from its own origin (the test-side simulation
  first got this wrong dimension-wise — the engine's measured totals were
  right and pinned it).
  (2) `wrapSlotCount` must NEVER branch on diff (the generic walkers and
  retune read line-space); the paint-side doors read `lineSlotCount`
  (diff-aware via modLineToRow → rowWeightOfRow; 0 for hidden/unmapped).
  (3) An over-tail slot (the ORIGINAL line wraps deeper than the row's
  MODIFIED cell) is an INVALID RowPlan (`line = -1`): "no mod ink here";
  a click there degrades to col 0 of the nearest mapped modified line,
  never to phantom cols, and the caret paints zero there.
  (4) The original plans validate per-plan only — the epoch/widthKey/
  textLen trio, no table-wide stamps; an external originalDoc edit
  inherits v1's stale-alignment edge honestly (the read side is a canvas,
  not an editing surface — its watcher keys on the READ-WINDOW px: a
  width change wipes `origWrap` and re-keys the axis from inside
  `prepareDiffWrapWindow`'s head).
  (5) `prepareDiffWrapWindow` = eager both sides of the visible rows +
  two frontier walkers under ONE `kWrapBudgetMs` deadline + one
  weighted `rebuildDiffRowAxis`; `setSoftWrapEnabled` re-arms both
  row-cursors and re-keys the axis on BOTH toggle paths.
  (6) The chrome paints FRAGMENT-CUT: both washes cut at the break
  (the uncut `xForCol`/`origXAdvance` anchor would bleed the word wash
  onto sibling slots — tripwire-pinned), the orig selection cut keeps
  the phantom-newline cell on the LAST fragment only (forVisiblePieces'
  rule mirrored read-side), glyph clip closes at the fragment end, the
  layout anchor shifts by −fragOff, the row NUMBER rides slot 0 only,
  and the selection's hairline frame spans the whole ROW (top at
  slot == rowPrefix[row], bottom at slot == rowPrefix[row+1] − 1 — no
  interior stripe ever cuts a wrapped line).
  (7) `diffOriginalHit`: a MEASURED fragment resolves through
  `origColAtX(xLocal + origXAdvance(fStart))` clamped into
  [fStart, fEnd] — the band right of a fragment's last glyph clamps to
  the FRAGMENT end, not the model line's end; unmeasured rows and the
  over-tail keep v1's window-clamp verbatim.
  The five tripwires (`diffWrapKnobInsideDiffWeightsTheRowAxis`,
  `diffWrapOriginalFragmentClicksSelectTheirFragments`,
  `diffWrapModifiedFragmentClicksAndOverTailSlots`,
  `diffWrapInlineWashCutAtTheFragmentBreak`,
  `diffWrapOrigSelectionFrameSpansTheRowNotTheSlot`) build their
  EXPECTED cuts by simulating the engine's break discipline
  (`lineFragCut` in the test file) — never by reading the engine's own
  tables back; every wrap-OFF twin above stayed green byte-for-byte.

**CAR B CLOSED 2026-11-22 at 1.10.0.** All three machines green:
tst_diff 25 slots, three B2 + five B3 codeeditor tripwires, full ctest
7/7. The frozen surface stayed honored — the ONLY public addition in the
whole car is the pair of additive Theme Roles (they cross the wheel as
plain enum values of the already-bound Theme class; the three-copies
were untouched and the `--codegen` rejected-log audit at the close held
the G3 baseline EXACTLY: the 16 glue drops by their pinned reasons,
every other entry pre-existing noise, no new drop). The wheel half of
the ritual ran whole: `qmn_native-1.10.0` rebuilt + auditwheel-repaired,
smoke + qtmonaco parity green against the repaired wheel, pydemo's
path-dep bumped and its headless run exits 0. The README M10 snapshot
line stays verbatim (dated records are snapshots); the divergence
narrowing is recorded here, in the README Gate 3 checklist and in the
CHANGELOG. Car C (M8b) is the open car next.

### Car C — M8b (LSP follow-on)

signatureHelp, LSP inlay hints (the M5 `setInlayHints` door finally
carries its LSP meaning next to DAP's), `textDocument/foldingRange` over
the M13 fold API, and pull diagnostics (the registry already routes the
registration). PRE-DECIDED KNOT: ONE fold provider per editor at a time
— a server that wins the language claim REPLACES the grammar folds
(mixing two fold feeds in one toggle index is the mismatch bug the iide
anti-pattern list warns about); the fold store stays M13's, no new view
doors — the six popup doors carry signatureHelp as they carried hover.

#### Car C design record (written at the car start, 2026-11-22)

FIVE machines, each green before the next opens. Version rhythm: the
car closes at **1.11.0** (additive minor).

Code facts the design rides (read 2026-11-22, all verified in code):
`FoldRange` + `InlayHint` are ALREADY bound types (typesystem
value-entries + `_generated` TUs since 1.6.x) — a plain-Qt-typed door
carrying either crosses the wheel with ZERO three-copies edit (M8 m7
precedent); `LspClient::isRegistered(method)` is the generic registry
(the claim "the registry already routes the registration" VERIFIED —
`textDocument/diagnostic` counts the day it registers); the push decode
lives in `LspHub::onDiagnostics` and refactors into ONE decoder for
both wire shapes; the popup-trigger machinery (`editApplied`/`cursorMoved`
taps, debounce timers, `$/cancelRequest` supersede rule) is the route
signatureHelp and the refresh passes ride.

C1 THE VIEW FOLD-PROVIDER SEAM (view only, zero wire) — ✔ CLOSED
green 2026-11-22: five tripwires in tst_codeeditor, the ctest 7/7
whole. The seam works EXACTLY as written below; C3 feeds it. The honest door
reading of the pre-decided knot: the M8 car's sentence "no new view
doors" cannot hold for foldingRange — M13's `foldLine` folds only lines
its OWN sources made foldable (grammar `@fold` / indent fallback), and
the fold store has no injection seam. The knot is about the STORE, not
about zero doors: the fix grows the fold SOURCE, never a second store.
The surface widens additively — the exact class m6's six popup doors
were: `void setFoldRanges(const QVector<FoldRange>&)` +
`void clearFoldRanges()`. Semantics:
- Installing (ANY vector, empty included) switches the fold source to
  SERVER mode: grammar captures AND the indent fallback go SILENT while
  installed — the one-provider knot ENFORDED on the view side, the
  mismatch bug cannot exist by construction. `clearFoldRanges()`
  restores the grammar/indent source byte-for-byte.
- Server ranges are VERBATIM authority: the view never shifts them
  across edits (the SERVER is authoritative; C3 re-requests after the
  debounced edit — until the re-feed, a moved block keeps stale
  foldables, the same honest staleness the diff alignment carries
  between recomputes). Collapsed folds THEMSELVES keep riding M13's
  edit sweep (shift/die/undo-consistent, view state as always).
- The source-exists auto-expand check SKIPS in server mode (the view
  owns no source to re-check); a server fold lives until the user
  unfolds it, the range dies in an edit sweep, or the next re-feed
  drops it.
- Every M13/hidden-run/slot-space machinery untouched: toggle doors,
  fold zone triangles, caret nav, fold×wrap, the diff row-axis zeroing.
  `foldableRanges()` reports the fed ranges (clamped, ends EXACT — no
  lazy resolution in server mode) — that is the test oracle;
  `isFoldable`/`isFolded` semantics unchanged.
- A document replace (`setPlainText`-class) CLEARS the override exactly
  where M13 clears fold state (ranges speak line numbers; stale by
  definition after a replace); the hub re-feeds after the next answer.
- SOURCE SWITCH CLEARS COLLAPSED STATE, both directions (owner Q&A
  2026-11-22): collapsed folds BELONG to their source — a grammar fold
  collapsed before the server feed is un-recognized in the server set
  (a hidden run with an alien triangle), and a server fold collapsed
  then grammar-restored is the mirror lie. So installing OR clearing
  the override unfolds everything first (the M13 store/machinery stays
  whole; only its STATE resets — same event class as the doc-replace
  clear). Mid-session the grammar stays the serving source UNTIL the
  first foldingRange ANSWER arrives: the switch is atomic at the feed,
  never preempted — until then the user folds grammar folds honestly.
- `FoldRange` already bound → BOTH doors cross the wheel byte-clean;
  the `--codegen` check pins the module init gains them and the
  rejected log gains NOTHING for this machine.
Tripwires (tst_codeeditor): fed ranges drive foldLine/hidden runs/
visibleLineTotal; the GRAMMAR triangles vanish while a server fold is
installed (the knot pinned from the far side — a js doc fed ranges
stops folding its own braces); `clearFoldRanges` restores grammar
folds byte-for-byte; nested fed ranges fold/unfold like nested grammar
folds; a doc replace clears the override; an edit does NOT shift the
fed range (verbatim stance) while a collapsed fold inside it still
shifts/dies on the sweep; and the SOURCE-SWITCH RESET — a grammar fold
collapsed at feed time, and a server fold collapsed at clear time,
both come UNFOLDED (no alien hidden runs survive a provider switch).

C2 SIGNATUREHELP (hub + fakeserver + popup; zero new view types) — ✔
CLOSED green 2026-11-22 (all six slots, three repeat runs clean, the
lsp binary + the full ctest 7/7).
Initialize capability: `signatureHelpProvider{triggerCharacters
["(", ","]}` (static; the registry covers a dynamic counterpart for
free). The hub grows `requestSignatureHelp(editor, position,
FeatureHandler)` — the SEVENTH FeatureHandler door, so the wheel's
rejected log gains EXACTLY this one entry (unknown-`std::function`
reason, the pinned class): the Car C audit RE-PINS the baseline to
17 + new private-section noise, per risk 2 "RE-PINNED, not eyeballed".
Composition rides the SIX popup doors verbatim (the pre-decided knot):
the hub picks `signatures[activeSignature]` (clamped to range), the
plainText is the signature's `label` VERBATIM, the popup is the HOVER
popup anchored at the caret (zero-width `HoverRange`). The ACTIVE
parameter cannot be underlined in a plain-text popup — `activeParameter`
is honored ONLY in picking which signature shows; recorded as the
plain-label divergence (the m6 "no markdown renderer" bullet extended,
never a snippet-engine re-open). Trigger via `setPopupTriggers`: at
fire time the char before the caret is classified — in the server's
advertised `signatureHelpProvider.triggerCharacters` (default `"(" `
and `","`) → fire after `kSignatureTriggerMs`; typing `)` or any other
char CLEARS a visible signature popup; superseded in-flight asks ride
`$/cancelRequest` (the completion rule verbatim). Hover collision:
hover asks already skip while a popup is owned; typing arms signature,
non-typing caret moves arm hover — the two routes are exclusive by
construction, pinned by a no-clobber slot. Fakeserver: `sighelp` rides
as a FLAG of the `sync` MODE (decided at implementation, not a new
mode): the doc mirror, the `test/*` echo doors (`test/signatureState`
counts the asks and echoes kind/character/offset from the server's OWN
frame) and the crashonce drill are already sync's, and the trigger
tests need all three — a separate mode would have had to re-invent the
tracking (the first cut learned this the hard way). Flags: `sighelp`,
`sigdelay=<N>` (holds the answer so a supersede is observable), and
`completiononly` riding it for the both-debounce pin (there `"("` is
also the advertised completion trigger, so one press is kind 2 for
BOTH routes). The mode advertises `hoverProvider:false` — one owner
for the shared popup, the clobber guard is pinned hub-side — and
answers a THREE-signature report with `activeSignature:1`, so picking
`[0]` can never hide behind a shared string. lsp binary +6 slots
(the round, the supersede+teardown kill, the door's Invoked contract +
the initialize-side `contextSupport:true` read back by the server, the
null-answer hide, both-debounce co-existence, the disarm cancels the
in-flight ask). One REAL discovery in the trigger tap: the view's M18
auto-close PAIR press is a TWO-unit pure insertion — pressing `(` IS
the signature gesture — so `onTriggerEdit` recognizes the pair shape
(`isAutoClosePair`, a hand-mirrored copy of the view's `kPairRules`;
the view exports no pair table and none is added) and arms the taps
with `typedChar` = the pressed opener.

C3 FOLDINGRANGE wire → the C1 seam — ✔ CLOSED green 2026-11-22 (five
slots, three repeat rounds clean, the lsp binary + the full ctest 7/7).
Implemented as written below, with three READINGS settled in the code:
(i) the dedupe TIE RULE is the view door's — sort start asc / end desc,
keep the WIDEST per start — NOT "first wire entry" (a decode that kept
the first would delete a range the door folds widest, and the two
layers would disagree about one wire); (ii) the fakeserver's folds are
ANOTHER `sync`-mode FLAG (`foldingrange`, C2's lesson learned up front,
never a separate mode) and its report is scanned from ITS OWN TEXT
MIRROR (brace depth: a line ending `{` opens, a line starting `}`
closes), so an edit changes the ANSWER and the debounced re-feed is
checked end to end — plus deliberate wire noise on every report (start
-3, ends 40/99/100, an inverted 5/3, an empty 4/4, a duplicate start 2
WIDER than the real one, a bare number, an object with no `endLine`) so
the clamp/drop/tie discipline is pinned by ONE exact-set compare: the
shared 9-line js fixture decodes to exactly
{0:1, 1:6, 2:8, 3:4, 7:8} and after `deleteLineAt(6)` to {0:1, 2:7,
3:4}; (iii) `releaseRegistration` grew an `editorAlive` flag — the
`QObject::destroyed` relay must NOT knock a fold door on an object
whose CodeEditor part is gone (UB), and the clear there is pointless
anyway; the client-DEATH shape of the hand-back is a separate walk
(`handBackFolds(specName)` off the `failed` relay). The `refused` bit
clears ONLY on an open/re-READY edge (`armFoldFeed(uri,
authorityEdge=true)`), never on an edit edge — that is the no-hammering
rule on the wire, counted through the fakeserver's `reqlog`. NEW
fakeserver tripwire that costs nothing: a `textDocument/foldingRange`
ask reaching a server WITHOUT the flag is exit 2, so every existing
sync-mode test is also the "the gate keeps the wire silent" pin — and
the fifth slot makes it legible (ZERO `REQ foldingRange` lines for the
same fixture on a provider-less server, whose grammar folds must stay).

Hub-INTERNAL: no FeatureHandler door — the hub owns the feed, no
std::function crosses, so the rejected log grows NOTHING new here
beyond private noise. Capability
`foldingRange{lineFoldingOnly:true}` — honest: the view folds LINES,
wire columns are ignored. Request `{textDocument}` fires: after
didOpen/re-READY, after a document replace, and debounced on
`editApplied` (`kFoldRefreshMs`, one in-flight, the re-arm discipline
of the completion timer). Decode `[{startLine,startCharacter,endLine,
endCharacter,kind}]` → `FoldRange{startLine, endLine}` — the spec's
endLine is INCLUSIVE (the view pair is too); characters DROPPED (the
declared `lineFoldingOnly` makes that conforming); clamp to
`[0, lineCount()-1]`, drop `end <= start` (a fold hiding nothing),
sort + dedupe starts (the door's own contract does it — decode keeps
it honest first). FEED `setFoldRanges`. The null-vs-error asymmetry
recorded: an ERROR answer (server advertised, then refused) →
`clearFoldRanges()` (the grammar serves again — the claim fell through);
null/EMPTY array → server mode with NOTHING foldable (empty is
authority, grammar stays mute while the claim stands). Teardown/
client-death → `clearFoldRanges` (the single-writer convention D3's
hint clear minted). Fakeserver: `foldingrange` mode — nested ranges +
`kind` fields + out-of-range lines (client clamps) + the error-answ
path. lsp +2–3 slots.

C4 LSP INLAY HINTS (hub-internal feed into the ALREADY-BOUND M5 door
`setInlayHints` — the hint record crosses the wheel since 1.6.x, zero
three-copies; this is the D3 record's prophecy paying: the door named
for DAP carries its LSP meaning NEXT TO DAP's). Capability
`inlayHintProvider: {}`. Request `{textDocument, range}` — v1 asks the
WHOLE document (`range` = [0,0]..[lineCount,last-line-length] capped at
`kInlayHintRangeLines` 2000 — the viewport range would need a scroll
signal the hub does not have; the cap is the guard, recorded). Decode:
label string OR `InlayHintLabelPart[]` parts CONCATENATED verbatim;
position through PositionConverter against the MIRROR (the only frame
that keeps the offsets honest); `paddingLeft/paddingRight` → ONE space
baked into `text` (the view anchors at (line,col) — no new record
field, pinned); `kind` carried NOWHERE yet (Type/Parameter share one
paint role — a restyle is a Theme-role ask, not this car). Caps:
`kMaxLspInlayHints` 500 (stop, do not sort-then-trim); out-of-document
positions clamp TOLERANTLY through the PositionConverter (the C3 reading
stands: a generous position reads the way a generous server means it —
a past-the-end line walks to the document's END, so the clamp MOVES
with the mirror and its movement is itself the flush-before-ask proof;
"DROPPED" was the pre-code reading, the code settled on the tolerant
read and the exact decoded-set compare pins both). Refresh: debounced
`editApplied` + re-READY + doc replace; teardown clears its OWN set
(single-writer convention). THE
CO-EXISTENCE STANCE (recorded, not hidden): the door is whole-set and
two producers exist — DAP paints only while a session is STOPPED, LSP
refreshes on every edit; LAST full-set writer wins, a DAP teardown
clears and the next LSP re-fire restores, LSP+DAP hints never coexist
in one set. A merge-by-producer tag on `InlayHint` is a FUTURE door
ask — this car keeps the convention honest instead. Fakeserver: the
hint authority RIDES the `sync` mode as flags (C2/C3's lesson: a
separate mode loses the didOpen/didChange tracking the hint POSITIONS
are only honest on top of) — `inlayhint` advertises
`inlayHintProvider` (after reading the client's `textDocument.
inlayHint` claim back — absent is exit 2) and answers from ITS OWN
TEXT MIRROR (anchor tokens alpha/beta/gamma: an edit changes the
answer, so the debounced re-feed is checked end to end) + fixed wire
noise (a parts label with BOTH paddings at {0,0}, a right-padded
plain label at line 0's exact end, an out-of-doc {400,0}, an empty
label, a position-less entry, a bare number — every sane entry also
carries a `kind` the paint client must decode NOWHERE), so the shared
7-line fixture decodes to exactly {" <h> " @0:0, "PAD " @0:11, RETA
@1:7, RETB @2:8, OUT clamped to the document end}; `hintnull` answers
NULL (the spec's "no hints" — a whole-set authority that paints the
EMPTY set and turns the fed bit), `hintfail=<N>` refuses past ask N
(the ASYMMETRY with folds: NO refused bit, the last set STANDS, the
next edge re-arms — folds stop asking, hints keep asking),
`hintmany=<N>` floods N synthetic hints (the cap pin rides the WIRE
window: a 600-report leaves exactly h0..h499 in the door),
`hintdelay=<N>` holds the answer for the close-over-in-flight cancel
pin, and `test/hintState` echoes the LAST ask's range end — an end
naming the CURRENT mirror is the flush-before-ask proof, FAR SIDE. An
inlayHint ask reaching a provider-less server is exit 2 (the fold
tripwire's twin). lsp +6 slots.

C4 CLOSED — ✔ green 2026-11-22 (all six slots, three repeat rounds
clean, the lsp binary 90/90, the full ctest 7/7). Hub-internal feed as
written; the readings the code settled: (i) the tolerant clamp above
(replacing "DROPPED"); (ii) NO `refused` bit at all for hints — the
fold door hands folds BACK TO A GRAMMAR when the claim stumbles, the
hint door has no grammar under it, and wiping an authority's last set
on a transient error would let a flaky server erase the paint;
(iii) `hintsFedFromServer` reads the SYNCER's uri — the feed key is
the registration key, the `documentUri` PROPERTY is a different thing
entirely (the fold getter already read it this way). Six slots: the
exact decoded FEED + far-side flush proof (asks counted 1→2→3, the
asked range end walks 6:6 → 7:6 with the mirror), the COEXISTENCE
stance both ways (a fed answer overwrites an app's earlier table; a
close over an in-flight NEVER-FED ask clears NOTHING — D3's
single-writer convention verbatim), the error-answer asymmetry (the
set stands, three asks fire anyway, the fed set clears only at close),
NULL as a whole-set authority, the cap's wire window, and the
capability control (ZERO inlayHint bytes, the app's table stands from
open to close).

C5 PULL DIAGNOSTICS (the registry claim made real) — ✔ CLOSED green
2026-11-22. Capability
declare `textDocument.diagnostic {relatedDocumentSupport:false}` —
clangd FLIPS to pull exactly because we declared it (the push route
stays armed for servers that never took the pull). PULL MODE live per
client when `capabilityOffered("diagnosticProvider")` OR
`isRegistered("textDocument/diagnostic")` (dynamic registration rides
the generic registry — verified). In pull mode: (1) incoming
`publishDiagnostics` from THAT client is DROPPED (a server that took
the pull and pushes anyway would race two authorities — pinned by a
reqlog spy that paints NOTHING from the push in pull mode); (2) pull
triggers: after didOpen/re-READY, after didSave, debounced
`editApplied` (`kPullDiagnosticMs` 600). Request `textDocument/
diagnostic {textDocument, identifier:"qmn"}` — NEVER a
`previousResultId` (always a full pull; a `resultId` is stored and
unused, recorded): `kind:"full"` → decode; `"unchanged"` → ignore the
answer (paint stays); `"partial"` is spec-impossible without our
previous id — read as a FULL report (the tolerant read, pinned).
`items[]` share the decode function with the push route (ONE decoder
for both wire shapes: `params.diagnostics[]` vs `report.items[]` —
C5's refactor; the severity/range-clamp/swap discipline exists ONCE).
A -32601/-32601-style refusal mid-pull (advertised then refused) →
the client FALLS BACK to push mode (the armed decoder resumes). The
dynamic-registration path: `client/registerCapability`
`textDocument/diagnostic` → `registrationsChanged()` re-modes the hub
mid-session (the registry signal already exists). Fakeserver: `pull`
mode — static advertise + a DYNAMIC register variant + reports with
`kind`/`resultId` + a contradicting publish to pin the suppression.
lsp +3 slots.

C5 CLOSED — ✔ green 2026-11-22 (five slots — the spec said +3, the
two extra are the unchanged-answer leg and the no-provider control —
three repeat rounds clean, the lsp binary 95/95, the full ctest 7/7).
The readings the code settled: (i) the `fed` bit marks ONLY the hub's
PULL generation — push-published marks stay the server's own trail and
a close never wipes them (the pre-C5 M8 stance, untouched); a fallback
or teardown clear wipes a paint ONLY when a pull generation wrote it;
(ii) the local-refusal band is `reply.code <= RpcClient::kErrTimeout`
(-33100 is its most positive member — a -32601 refusal and a transport
death both flip the document back to push, only an open/re-READY edge
re-arms the pull: the no-hammering rule, pins hold); (iii) `kRegistrable`
grew `textDocument/diagnostic` (the spec's DiagnosticRegistrationOptions)
— the lsp layer is C++-only, zero binding surgery; (iv) THE SPEC'S
unregister key is `unregisterations`, and `LspClient` had been reading
`registrations` — a silent unregister-NOTHING the C5 dynamic leg caught
(red test first, the honest order), and the fakeserver's OWN battery
frame had been written to match that bug — both now speak the spec, and
the 9007 battery leg proves the reader from the other side; (v) the
registerCapability exchange rides the HANDSHAKE window (the request
leaves on `initialized`), so its proof is the client registry itself +
the fakeserver's fail()s — stderr markers there race a late-attached
spy. Five slots: the exact decoded report over a no-trailing-newline
fixture (the ONE shared decoder chewing wire noise — an INVERTED
same-line pair swapped, severity-9 clamped into the enum, an out-of-doc
`{999,x}` pair riding the DOCUMENT-END walk, a bare-number item) + the
flush-before-ask proof TWICE (the edited mirror shows in the next
decode, and `test/pullState` echoes the server's own scan seeing the
edited marker count), the `"unchanged"` promise (paint byte-identical,
ZERO door writes, no fed-bit turn), the dynamic REMODE both ways
(register arms the pull — the sole paintable source; the tst-fired
unregister lands the hub back on push and the very "bug" publish the
pull mode suppressed paints, with ZERO further asks), the refusal
fallback (push publishes paint again, exactly ONE ask ever, the fed
door reads false), and the control (no provider: zero asks from any
trigger, published marks survive a close exactly as they did before
C5).

Close audit (Car C pinned expectations): `--codegen` rejected log =
the G3 16-drop baseline + `requestSignatureHelp` (std::function, the
pinned class) + private-section noise ONLY — the setFoldRanges/
clearFoldRanges pair must appear BOUND (module init symbols on
CodeEditor), the hint doors byte-unchanged; wheel rebuild + pydemo
headless run per the four-literal ritual (1.11.0); a live clangd
probe (`tools/probe_lsp.sh`-style, manual) earns foldingRange +
inlayHint + pull diagnostics in ONE run against clangd — it is the
showcase's dress rehearsal (S1).

Car C CLOSED 2026-11-22 at 1.11.0 — every pinned expectation held. The
`--codegen` audit came back EXACTLY the pinned set: qmn-specific drops =
the G3 16-drop baseline + `requestSignatureHelp` (its `FeatureHandler`
is the pinned std::function class) + private-section/Qt-operator noise,
no surprise doors; the fold pair is BOUND — `FoldRange` grew its own
wrapper TU (`qmn_view_codeeditor_foldrange_wrapper.cpp`) and the wheel's
extension strings carry `setFoldRanges`/`clearFoldRanges`/
`setInlayHints`/`diagnosticsFedFromServer` (and `requestSignatureHelp`
as the name-only absence). The wheel half ran per the four-literal
ritual: container `--wheel` rebuilt and repaired to 1.11.0, smoke
(signals, one Qt6Core + one Qt6Network) and qtmonaco parity green,
pydemo's path-dep re-pointed, headless pydemo exits 0. The live probe
grew four legs and ran PROBE-OK (11 steps) twice over against clangd
23.1.5: signatureHelp answered at the typed-comma position, foldingRange
put the editor in SERVER mode with two clangd folds over the grammar's
silenced `@fold`s, the inlayHint feed landed the `firstArg` param-name
hint through the untouched M5 door — and PULL DIAGNOSTICS OBSERVED THE
OTHER BRANCH: clangd 23.1.5 claims NO `diagnosticProvider` (static nor
registered), so the live server keeps the pre-C5 push stance (fed bit
false, zero asks); the pull machinery itself stays the fakeserver's
ctest turf. Two probe-side traps found and recorded in the step texts:
the explicit feature doors need an app-side `syncer->flush()` (the M8
frame rule, live-proved), and a cpp document's unterminated half-typed
line swallows the NEXT declaration into parser error recovery — hover
name-recovers, signatureHelp cannot (the block moved before the broken
line). `tools/probe_clangd.sh` dropped its `-no-pie` (binutils 2.47
rejects it against Qt's PROTECTED data symbols; Arch GCC builds PIE by
default anyway) and grew the `libqmn_dap.a` link (D3's PUBLIC shelf
dep). Car D (multi-observer core) is the open car next.

### Car D — multi-observer core (two editors on one CodeDocument)

The CodeDocument record's v1 clause ("one editor per document — a
multi-view machine needs a core multi-observer first") pays here: the
core's single edit-observer becomes a LIST (additive). PRE-DECIDED
knots at this level; machine-level shape decided at the car's design
pass: the HighlightEngine follows the DOCUMENT (one parse tree per
buffer, both editors paint from the same spans); undo history is SHARED
(it lives in the core — one history per buffer, honest); carets and
selections stay per-editor; LSP sync becomes DOCUMENT-scoped — the
ProjectSession registration answers "who owns the uri's didOpen", and
the syncer rides the document's `editApplied` signal (it already fires
for EVERY primitive mutation, whoever typed). tst_codeeditor grows the
two-editor slots; `setDiffDocuments` (two docs, one widget) stays
untouched by this surgery.

#### Car D design record (written at the car start, 2026-11-22)

SIX machines, each green before the next opens. Version rhythm: the car
closes at **1.12.0** (additive minor). Machine letters restart at D1 —
car 4's DAP machines D1–D4 live in the Gate 2 record; every reference
here means "car D machine N".

Code facts the design rides (read 2026-11-22, all verified in code):
`CodeEditor::buffer_` is a REFERENCE member bound in the init-list
(`document_(new CodeDocument(this))` then `buffer_(document_->buffer_)`,
CodeEditor.cpp:368-371) — so ATTACH IS A CTOR FACT, there is no
`setDocument()` (reseating a reference is impossible; converting the
member to a pointer is hundreds-of-callsite churn for no gain); the
editor's ctor installs the ONE god-observer lambda over the buffer
(CodeEditor.cpp:406-463) whose documented per-mutation order is
highlight → findDirty → fold shift → wrap shift → diff debounce →
fold-hover clear → a11y events → `document_->noteEdit(ev)`
(modificationChanged?, editApplied, document textChanged) → the
editor's own `textChanged()`; a STANDALONE document installs its OWN
observer for the same `noteEdit` pass (CodeDocument.cpp:20-22); the core
funnels every mutation notification through exactly three sites
(`setText` one whole-doc event at TextBuffer.cpp:320, insert at :360,
remove at :377 — the same seam undo/redo replay rides), and
`setEditObserver` (TextBuffer.hpp:79) is the only door; the hub keys
EVERYTHING by uri (`registrations_`, `Registration{editor, specName,
syncer}` LspHub.hpp:429-433) and its live feed already connects
**`CodeDocument::editApplied` → `syncer->applyDelta`** (document-scoped
since M8 — PLAN's "it already fires for whoever typed" VERIFIED), while
its paint doors all target the ONE `reg.editor` (fold/hint/pull
teardown LspHub.cpp:976-1010, feed paints :2242/:2301/:2358/:2510/:2544,
client-death clears :2019-2025/:2086-2092/:2566-2572) and the OWNER
editor's `destroyed()` releases the whole registration; the diff view
ALREADY runs a second engine per buffer (`origHighlight_`
CodeEditor.hpp:1723, attached to `diff_->originalDoc->buffer_` at
:3416-3418 and fed through the document's `editApplied` in
`watchDiffOriginal`), i.e. one-engine-per-buffer is already in the tree,
AND its viewport is already view-scoped on a document-scoped engine (the
paint comment at :6122 "Viewports are per-view" — the shape D4 needs
already exists there); the engine carries a SINGLE viewport window for
the modified side (`vpStart_`/`vpEnd_`,
`setViewport` fed by paint) and exposes `spans`/`spansFor`/`foldsFull`/
`lineStarts` as buffer+language facts; `ProjectSession::openDocument`
refuses a uri held by a DIFFERENT editor (the `squatter` pin,
tst_glue:119) and `uriForEditor` is a bare linear scan over the entry's
editor; DapHub re-resolves editors through the session (DapHub.hpp:199,
206-209). The view's own edit paths assume CARETS DO NOT MOVE unless a
door moved them deliberately — undo/redo/`undoToMark` change the text
"without moving remaining carets" (1701-1718) and only
`applyCaretsFanOut`'s per-slot `finalOffset` re-anchors carets (1590-
1593); nothing in the view maps carets across an edit it did not author
(out-of-range carets survive only because `selRangeOf` clamps LAZILY at
:5294-5300). Undo/redo MARKS are CARET-stamped: `UndoMark{TextPosition
caret, TextPosition anchor, bool hasSelection, QVector<CaretSlot>
extras}` (CodeEditor.hpp:1099-1107 — LINE/COL, never offsets), stacked
1:1 under the core's group log and kept aligned by the per-view
`reconcileUndoMarks`/`lastPushSerial_` scheme (:1304-1321, with the
`Q_ASSERT(undoMarks_.size() == undoDepth())` alignment guard at :1321),
and that reconcile runs ONLY in the acting view's edit paths; the
`breakUndoChain` wrapper (:1354-1356) is what calls the core's
`breakUndoCoalescing`, from ELEVEN motion sites; the find/match set is
absolute offsets that SELF-HEAL by re-scan on any `findDirty_`; the DnD move
marker encodes the SOURCE editor's pointer as an id and
`lastMoveSourceId_` guards the delete half (:824-864, :1043-1055,
:8599). Buffer mutators inside CodeEditor.cpp are ~14 functional
groups (setPlainText :596, the DnD/cut/delete cluster :1027-1356, the
multi-caret fan-out :1597, undo/redo :1725/:1739, the edit-applier batch
:1823, the undo-caret math :5470, typing :5577, insertTextAt :5703,
backspace/word/line-delete :5949-6022, find-replace :7926, replace-all
:7990, the DnD move :8559) — the origin tagging of D3 covers exactly
this list.

D1 THE CORE OBSERVER LIST (core only, additive; QtCore stays QtCore) —
the single `std::function` slot becomes an ORDERED LIST. Doors:
`int addEditObserver(std::function<void(const EditEvent&)>)` returning an
OPAQUE token (monotone for the buffer's life, never reused, so a stale
token removes nothing), `void removeEditObserver(int token)`, `void
clearEditObservers()`. `setEditObserver` STAYS and keeps its v1 reading:
install ONE observer, replacing the whole list (the two in-tree call
sites and `tools/bench_highlight.cpp` ride it byte-identically). The
header's "Single observer — the view's highlight engine" block
(TextBuffer.hpp:65-78) and `editObserver_`'s "single observer (M4)" tag
(:261) are rewritten BY THIS MACHINE — a machine owns its own comments.
Notification contract (pinned): order = registration order; every
observer gets the SAME `const EditEvent&`; an add or a removal DURING a
notification takes effect from the NEXT event (the loop iterates a
COW copy of the list — a self-removing observer is legal, a re-entrant
edit inside an observer is legal and fires its own nested notification);
`setText` stays ONE whole-document event for every observer; nobody may
mutate the list from a different thread (the whole-widget GUI-thread
discipline). Cost note: one extra `std::function` call per observer per
mutation, no per-event allocation while the list is untouched (QVector
COW + refcount); the model bench's µs/op band and both timing tripwires
stay in band (vacuous-pass style, re-measure before touching a budget).
Tripwires (tst_textbuffer, guiless, inside the fixed-seed property
suite so `checkSubtree` runs after every op): registration order and one
event per primitive mutation (insert/delete/undo/redo replay/setText
counted per observer); token add/remove independence + the stale-token
no-op; remove-self-during-notification and add-during-notification
starts next event; a re-entrant insert from inside an observer (nested
event, invariants hold); `clearEditObservers` silences everything.

D2 MULTI-ATTACH MECHANICS (view) — the one public widening of the car:
**`CodeEditor(CodeDocument* document, QWidget* parent = nullptr)`**. The
consumer constructs the document (the existing no-editor ctor becomes
"consumer-owned, ZERO views" — its name stays, its meaning widens
honestly) and hands it to every view's ctor; the doc's view list grows
at ctor time and shrinks as views die. The existing
`CodeDocument(CodeEditor* owner)` stays byte-identical (a one-view
document parented to its editor, exactly today).
- **Ownership/lifetime (the car's #1 risk, CONTRACT not enforcement):**
  a view holds `CodeDocument*` + the `buffer_` REFERENCE into it, so
  THE DOCUMENT MUST OUTLIVE EVERY ATTACHED VIEW. The single-view
  parented shape already satisfies this (children die after the parent);
  a SHARED document must be parented to something longer-lived than the
  views (the app object / a tab host), and reparenting an
  editor-created doc (`doc->setParent(host)`) is the legal way to extend
  an existing document's life. No half-measure "detach" machinery is
  built: an editor whose document dies is UB by the same rule Qt itself
  uses, and the record says so. Pin the safe order in tst (views die
  first, the surviving view keeps text, marks, popups and undo doors
  working).
- **Per-view observer:** each attached view installs its OWN core
  observer (its token) for its per-view state and removes it in its dtor
  — the god-lambda stays ONE per view, MINUS the two document halves.
- **The multiplexer keeps the order byte-identical:** the DOCUMENT
  installs its own core observer (the `noteEdit` pass, the standalone
  shape already does this) and RE-ASSERTS IT AS THE LAST SLOT of the
  list whenever ANY observer arrives on its buffer — a view attaching,
  or (D4) its parse being created — so "document signals last" is a
  standing invariant, not a ctor trick. So per mutation: [view 1 pass]
  [view 2 pass]… → the document (modificationChanged?, editApplied, its
  own textChanged) →
  each view's `textChanged()` (now relayed from the document's
  textChanged, in attach order). For ONE view this is the v1.11 order
  verbatim, and every signal consumer sees EVERY view's state already
  reconciled (the fold/wrap/scroll numbers are current when
  `editApplied` fires) — pinned by a signal-order slot, not asserted in
  prose.
- **`setPlainText` on a multi-view document:** the document mutates
  ONCE (`buffer_.setText`, origin-tagged as document-issued) and then
  calls each view's replace-bookkeeping hook (the tail of today's
  `CodeEditor::setPlainText` minus the mutation: preedit clear, undo
  marks, caret/anchor/extra-carets collapse, scroll + ambient extent,
  the M13 fold drop, the C1 provider override, the wrap re-seed, the
  scrollbar range, `selectionChanged`, update). `CodeEditor::setPlainText`
  keeps its door and becomes the same call, so a replace from ANY view
  resets EVERY view's per-view state — one mutation, N bookkeepings,
  exactly one whole-doc EditEvent (a signal-count pin proves the N+1
  double-mutation trap never opens).
- **THE REPLACE ORDER, machine-critical (the inventory found it):**
  `buffer_.setText` fires the whole-doc event SYNCHRONOUSLY inside the
  mutation, so the multiplexer (the last core observer) would emit
  `editApplied`/`textChanged` BEFORE any replace hook runs — and today
  the clears run after the mutation, so a consumer never sees a folded-
  state mid-replace. Fix: the replace door sets a `replacing_` guard
  BEFORE the mutation; the multiplexer observer sees the guard and
  DEFERS its emission; the hooks run (every view's fold/wrap/caret/
  scroll state now reset, the meaningless whole-doc fold shift each
  view's pass just made is overwritten by its own hook — the same
  harmless-shift note the old comment carries); then the guard clears
  and the document emits its trio EXACTLY ONCE, in the v1.11 order,
  with the core's whole-doc delta as the payload. One event on the wire,
  zero stale-state windows, both orders pinned by count slots.
- **The diff doors' pointer-identity gates re-read, they do not move:**
  `setDiffDocuments` enforces the one-editor contract with raw pointer
  comparisons (`original->editor_` null and `modified->editor_ == this`,
  :2350-2352). Once a document carries a VIEW LIST those two lines read
  as "the original is view-free" and "this widget is a view of the
  modified document" — same rule, same refusals, the diff surface itself
  is otherwise untouched (knot 10). The `original must be STANDALONE`
  contract comment (:859-860) keeps its meaning under D2's
  consumer-owned shape: a document with a view elsewhere can never be a
  diff original, pinned by the existing refusal slots.
- Language/grammar, popups, options, theme, decorations, scroll,
  focus, IME preedit, find state, diff rows, fold toggles, wrap plans,
  geo caches, a11y: **stay per view** (the table below pins the few that
  become document-scoped: the modified flag — already — the undo history
  — already in the core — and the parse, which is D4).
- Tripwires (tst_codeeditor): the two-view ctor + `document()` identity
  both ways; text written in A reads identically through B's line doors
  and both `visibleLineTotal()`; a view dying keeps the document and the
  other view alive (safe order pinned); the consumer-owned doc shape
  (zero views → 1 → 2); `isModified`/`markSaved` are document-scoped
  across two views; per-view options/theme/readonly independence (A
  read-only, B writable); the signal-count and signal-ORDER slots.

D3 FOREIGN-EDIT RECONCILIATION (view) — the correctness core of the car:
today EVERY buffer mutation comes from the one view whose doors maintain
its own caret, so nothing in the view maps carets across a FOREIGN edit.
This machine makes each view reconcile state it did not author.
- **Origin tagging, view-side only (no core change beyond D1):** the
  document holds the "view currently mutating" pointer, set by a tiny
  RAII helper the view wraps its mutation groups with (`setText`/DnD/
  cut/delete/fan-out/undo/redo/applier/typing/insertTextAt/backspace-
  word-line/find-replace/replace-all/DnD-move — the ~14 groups listed
  above, plus the document-issued replace of D2). A view whose tag says
  "me" runs its god-lambda EXACTLY as today (the single-view case is
  byte-identical — that is the machine's headline tripwire, and the
  whole 547-slot suite is the tripwire); a tag saying "someone else"
  runs the mapping below instead of the self-maintained caret. A missed
  tag reads as a foreign edit → a double-shifted caret → the existing
  suite goes red, so the failure mode is LOUD, not silent.
- **The mapping algebra (one rule for caret, anchor, every extra caret
  slot and their selections, and every undo/redo MARK — the marks are
  CARET-stamped `UndoMark{caret, anchor, hasSelection, extras}` records
  of LINE/COL positions, so each position rides the SAME algebra
  THROUGH the offset conversion: resolve the TextPosition to an offset,
  map it, re-resolve to line/col in the post-op frame; mapped marks stay
  exact instead of rotting):**
  offsets STRICTLY AFTER the event's start shift by
  `inserted.length() - (end - start)`; offsets AT or BEFORE the start do
  not move; an offset (or a selection endpoint) INSIDE an eaten range
  clamps to the event's start; a selection wholly eaten becomes an empty
  selection at that clamp with the active end preserved as the identity.
  Caret LINE/COL fields re-resolve through `lineColAt(offset)` in the
  POST-op frame (the same conversion the self path uses) — a foreign
  delete of whole LINES can leave `caret_.line` past the end, which
  today only survives because `selRangeOf` clamps lazily (:5294); the
  re-resolve makes the state honest instead of lazily forgiven.
- **What does NOT move:** the view's scroll position and h-scroll/ambient
  extent (a foreign edit moves content under a viewport that stays put —
  honest, pinned, and the same stance the view already takes toward
  `docWidthPx_`, which no edit recomputes); fold state (the M13 sweep
  already runs per view for ANY event); wrap plans (same seam); the
  find/match set (`findDirty_` + the M6 re-scan self-heal already cover
  a foreign stream); server decorations (M5 sets are RE-FED by their
  owners, never shifted — the C1/C4/C5 staleness stance verbatim, now
  pinned across views); the diff rows (its own debounce already runs per
  view).
- **Signals:** a foreign caret shift does NOT emit `cursorMoved`/
  `selectionChanged` (the user did not move — and the hub's hover/popup
  taps ride those signals, so a foreign edit must not arm asks); the
  QAccessible cursor/selection events DO fire (an AT must follow the
  text). Pin both sides.
- **Popups:** any foreign edit CLOSES this view's open popups
  (completion/hover/signature/code-action) and drops its in-flight ask;
  an open signature/completion popup in B while A types is a stale
  anchor, not a partial truth.
- **Shared undo history (PLAN-pinned, made honest):** one log per buffer
  means Ctrl-Z in B can undo A's edit; coalescing chains and
  `beginEditGroup`/`endEditGroup` nesting are SHARED too, and
  `breakUndoCoalescing` — reached only through the `breakUndoChain`
  wrapper (:1354-1356), which is called from ELEVEN caret/selection
  motion sites (:885, :910, :1008, :1663, :8377, :8996, :9011, :9229,
  :9390, :9530, :9816) — freezes the SHARED chain, so B's mouse motion
  breaks A's typing chain into its own undo step. Recorded as the price
  of one history, not a bug to design around.
- **THE MARK-ALIGNMENT TRAP (the machine's sharpest edge, found in the
  inventory):** the mark bookkeeping is per view (`undoMarks_`/
  `lastPushSerial_`) but it is INDEX-ALIGNED with the buffer's group
  list, and `reconcileUndoMarks(pre)` runs ONLY inside the acting view's
  own edit paths (:1131/:1224/:1230/:1257/:1290/:1775/:1838/:5528/
  :5550/:5588/:5694/:5870/:5937/:5971 — every one a capture-then-
  reconcile pair around a mutation group). With a shared log, A's group
  push leaves B's stack one short and B's serial stale: the
  `Q_ASSERT(undoMarks_.size() == buffer_.undoDepth())` at :1321 fires on
  B's next self-edit (and in Release it silently misaligns, so
  `undoToMark` restores the WRONG caret state). THE RULE: every view
  reconciles on EVERY group the buffer pushes, foreign or not — a view
  that sees the serial bump without having authored the group appends a
  SYNTHESIZED mark built from its own D3-mapped pre-mutation carets, so
  the alignment invariant stays true for every view and the `Q_ASSERT`
  stays a real guard. Second half of the same knot: `undo()` gates on
  `!undoMarks_.isEmpty()` (:1721) — a per-view gate over a shared log —
  so a view that has never typed must still be allowed to undo; the gate
  reads as "no mark to restore" and the synthesized-mark rule makes it
  honest, pinned by the B-undoes-A slot.
- **DnD across two views of one document** is a first-class case, not an
  accident: the move marker carries the SOURCE editor's pointer id and
  `lastMoveSourceId_` guards the delete half, so a move-drag from A into
  B is the same-document move it already is across two editors, and the
  source view's caret/selection ride the foreign mapping. Cross-WIDGET
  copy stays byte-identical.
- Tripwires (tst_codeeditor): the mapping table for insert-at-caret /
  insert-before / insert-after / delete-through / wholly-eaten selection
  / multi-line paste / a whole-doc `setText` from the other view;
  multi-caret slots each mapping; a foreign delete of whole LINES leaving
  B's caret LINE valid (the `lineColAt` re-resolve, not the lazy
  :5294 clamp); undo/redo MARKS stay exact through a foreign burst (the
  LINE/COL stamp rides the offset conversion, so `undoToMark` restores
  the caret that was STAMPED, mapped); **every view's
  mark stack stays index-aligned through a foreign burst** (the :1321
  `Q_ASSERT` holds on BOTH views, and the mark B appends for A's group
  restores B's own mapped carets, not A's); `undo()` in a view that never
  typed undoes A's group once (the :1721 gate re-read); undo in B
  moving A's caret exactly like any foreign edit (and one undo step
  total); a foreign edit leaves scroll and server decorations untouched
  while fold/wrap DO shift; the no-`cursorMoved`/yes-a11y pair; the
  popup-close slot; the chain-break (mouse motion in B) and shared-group
  slots; a move-drag from A into B of the SAME document (the source
  half deletes once, both views' carets map); and the headline
  single-view byte-identical guard (a one-view editor's caret/marks/undo
  after every door, the tag path exercised, no mapping).

**D1–D3 BUILT 2026-11-22** (host ctest 7/7; `tst_codeeditor` runs 287
slots green + 2 pre-existing skips, i.e. the 277-slot pre-car suite + the
10 new two-view slots — the "547-slot" figure in the record above is
simply the wrong number): the origin tag landed as designed (23
`MutationAction` sites — the 22 capture/reconcile pairs plus the
`setPlainText` head), the self path
stayed byte-identical, and D3 added **zero core change beyond D1**. TWO
corrections to the record above, both found by the pins:
- **The algebra paragraph's offset conversion is frame-WRONG as
  literally written** ("resolve the TextPosition to an offset, map it,
  re-resolve" — at observer time the buffer has ALREADY mutated, so
  `offsetOf` speaks the POST-op frame while the bystander's positions
  were written in the PRE-op one; a foreign whole-line delete resolved
  the bystander's (2,2) to offset **2** and parked the caret at {0,0}).
  The built shape: `armForeignMirror` (at `beginAction`, BEFORE the
  action's first mutation — the one moment positions and buffer agree)
  snapshots the bystander's caret state as a `MirrorFrame` of OFFSETS,
  and those offsets ride the pure algebra across every event of the
  action; positions re-resolve through `lineColAt` only in a frame that
  is CURRENT (each event's post-op). `foreignLineDeleteLiftsBystanderCaretAbove`
  is the frame-trap tripwire.
- **Marks ride RAW — the "every MARK rides the SAME algebra" half is
  dropped.** Every mark entry is FRAME-PAIRED with its group slot
  (undoMarks_ = the frame as lived before the group applied, redoMarks_
  = the frame as lived when the matching undo was PRESSED) and the
  core's tape invariant lands a replay byte-BACK into that exact state,
  so mapping a mark through a replaying event restamps it in the wrong
  frame. Consequence for the move branch (a foreign undo pushes the
  group onto the bystander's redo branch): the ARRIVING mark is the arm
  snapshot (`foreignSnap_`, the frame this view lived at the press),
  never the leaving stack entry (the bystander's stale ARM frame); both
  directions symmetric. `bystanderRedoAfterForeignUndoRestoresFrame`
  pins it — it FAILED against the takeLast shape, a real bug the pins
  caught, not a pin-expectation slip. Diagnostic doors added:
  `CodeEditor::undoMarkDepth()`/`redoMarkDepth()` (public, additive;
  `CodeDocument::buffer()` stays private+friend-only, so tests read the
  mirrors through these).

D4 THE PARSE FOLLOWS THE DOCUMENT (view, one engine per buffer) — the
pre-decided knot's machine. D2/D3 deliberately keep one engine PER VIEW
(correct, 2× parse, the interim state recorded); this machine moves the
engine to the document and deletes the duplication.
- The document owns one `HighlightEngine` (view-internal, created
  lazily, attached to its OWN buffer as a core observer — the same
  mechanism the diff's chrome engine already borrowed by signal; once
  the core has a list, the engine rides the list directly and
  `watchDiffOriginal`'s `onEdit` relay DIES with it). Views borrow it:
  the paint path reads `spans`/`spansFor`/`foldsFull`/`lineStarts` from
  the document's engine, and the per-view geo cache/fold store/wrap
  plans stay exactly where they are. The borrow becomes an honest door:
  `CodeDocument` grows a view-internal parse accessor (a friend/private
  door like today's `noteEdit`, NOT public API), which kills the one
  place the view reaches into another document's private buffer
  (`beginDiffMode`'s `&diff_->originalDoc->buffer_` at :3417).
- **The engine keeps its own newline index.** `lineStarts_`
  (HighlightEngine.hpp:~330, shifted at its `onEdit` seam :700-709) is a
  SECOND index parallel to the core's car-0 lazy per-piece newline
  index; the shared engine keeps serving its own `lineStarts_` to every
  view and the two indexes are NOT merged (risk (e)'s no-core-temptation
  rule verbatim: car D does not touch the treap or the core index).
- **The viewport becomes a SET.** The engine's single
  `vpStart_`/`vpEnd_` window grows into per-slot windows keyed by an
  opaque view id (attach id at ctor, released in the dtor), and the
  adaptive policy scopes reparse+query to the UNION (a two-view split
  parses both halves and nothing else). Internals are unconstrained by
  the API rule, so this is engine-side, not a public door.
- **One grammar per buffer (the language knot, DECIDED):** language
  stays a VIEW door (`setLanguage`/`language()`/LanguageProperties stay
  where they are), but the door now drives the DOCUMENT's parse: setting
  it in ANY view re-points the shared parse and every view's ink follows
  it, LAST-WRITER-WINS. That is the fold-seam's one-provider rule read
  one level up: one buffer, one tree-sitter tree, no per-view grammar
  split (the mismatch bug the C1 record names). `language()` reports the
  document's parse language, so two views never disagree about what
  buffer they are looking at; each view keeps its OWN
  LanguageProperties rendering lookup, font and capture-role view of the
  SAME spans. **The diff view's original side** rides the ORIGINAL
  document's parse instead: the string door (`setDiffDocuments` with
  plain strings) creates the diff view's OWN lazy standalone doc, so the
  diff widget sets THAT document's parse language exactly as it sets
  `origHighlight_->setLanguage(language)` today (:3418); a
  CALLER-SUPPLIED original document (the non-owning pointer door,
  CodeEditor.hpp:880) may already have views of its own elsewhere, so
  the diff widget NEVER writes a language into a document it does not
  own — its chrome ink follows that document's parse, plain when unset
  (the no-clobber rule, the one-provider rule read sideways again).
  `origHighlight_` and the standalone-original special case collapse
  into the same mechanism, and `watchDiffOriginal`'s `onEdit` relay dies
  with the signal-fed shape.
- Tripwires: two views typing one keystroke → EXACTLY ONE reparse (a
  counted-refresh engine seam, the parse-count oracle the machine
  needs); both views' exact-span role tables (the `examples/*` fixtures
  the suite already asserts) come out of ONE engine and stay byte-equal
  across an A-typing burst; `setLanguage` in B repaints A's ink (last-
  writer-wins pinned) while A's own font/props survive; the diff view's
  original side still inks through the original doc's parse after
  `origHighlight_` is gone (the existing diff slots carry the oracle);
  viewport union — two views at opposite ends of a big doc parse BOTH
  halves (a state oracle on the coverage window, never a pixel);
  the grammar-registry reconcile (generation counter) still reaches the
  shared engine once, not once per view.

**D4 BUILT 2026-11-23** (host ctest 7/7; `tst_codeeditor` 291 slots green
+ the 2 pre-existing skips — the 287 from D3 + 4 new shared-parse slots;
the whole pre-D4 suite stayed the tripwire, and the two failures it
produced were real code bugs, not pin-expectation slips, see below):
built as designed, zero new public doors (the D2 attach ctor stays the
car's only widening). The document owns the lazy engine
(`CodeDocument::ensureParse` — created by the language door and NOTHING
else; attached to its own buffer, `reassertMuxLast` right after, so the
per-event order is [view passes in attach order, parse, mux]); the view
reads through the friend-only `parse()`/`existingParse()` pair (out-of-
line — CodeDocument stays forward-declared in the public header);
`origHighlight_`, its `beginDiffMode` creation, the `watchDiffOriginal`
`onEdit` relay and the paint's chrome-engine feed are ALL deleted — the
document's own core subscription replaced the whole signal-fed shape.
- **Engine doors moved to a viewport SET** (`setViewport(const void*
  key, start, end)` + `dropViewport`): per-surface windows, the union
  recomputed SYNCHRONOUSLY on every set/drop (the set is a handful of
  entries — a linear scan is the honest cost); the union is a BOUNDING
  BOX — coverage includes the gap between far-apart windows; parsing the
  per-window ranges separately is not on this car (the design record's
  loose "parses both halves and nothing else" phrase read exactly). A
  window can only ever GROW the union while every surface lives, so the
  engine's scoped parse/query window is monotone across alternating
  multi-view paints: at most ONE re-query per union growth, never the
  pre-D4 re-shrink flip-flop. `clearState` (language flip) deliberately
  KEEPS windows_ — a language change re-points the parse, not the set of
  viewing surfaces; every feed clamps into the CURRENT buffer, so a
  stale union can never parse garbage. `detachView` releases a dying
  view's entry; for a BORROW of a foreign document's parse (the diff
  chrome's window into the ORIGINAL's engine) detachView cannot reach —
  the release sites are `clearDiffDocuments` and the `~CodeEditor` diff
  block. Oracle doors added to the engine (internal seam, NOT API):
  `parseCount()` (the machine's counted refresh), `unionStart/End`,
  `covStart/End`, `viewportSurfaceCount`.
- **Language is document state, LAST-WRITER-WINS** through the unchanged
  view door: `setLanguage` forces the document's parse and re-resolves
  EVERY view's tab-stop override against its OWN per-view
  LanguageProperties map (the lookup re-keys live — a bystander with no
  entry for the new language falls back to the template, it does NOT
  inherit the other view's override). `language()` reads
  `existingParse` (empty = no parse = plain). No-clobber face pinned in
  the REWRITTEN `diffOriginalChromeSyntaxHighlight` (the old pin encoded
  the chrome's own engine — its failure was a mechanism change, the one
  legit pin rewrite of this machine): a caller-supplied original with no
  parse of its own inks PLAIN (and `beginDiffMode` never writes one);
  the same document, given a parse honestly by a view of its OWN (the D2
  attach ctor), inks the chrome through it — live edits ride the
  document's own subscription, and `clearDiffDocuments` keeps the
  foreign parse but drops the borrow window.
- **Two holes the pins caught** (both lazy-engine boundary bugs — the
  pre-D4 engine ALWAYS existed, so every "no parse yet" path is new
  territory): (1) `foldEndForLine` must NOT shortcut a parse-less
  document to -1 — the M13 indent fallback stays reachable (`revealAt-
  ScrollsPerModeAndUnfoldsFolds`, a grammar-less doc, failed and pinned
  the fix: the no-engine read is the no-GRAMMAR-captures read); (2)
  reading must never MATERIALIZE a parse — paint feeds and refreshes an
  EXISTING parse only, and the public `highlightSpans` door answers from
  `existingParse` (empty spans, the pre-D4 inactive-engine answer,
  without paying for an engine). `setLanguage` is the ONLY creator.
  Test-shape notes that fall out: feed text BEFORE naming the language
  (the engine's line index rides already-fed text, the M10 flow), and a
  never-painted stack view needs its FIRST paint before a reveal (the
  real scroller's cadence).
- Friend plumbing: `CodeDocument` is now befriended by the test class,
  and that names the trap — an unqualified `friend class TestCodeEditor;`
  inside `qmn::view` declares and befriends `qmn::view::TestCodeEditor`,
  NOT the global test class (the suite had NEVER leaned on friendship
  before D4, so the trap had never fired); the header forward-declares
  `::TestCodeEditor` at global scope and befriends it `::-qualified`.
- Tripwires shipped: `sharedParseOneReparseForTwoViews` (one parse pass
  for two grabs, byte-equal span tables, EXACTLY one counted reparse per
  foreign keystroke across both repaints, surface count 2→1 on view
  death), `sharedLanguageLastWriterWinsAndPropsStayPerView`,
  `viewportUnionCoversBothViewsAndShrinksOnDetach` (1600-line python
  > 16 Ki units; union/cov state oracles, never pixels),
  `registryRemapReachesSharedParseOnce` (a capture-role remap reaches
  the bystander's spans through the one engine, after only the OWNER
  painted).

D5 DOCUMENT-SCOPED LSP GLUE (glue + session + fakeserver) — the
registration, the syncer and the feeds become document-scoped, and the
paint fans out.
- **The VIEW JOIN rule (zero new glue doors):** `LspHub::openDocument
  (editor, uri, languageId, serverName = {})` (LspHub.hpp:115-117) when
  that uri is ALREADY registered and
  `editor->document()` IS the registered document → a VIEW JOIN: the
  registration's view list grows, its caret/popup/completion/mouse taps
  connect for the joining view, and NO second `didOpen`, NO second
  syncer and NO version-stream restart happens (the far-side frame count
  is the oracle). Same uri, DIFFERENT document → today's behavior stands
  byte-identical (release + re-open: the second claim replaces the first;
  two documents claiming one uri stays the app's bug to avoid). Feature
  doors need NOTHING: they already resolve through `editor->document()`
  → uri → the ONE syncer, so a hover asked on view B rides view A's
  mirror — the flush-before-ask rule keeps it honest whoever typed.
- **Paint fan-out:** every fold/hint/diagnostic write
  (`setFoldRanges`/`clearFoldRanges`/`setInlayHints`/`setDiagnostics`)
  goes to EVERY view of the registration, and so does the teardown
  (a client death or an unregistration clears folds/hints/pull marks in
  all views). The state tables stay per-URI (they already are) — the
  feed is document-scoped, the paint is per-view.
- **Teardown ownership:** the OWNER view's `destroyed()` releases the
  registration (today's rule, `editorAlive=false` and all) UNLESS a
  joined view survives — then the ownership MOVES to the next view (the
  `didOpen` stream is NOT re-opened, the syncer stays, the feeds stay
  armed, and the dead owner's fold/hint state dies with its widget);
  a non-owner view's death just removes it from the list (and its paint
  dies with its widget, no clear needed). Pin both directions.
- **ProjectSession alias rule:** the session keeps ONE entry per uri (the
  owner) — `openDocument(viewB, uri)` on a same-document second view is
  an idempotent TRUE that forwards the join to an attached hub, and
  `uriForEditor`/`editorForUri` resolve ANY view of a registered document
  by comparing `editor->document()` (the linear scan grows one pointer
  compare); the `squatter` pin (a DIFFERENT editor with a DIFFERENT
  document on a held uri) stays FALSE, pinned side by side with the new
  true. `closeDocument(anyView)` is the document's close (didClose +
  release) — one document, one close, recorded. DapHub resolves through
  the session, so a breakpoint asked from the second view lands on the
  same document state; the DAP DECORATION PAINT stays single-target (the
  resolved view), recorded as the honest divergence until car E revisits
  the DAP surface.
- Tripwires: tst_glue (no server EVER spawns there — the unclaimed-
  language shape): the session alias pair (join true / squatter false),
  `uriForEditor` both views, close-any-view semantics, the one-entry
  registry; tst_lsp (fakeserver, the far-side oracle): two views →
  exactly ONE `didOpen`, edits from A then B arrive in ONE stream in
  ORDER and in PRE-OP frames (the mirror echo proves it), the version
  stream is monotone across both views' typing, folds AND hints AND
  pull marks reach BOTH editors' doors, the owner-death handover keeps
  the `didOpen` and the feeds, a joined-view death keeps them too, and
  `saveDocument` from either view flushes the ONE syncer (the version
  pin).

**D5 BUILT 2026-11-23** (host ctest 7/7; `tst_lsp` 98 slots green = the 93
that walked in + 5 new, `tst_glue` 8 = 6 + 2 new; zero new public
doors — the D2 attach ctor stays the car's only widening, so the bindings'
three copies are untouched this machine; `tests/fakeserver/` needed NO
change, the far-side oracles the pins lean on were already built):
- **`Registration` grows `QList<CodeEditor*> views`** (owner ≡
  `views.first()`, the handover rule's invariant) and
  `syncerFor(editor)` scans `it->views.contains(editor)` instead of
  comparing one pointer. That single change is what makes EVERY feature
  door (`requestHover`/`completion`/`codeAction`/`willSave`…, `saveDocument`,
  `setPopupTriggers`/`popupTriggersEnabled`) answer for an alias view for
  free — they all resolve editor → document → uri → the ONE syncer.
- **A new `resolveUri` leg the join pin forced:** an EMPTY uri on a
  document the hub already registered resolves to that registration's KEY
  (the scan compares `editor->document()`), BEFORE the `documentUri`/
  `untitled:`-mint legs. Without it the second view of an untitled
  document forked a SECOND `didOpen` under a minted key — which is exactly
  the frame count the machine forbids, and it is the hub's own copy of the
  session's one-document-one-uri rule.
- **The JOIN branch** (`it->editor->document() == editor->document()`):
  view list grows, `connectViewTaps` wires the joiner's caret/accept/mouse
  taps + the `destroyed()` relay, and the three feeds re-arm with
  `authorityEdge=true` — the join is an OPEN EDGE, so the new view is
  painted folds/hints/pull marks WITHOUT any edit. Nothing touches the
  wire, and a view that already carries the document is an idempotent true
  (not even a re-arm). Ask counters are the single-writer proof: 2 asks
  per feed after the join (open edge + join edge), 3 after ONE edit in
  either view — never one ask per view.
- **One piece of new registration state:** the LAST push-published report
  (`published`/`hasPublished`). Folds/hints/pull catch a joiner up by
  RE-ASKING; `publishDiagnostics` has no ask to re-send, so the join
  replays the stored report onto the new view (the WHOLE array, empty
  included — a publish of `[]` is "no more problems" and the joiner
  deserves that same truth). Nothing else in the hub learned to remember.
- **Deaths, all three shapes pinned:** the OWNER's death hands over
  (`views.first()` becomes owner; the far-side `documentCount` stays 1 — a
  stray `didClose` would exit 2 and the door answers -1; the SAME syncer
  pointer and the SAME version number survive, the feeds never go mute and
  the anchor moves); a JOINED view's death is a plain removal (wire and
  the survivor's paints untouched); the LAST view's death releases with
  `editorAlive=false` (didClose, count 0, `clientForUri` null). The pins
  use the lifetime contract's legal extension (`document()->setParent(...)`
  before `delete owner`) so nothing leaks.
- **The popup story, told as designed:** popup-OWNER state (the `on` bit,
  the three debounces, the pending asks, `TriggerState::lastView`) stays
  ONE per document; popups stay PER VIEW, and the one that answers is the
  validated interaction anchor (`interactionView` checks `lastView`
  against the live view list, falls back to the owner). Typing keeps the
  document-scoped edit tap (the signal never names its author) and the
  popup still lands in the view that typed, because that view's own
  `cursorMoved` paired with the edit set the anchor first. Two recorded
  readings this machine had to settle: (1) a BYSTANDER's popup closing on
  another view's keystroke is car D's VIEW rule (the foreign-mutation pass,
  pinned in the D3 slots) — not the hub's fan-out, and the pin says so;
  (2) the hub's OWN dismissals (`setPopupTriggers(…, false)`, a document
  teardown with live views) close EVERY view's popups — the widened shape,
  recorded (a single-view release never dismissed a popup it did not own;
  leaving one showing an orphan the wire can no longer update is the worse
  story). The mouse no-refire pin is read SAME-view-only (one popup per
  view, so a second view dwelling at the same point owes its own), and the
  `workspaceConfiguration` push stays OWNER-only (the buffer is per-view —
  the owner speaks).
- **Session alias rule built** (`Entry{editor, views, languageId}`): one
  entry per uri; same editor + uri = idempotent true; a different editor
  whose `document()` IS the registered document = an ALIAS JOIN (the
  entry's `views` grows, an attached hub gets the same uri call, trigger
  re-arms, and `documentOpened` deliberately does NOT re-fire — a tab
  strip rides document-opened, not view-opened); a different DOCUMENT on a
  held uri keeps the squatter refusal; a document already registered under
  ANOTHER uri is the mirror-half refusal (one document, one uri).
  `uriForEditor` resolves through document identity, `closeDocument(any
  view)` is the document's close, owner death hands over, the last view's
  death drops the entry. `DapHub::editorForSourcePath` carries the
  recorded DAP divergence comment (a breakpoint ask resolves from either
  alias view, the door returns the OWNER, so gutter dots paint there only
  — DAP's decoration table has no per-uri fan-out door; alias paint is
  car E's question). SUPERSEDED at car E machine E1 (2026-11-24): that
  sentence records the 1.12.0 ship, the comment is RETIRED and the alias
  paint closed — see the E1 record below and the door is now
  `editorsForSourcePath` + `ProjectSession::editorsForUri`.
- Tripwires shipped: `hubViewJoinOpensOneDocumentAndStreamsEditsFromBoth
  Views` (one `didOpen`, one syncer, version 0 through the join, edits
  from BOTH views in ONE monotone stream, the server's own `saves` counter
  proves the save door crosses once from either view, any-view close = one
  `didClose` + both views unregistered + a second close is the silent
  no-op), `hubViewJoinFoldHintAndPullPaintBothViewsAndAskOncePerEdge`,
  `hubViewJoinPushDiagnosticsPaintBothViewsAndStayOnClose` (a published
  report is the document's trail: both views wear it, and a close never
  wipes it — the M8 stance widened to the view list, not changed),
  `hubViewHandoverKeepsWireFeedsAndMarksStanding`,
  `hubViewJoinPopupsFollowTheInteractingViewAndDisarmHidesBoth`;
  `tst_glue`'s `aliasViewSharesOneEntryAndAnyViewCloses` and
  `aliasHandoverWhenTheOwnerViewDies` (still NO server anywhere in that
  binary). Two expectation slips worth the record, both MINE re-spelling
  car C's far-side tables over a DIFFERENT fixture, the hub innocent both
  times: the pull marks' clamped end columns ride the MIRRORED line's
  length (line 1 is 7 units in `kFoldFixture`, 10 in `kPullFixture`), and
  the marker-named pull items are Error 0 — only the wire-noise pair
  carries Warning 1.
- Run early, recorded at the machine's head (the ritual repeats it at the
  close): the live probes are BOTH green through the surgery —
  `tools/probe_clangd.sh` PROBE-OK, 11 steps on clangd 23.1.5, and
  `tools/probe_dap.sh` PROBE-RITUAL-OK, both adapters agreed. The hub's
  paint pair is the part of D5 a real server would feel, and nothing moved.

D6 THE CLOSE RITUAL + the docs — the public surface is ONE ctor, so the
wheel side stays honest with almost no code: the typesystem grows
`remove="all"` for `CodeEditor(qmn::view::CodeDocument*, QObject*)` (an
explicit honest absence — Python cannot share a document yet, because
the consumer-owned `CodeDocument()` ctor stays REMOVED for the wheel
too; opening it is a lifetime-pin question for a later car, recorded,
not a code blocker), the THREE-copies lists gain NOTHING (no new bound
type — the D2 rule check), and the `--codegen` rejected log must gain
NOTHING qmn-specific beyond that honest removal + private/Qt noise (the
car C baseline re-pinned, per risk 2). Then: both package literals to
1.12.0 in ONE commit (`QMN_GLUE_VERSION` stays 1.0.0 unless the shelf
itself breaks — D5 widens it additively), the container `--wheel`
rebuild + smoke + parity, pydemo's fourth literal + a headless green
run, ctest 7/7 three times over, the two probes (clangd + dap) still
PROBE-OK at the car's head — the LSP surgery touches the hub's paint
pair, so a probe regression here is cheap to catch and expensive to
carry — CHANGELOG/README/AGENTS records (the "one editor per document"
sentence gets REWRITTEN, not amended, at every place it is a contract:
`CodeDocument.hpp:22` ("owns the single core observer slot"), `:28`
("one buffer, one observer slot"), `:41-47` (the attached-vs-standalone
v1 clause) and `CodeEditor.hpp:854-855` (the diff-mode restatement),
plus AGENTS's same sentence), the stale comment the design pass found
and D6 fixes in passing (`CodeEditor.hpp:869-871` still claims
soft wrap is inert inside diff mode while the `DiffState` doc at
CodeEditor.cpp:64-73 says the knob is LIVE — car B's slip), and the
commit/tag/push asks stay fresh per step.

Pinned knot table (the decisions this record makes, so no machine
re-litigates them):
1. Attach at CTOR only (`buffer_` is a reference); no attach/detach door,
   no pointer-conversion churn.
2. The document must OUTLIVE its views (contract + tst pin), and a
   consumer-owned document is the app's object; the single-view
   editor-parented shape stays byte-identical.
3. The document's multiplexer rides the LAST core-observer slot
   (re-asserted whenever any observer lands on the buffer — attach or
   parse) → the v1.11 signal order is byte-identical for one view and
   every view is reconciled before any signal.
4. One mutation, one EditEvent, N per-view passes, N bookkeepings on a
   replace, and the replace's signals are DEFERRED past the hooks (the
   double-mutation and the stale-window traps both pinned by counts).
5. Caret/selection per view (PLAN-pinned) + the offset-only mapping
   algebra, origin-tagged view-side; single-view paths byte-identical.
6. Foreign edits are silent to `cursorMoved`/`selectionChanged` and loud
   to a11y; they close popups; they re-feed, never shift, decorations.
7. One shared undo log per buffer, shared coalescing/groups/breaks, and
   per-view mark stacks kept index-ALIGNED by the synthesized-mark rule
   (every view reconciles every group, foreign included, and the :1321
   Q_ASSERT stays load-bearing); the modified flag/document replace stay
   document-scoped (already).
8. One parse per buffer, one grammar per buffer LAST-WRITER-WINS, one
   viewport SET (union), per-view geo/fold/wrap/ink props; the diff
   original side rides its own document's parse and `origHighlight_`
   dies.
9. One registration/`didOpen`/syncer/version stream per uri; a
   same-document second view JOINS; paint fans out to every view; the
   registration's ownership hands over; the session keeps one entry per
   uri and resolves every view of a document; DAP paint stays single-
   target (recorded divergence for car E).
10. `setDiffDocuments` (two docs, one widget) is NOT touched by the
    surgery — its pointer-identity refusal gates re-read as view-list
    gates (same rule, same refusals), and D4 removes the chrome engine
    it used to own and gives it the document-parse door instead.

Risks: **(a) lifetime** — a shared document dying before its views is
UB, and nothing enforces it; mitigation is the ctor-time attach, the
recorded contract and a tst slot for the safe order (the diff view's
editor-owned `diffStandaloneOriginal_` never gains a view, pinned).
**(b) the origin tags** — ~14 mutation groups must be tagged; a missed
tag double-shifts a caret and the existing 547-slot suite is the
tripwire. **(c) the ordering flip** — a signal consumer that read view
state during `editApplied` used to see a half-reconciled view in NO
case (the order is preserved), so any red here means the last-slot rule
broke; the ORDER slot is the guard. **(d) D4's viewport union** — the
adaptive policy was measured for ONE window; the union may re-scope a
reparse (the recorded budgets stay, the counted-refresh tripwire is
vacuous-pass style). **(e) core temptation** — only the observer list
lands in core; the newline index, the undo log and the treap stay as car
0 left them.

DoD: ctest 7/7 (three clean rounds); tst_textbuffer + the D1 slots;
tst_codeeditor + the two-view slots of D2/D3/D4; tst_glue + the session
alias slots; tst_lsp + the fakeserver fan-out slots; `--codegen` audit
== the pinned set; the wheel half green at 1.12.0; both live probes
PROBE-OK at the head; the `CodeDocument.hpp` header contract, AGENTS,
README and CHANGELOG records written; the car closes at 1.12.0 and car
E (wheel-2) is the open car next.

**D6 BUILT + CAR D CLOSED 2026-11-23** — the docs/wheel half, then the
ritual. What the car's last machine actually was:
- **The doc audit came FIRST and it shrank D6's list**: the four
  `CodeDocument.hpp`/`CodeEditor.hpp` sentences the design record named
  ("owns the single core observer slot", "one buffer, one observer slot",
  the attached-vs-standalone v1 clause, the diff-mode restatement) were
  ALREADY rewritten at D2, when the attach ctor and the OUTLIVE contract
  moved into the headers. Two real catches survived the audit:
  `CodeEditor.hpp`'s diff block still said "(the one editor per document
  contract untouched)" — car D REPLACED that rule, so the block now says
  the modified document is an ordinary document that may carry other
  views, while the DIFF STATE stays per-view and the standalone original
  stays the borrowed window M10 made it — and the same block claimed
  **soft wrap is inert inside diff mode**, contradicting the `DiffState`
  doc in the `.cpp` (the knob is LIVE, each side wraps at its own window).
  The stale claim was car B's slip, not car D's; both sentences now carry
  the weighted formula. AGENTS/README/CHANGELOG got the car: AGENTS's
  current-state line + data-model conventions carry the two new contract
  bullets (ONE document MANY views + the lifetime rule; DOCUMENT-scoped
  glue with the JOIN/HANDOVER rules and the three recorded divergences),
  and README's perf row was RE-MEASURED, not re-asserted (its ~5 ms
  `setText` / ~7 µs rows were the v1-freeze readings; this runner prints
  ~9 ms / ~11 µs/op — the same shape car 0 recorded).
- **The wheel half, one line of surface**: the typesystem grows
  `remove="all"` for the attach ctor — an honest absence, since Python has
  no consumer-owned document to attach (the standalone `CodeDocument()`
  ctor stays removed) and a garbage-collected owner would decide the
  OUTLIVE contract badly; the door stays open in C++ only. The
  THREE-copies lists gained NOTHING (no new bound type — the D2 check
  held). `--codegen` at the bumped head: the three model checks all report
  OK (class model, typesystem, function modifications — the last one is
  what proves the new `remove="all"` rule matches a REAL door instead of a
  typo'd signature), and the rejected log's delta against the 1.11.0
  baseline is
  exactly 11 qmn entries, every one a PRIVATE seam whose type is
  deliberately unbound (`HighlightEngine*` returns on `CodeDocument::
  existingParse`/`ensureParse` and `CodeEditor::parse`/`existingParse`/
  `diffOriginalParse`, `const TextBuffer::EditEvent&` params on
  `emitEditTrio` and `reconcileForeignEdit`, and four `LspHub` internals
  that speak `QMap<…>::const_iterator` or `qmn::lsp::DocumentSyncer*`),
  and one RENAME (`CodeDocument::noteEdit` → `emitEditTrio`, which is why
  the log shows one entry GONE). The previously-dropped PUBLIC glue
  surface is byte-identical between the two logs (the AGENTS inventory of
  `std::function`- and `qmn::lsp`-typed doors), and the four NEW
  `qmn::glue` entries are all PRIVATE `LspHub` helpers — a private seam
  dropping is not a Python-visible change, which is why the THREE-copies
  lists stayed untouched.
- **The wheel-honesty probe** (a container against the REPAIRED 1.12.0
  wheel, repo off `sys.path`) pinned the absence at the wheel, not just in
  the XML: `CodeEditor(document)` is a `TypeError` naming only
  `(parent=None)`, `CodeDocument()` is a `NotImplementedError`
  ("cannot be instantiated"), and the door set is otherwise byte-intact —
  both `setDiffDocuments` overloads, the fold/decoration/grammar doors,
  `LspHub`/`ProjectSession`/`ServerSpec`, the `Monaco` shim, one
  `libQt6Core` and one `libQt6Network` in `/proc/self/maps`.
- **The bench A/B, with two traps worth their own lines**: a first attempt
  built both cores by hand and read 55 µs/op for HEAD AND for the car — hand
  flags without `-DQT_NO_DEBUG` (and `-fPIC` without
  `-mno-direct-extern-access`) are a DIFFERENT BUILD, not a regression, and
  the same wrong include path can pair one tree's header with another's TU
  and segfault the bench. Built like the release (both archives from the
  CMake Release recipe, the same bench TU, four interleaved runs): the
  pre-car-D core mean **11.0 µs/op**, the car D core mean **10.9 µs/op**,
  `nodes=29973` on both — the LIST costs nothing. And the absolute number
  is not a baseline: the same v1.11.0 source read 7.2 µs/op in an earlier
  hand-invoked run of this session, which is why README's row now carries
  the day it was measured instead of a bare number.
- **The ritual, all green at the head**: the two package literals
  1.11.0 → 1.12.0 (`QMN_GLUE_VERSION` stays 1.0.0 — the shelf widened
  additively), the container `--wheel` rebuilt/repaired/smoke-green/
  parity-green (28 `text_changed` announcements), pydemo's fourth literal
  re-pointed and its headless run green, the C++ packaging smoke (install
  + `examples/consumer`: both smoke binaries build against the installed
  1.12.0 package), ctest 7/7 in three rounds (99-101 s each), and the
  live probes re-run at the head: `tools/probe_clangd.sh` PROBE-OK, 11
  steps on clangd 23.1.5, and `tools/probe_dap.sh` PROBE-RITUAL-OK, both
  adapters agreed.
- **Car D CLOSED at 1.12.0.** Car E (wheel-2) is the open car, and it
  inherits one named question from this one: DAP's breakpoint paint lands
  on the OWNER view only (`DapHub::editorForSourcePath`), because DAP's
  decoration feed has no per-uri fan-out door — alias paint is E's to
  answer, and E is also where the glue drop inventory finally gets read
  against the logs: the "16 glue drops" the G3 audit named was the NAME of
  a set, never a line count — the rejected log actually carried 35 glue
  lines at 1.12.0 (34 `LspHub` + 1 `ProjectSession`, 17 of them public
  doors) plus 9 on `DapHub`; E4's paragraph is the count record.

### Car E — wheel-2 (DAP across + the answer routes)

The audit set the G3 audit named — its "16" was a SET NAME, never a line
count: read against the archived logs the real figure was 35 glue lines at
1.12.0, 9 more on `DapHub` (E4's paragraph is the count record) — and DAP
joins the shelf crossing:
`DapHub` (its doors were shiboken-shaped from day one for exactly this)
+ the nested plain-Qt payload records + the `showMessageRequest`-style
ANSWER ROUTES the audit left on the C++ side — the route MUST speak a
SIGNAL plus a plain-typed answer door (the recorded Shiboken fact:
Python cannot emit a C++ signal, and `std::function` params drop
silently). The three-copies rule (typesystem / bindings CMake / the
codegen-CLI list) grows AGAIN, the `--codegen` rejected-log audit is
mandatory (the 1.6.1 and 1.7.0 drift traps), and the "16-drop baseline"
wording in AGENTS is REWRITTEN to whatever the honest drop set is —
EXACTLY what the log shows, no silent change. `setTransportFactory` and friends
stay C++-only honest absences. Wheel smoke grows the one-Qt proof.

#### Car E design record (written at the car start, 2026-11-24)

FIVE machines, each green before the next opens. Version rhythm: the car closes
at **1.13.0** (additive minor) and the SHELF bumps its own literal 1.0.0 →
**1.1.0** — the G3 wheel record named that bump for exactly this shape
("signal-relay feature doors added to the SHELF (additive, shelf semver minor
1.1.0)"), and since G3 the shelf's semver is Python-visible, so semver proper
applies: additive growth = MINOR. The `src/glue/CMakeLists.txt:33-36` wording
("bumps ONLY when the shelf itself breaks") is pre-crossing and E5 rewrites it.
Machine letters restart at E1. **Name collision, recorded:** PLAN already owns
an `E1`/`E2`/`E3` trio at :271-325 (the Gate-1.5 M7/M9/M13 sections), and
top-risks #3's "Treat E1→E2 as one mapping core" means THOSE; every E-number
below means "car E machine N".

Code facts the design rides (read 2026-11-24, all verified in code): `DapHub`'s
doors really are Shiboken-shaped already — D4's claim ("every ANSWER route is a
SIGNAL and every payload is a plain Qt type", DapHub.hpp:48-49) reads TRUE
against the public surface: the ctor plus FIFTEEN doors (:98-164 —
`setTransportFactory`, `attachProject`, `project`, `startDebugging(QString,
QStringList, QJsonObject, QString)`, `stopDebugging`, `terminateDebugging`,
`isDebugging`, `isReady`, `adapterCapabilities`, `configurationDone`,
`request(QString, QJsonValue)`, `client`, `setBreakpoints(CodeEditor*,
QVector<int>)`, `requestedBreakpoints`, `breakpointMap`→`QMap<int,int>`) —
THIRTEEN of the fifteen cross, plus the ctor (the LspHub precedent: a PUBLIC
`DapHub(QObject* parent = nullptr)`, the app builds and owns it); only two
cannot: `setTransportFactory` (`std::function`) and `client()`
(`qmn::dap::DapClient*`, the `syncerFor` drop-by-type-absence precedent). The
nine signals (:167-187) all carry plain Qt payloads:
`QString`/`int`/`QJsonObject`/`QJsonValue`. On the container question the wheel
has one precedent and one blank: `QVector<int>` ALREADY crosses (the M5 gutter
doors `setBreakpointLines`/`breakpointLines`, CodeEditor.hpp:385-386 — neither
appears in the rejected log, so they wrapped since M5); `QMap<int,int>` has NO
precedent anywhere in the bound set (no bound header carries a map), and
neither does a container of QObject pointers, so the codegen run decides THOSE
two shapes, not this record. The wheel carries ZERO DAP type today (grep `dap`
over `bindings/`: nothing in the typesystem, the CMake `HEADERS`/`_generated`
lists, the `--codegen` CLI, the smoke or the shim), and `_qmn` already absorbs
the DAP layer — `target_link_libraries(_qmn PRIVATE qmn_glue)`
(bindings/CMakeLists.txt:140) over `qmn_glue`'s PUBLIC `qmn_dap` link
(src/glue/CMakeLists.txt:21); `DapHub.hpp` is already an INSTALLED glue header
(:40) and the shelf's first source entry (:12). `ApplyReport`
(LspHub.hpp:387-392) is plain Qt (`bool`/`int`/`int`/`QStringList`) with NO
value-type entry, and the applier family carries a defaulted
`qmn::lsp::LspClient*` tail (:393-414); the serving-client guard is ONE line —
`if (servingClient && client != servingClient)` (LspHub.cpp:3068) — so a null
tail means the gate is OFF, not on. The answer routes each own half a route:
`serverShowMessageRequest`'s comment names its way back ("the app answers
through clientForSpec(spec)->respondShowMessageRequest(id, item)") and
tst_lsp's `showMessageRequestFirstAnswerWinsAndNullDefaultFollows` (:3768)
takes it at :3808, with the fakeserver's `MSGREQ-OK`/`MSGREQ-NULL-OK` markers
(:3821/:3851) as far-side oracle; on the DAP side `dapRequest` relays the whole
request and the answer doors are `DapClient::respond(id, body)` /
`respondError(id, code, message, data)` (DapClient.hpp:133-134 — plain Qt AND
already `bool`, while the two LSP client doors are `void` — the asymmetry E3's
one widening below the shelf settles), which tst_dap's
`dapReverseRelayHonestDefaultAndGlueFirstTurn` (:1270) rides at :1286 while
dapfake's `reverse` mode self-audits that answer (success:true + `body.ok`,
main.cpp:292-308 — any lie exits 2). The generic-signal precedent is PLAN's own
car-4 ruling: ONE generic `dapEvent` and ONE generic `dapRequest` because
"per-event signals would scale binding cost with the spec". The nine
`FeatureHandler` doors' ONLY in-tree users are tst_lsp
(:2920/:2964/:3013/:3444) and `tools/probe_clangd.cpp`
(:185/:206/:247/:292/:407) — ZERO call sites in `src/app` (VERIFIED by grep),
so S2's mirror needs no feature path, and this car adds none without the
showcase losing anything. The bequeathed alias-paint question is one comment
(DapHub.cpp:434-440: "this door returns the OWNER view — so the gutter dots
paint there, not in every alias view. Unlike the LSP feeds, DAP's decoration
table has no per-uri fan-out door to widen"), while
`ProjectSession::Entry::views` already carries "EVERY live view over the one
document" (ProjectSession.hpp:134-141) and the only public door is the
OWNER-only `editorForUri` (:119). DapHub's paint sites are six:
`setBreakpointLines` (:587), `setDiagnostics` (:599), `setPosition` (:701),
`setHighlightedLines` (:704), `setInlayHints` (:803) and the teardown pair
(:810-811), with `stopEditor_` the single band owner (:705/:749/:809) and
`clearAllFeeds` re-resolving per uri (:836-846).

Stub reconciliation (the pre-existing car-E stub named things the code
refuses, and the record says so rather than quietly dropping them):
(a) it USED to open "The G3 audit's 16 silent drops shrink" and promise
the "16-drop baseline in AGENTS is REWRITTEN" — the stub is rewritten in
place at E5's close commit (it never reached git history), because that
baseline was never a line budget (the real counts, read from the archived
logs: 26 glue lines at 1.10.0, 31 at 1.11.0, 35 at 1.12.0, of which 17 are
public doors), so the rewrite is FIGURE-honest and the genuine shrink is
`DapHub` crossing with 2 public drops on the run that ships (its block is
9 log lines: those 2 + 6 private-seam bookkeeping + `tr`), NOT a bulk
bridging of the LspHub family (E4 names what stays);
(b) its "the nested plain-Qt payload records" — `DapHub` has NO public nested
record: both its structs (`BrEntry` :190, `BoundSource` :198) sit under
`private:` (:189), so the binding grows ZERO value-types (unlike the LspHub's
`ServerSpec`) and the three-copies growth is one `object-type` + one header +
one `_generated` TU name. The stub's other promises ride verbatim: the answer
routes get a SIGNAL plus a plain-typed door (the SIGNAL halves exist already —
E3 adds only the doors), the three copies grow again and the `--codegen` audit
is mandatory, `setTransportFactory` stays an honest C++-only absence, and the
smoke's one-Qt proof re-pins (`_smoke_checks.py:142` Core, :225 Network — the
helper dedups on the mapped PATH, so "one" means one on-disk file, already the
truth since G3, nothing to fix there).

E1 THE DAP FEEDS FAN OUT OVER THE VIEW LIST (glue + one additive ProjectSession
door; pure C++ — the wheel does not move yet) — the bequeathed question
ANSWERED, not deferred, and placed FIRST on purpose: binding `DapHub` (E2)
freezes what Python sees, so the alias behavior must be right BEFORE the door
list crosses. `ProjectSession` grows `QList<qmn::view::CodeEditor*>
editorsForUri(const QString& uri) const` — the sibling of `editorForUri`: EVERY
live view, OWNER first, attach order, car D's handover already re-keys it; the
door is additive and stays C++-only by intent (its container-of-QObject-pointer
either wraps or lands in E2's re-pinned log — the log decides, the record
follows). `DapHub`'s `BoundSource::editor` becomes `views` (a
`QList<QPointer<CodeEditor>>` LAST-KNOWN list, re-resolved through the session
whenever the session answers — the same "nothing is cached from the map" rule
as today), and `stopEditor_` becomes the list it always meant to be
(`stopViews_`). Pinned semantics:
- The band (`setHighlightedLines`), the value hints (`setInlayHints`), the
  gutter dots (`setBreakpointLines`) and the dap diagnostics (`setDiagnostics`)
  land on EVERY live view of the document. The hint MATH runs ONCE per stop
  (the word scan rides document text, not view state) and the SAME hint list
  feeds every view — N feeds, not N scans.
- The CARET door (`setPosition`, DapHub.cpp:701) rides the OWNER view ONLY,
  recorded as a divergence with its reason: caret/selection is per-view state
  and a stop must not yank the caret of a view the user is typing in; the owner
  is where the debug action came from, and after a handover the next view owns
  the caret.
- The single-writer teardown rule (`setInlayHints({})`, :811) is unchanged, run
  per view. `handleScopes`/`handleVariables` take the list (private seams; they
  drop from the log as private noise, not as a Python-visible change).
- `BoundSource::editConn` stays exactly ONE connection per uri onto the
  DOCUMENT's `textChanged` (document-scoped since car D): a second view's
  `setBreakpoints` re-anchors it onto the same document (same identity, still
  one connection) and NEVER doubles it — a doubled connection would double-send
  `setBreakpoints`, and dapfake's `breakpoints` mode exits 2 on wire drift, so
  the far side is the oracle.
Tripwires (tst_dap, `QTEST_MAIN` over REAL editors, the D3 shape): two views of
one document opened under one uri (the alias join is car D's rule, walked in
tst_glue/tst_dap already) — dots AND dap diagnostics read back through BOTH
editors' decoration doors after an answered `setBreakpoints` (no pixels, state
only); a stopped feed lands band + hints on both views and the caret on the
owner only; a JOINED view dying mid-stop keeps the survivor's feed intact
(handover), the LAST view's death clears the store; the debounce resend burst
still arrives as EXACTLY TWO completed `setBreakpoints` calls (the setup push +
the one resend): dapfake's `disconnect` arm is the FLOOR — it exits 2 unless at
least two arrived, so it proves the resend landed (main.cpp:441-444) — while a
doubled connection showing up as THREE is a NEAR-side count, and the machine
pins that floor and that ceiling honestly on each side. One MORE leg the
design did not name but the resolution order needs: a THIRD view joins AFTER
the last feed (the store never saw it) and the NEXT feed — a `breakpoint`
EVENT, which costs no push of its own — paints it too; that is the
session-answers-first half of `liveViews` pinned as behavior, not as plumbing
(the store-list fallback would leave that gutter blind). CARET correction,
made by the machine that rides it (E1's re-read, not the car-start record's
first claim): the single-view caret pin DOES already exist —
`dapHubStoppedFeedPaintsStackAndValueHints` reads `ed.position()` (line 2 /
col 5 of the stopped frame) at tst_dap.cpp:1605-1606; my car-start grep
looked for "cursor" and the pin spells it `position()`, so the "no pin
today" sentence was FALSE. What E1 actually ADDS is the two-view OWNER-ONLY
pin (the stop moves the OWNER's caret and leaves the joined view's caret
exactly where its user left it) plus the handover pin (after the owner dies,
the SURVIVOR's caret rides the next stop). The `editorForSourcePath` CAR-D
DIVERGENCE comment is RETIRED by this machine (a machine owns its own
comments) and AGENTS's divergence bullet gets rewritten in the same commit
(recorded divergences die in the machine that kills them; the car-D CHANGELOG
and close-record sentences stay — they recorded what shipped at 1.12.0).

E2 `DAPHUB` CROSSES THE WHEEL (the three-copies rule grows — and one
`src/dap`/`src/lsp` capture-order defect that the new smoke leg CAUGHT and
this machine KILLED, paragraph "FOUND AND KILLED" below, so "bindings" is not
the whole of it) —
the typesystem's `<namespace-type name="glue">` grows `<object-type
name="DapHub">` + its `<include file-name="glue/DapHub.hpp">`;
`bindings/CMakeLists.txt` grows `HEADERS` (after the two glue headers,
:122-123) and `_generated` (after the four glue TU names, :89-92) with the
PREDICTED `qmn_glue_daphub_wrapper.cpp` — PREDICTED from the pattern (the
namespace TU `qmn_glue_wrapper.cpp` already exists, and DapHub adds no
value-type, so exactly ONE new TU), CONFIRMED against a `--codegen` file list
BEFORE any compiling — the script ALREADY prints that list (`find /tmp/gen
-type f | sort`, build_in_container.sh:54), so the ritual costs one read, not
new machinery (the 1.6.1 "specified but not defined" configure error and the
1.7.0 "clean configure, no build, `undefined symbol: init_qmn_glue_…` at
import" trap are both killed by that confirmation, and the G3 comment at CMake
:83-88 is the record of it); `build_in_container.sh --codegen`'s
hand-reproduced header list (:48-51, the glue pair on :51) grows the same
header. The shim grows `DapHub = _ext.qmn.glue.DapHub` + an `__all__` entry + a
paragraph in the docstring that lists the honest absences (it is where the G3
"plain objects the app builds and owns" text lives). No new record type, no new
Qt module, no link change (the absorption already rides the shelf).
Pin-the-reality knots, decided by the RUN, never assumed: (a) the two container
crossings — `QVector<int>`↔`list` is PRECEDENTED (the M5 gutter doors, see the
code facts) so it is a RE-PIN that the DapHub breakpoints read back as the same
list, while `QMap<int,int>`↔`dict` is the genuinely new shape, expected to ride
PySide 6.12's generic container conversion; if the log rejects either, the fix
is a typesystem `container-type` / `convert-to-python-object` entry on the
DapHub type, NOT a door change. RUN FACT (the 1.12.0-era `--codegen` run for
this machine, and the smoke that exercises them): NEITHER was rejected —
`QVector<int>` reads back as the same `list` and `breakpointMap` answers the
empty `dict`, and NO container entry was needed; (b) whether `editorsForUri`
wraps or drops — RUN FACT: it WRAPS (the door never appears in the rejected
list, so `QList<CodeEditor*>` and its `CodeEditor*` elements cross), and the
smoke CALLS it, because a wrapped door whose return-element conversion never
runs is still unproven. The honest Python shape is a ONE-element list, and the
reason is worth saying in the same breath as car D's rule: a two-view JOIN
needs the attach ctor `CodeEditor(CodeDocument*, QWidget*)`, which stays
`remove="all"` (car D's lifetime-pin question), so Python cannot build a
joined pair until a later car opens that door; (c) `client()` and
`setTransportFactory` must be ABSENT (drop-by-type-absence, the G3 convention:
NO `remove` rules, so the log stays a live oracle of drift) — RUN FACT: exactly
those two public doors are in the log, and the smoke's `hasattr` loop asserts
them absent; (d) the new DapHub PRIVATE seams land in the log as private noise
— they are not Python-visible changes and the count separates them from the
public set: the DapHub block of the log is NINE lines, six of them private
bookkeeping (`handleScopes`, `handleStackTrace`, `handleVariables`,
`liveViews`, `boundForUri`, `findBound`) plus `tr` noise, and only the two
public doors above are crossings-that-never-happened. The TU-name prediction is
CONFIRMED the same run: `qmn_glue_daphub_wrapper.cpp`/`.h` in the file list,
exactly ONE new TU. Order
honesty, said plainly: at THIS machine the answer doors (E3) do not exist yet,
so E2's log is the shelf's shape WITHOUT them; E4's run is the one that carries
the doors across and the one whose numbers E5 accounts, and nothing shipped is
affected because the wheel THAT SHIPS is built at E5 — while E2's own DoD still
demands the repaired-wheel smoke+parity proof, so an INTERIM 1.12.0-version
wheel is built here too (named in the DoD paragraph below; E5's close replaces
it). Smoke
(the shared `_smoke_checks.py` leg, BOTH drivers — no adapter ever RUNS: the
container has no lldb-dap/gdb, the tst_glue NO-SERVER discipline rides, and the
one spawn the leg makes is REFUSED at execve, so it is a death, never a
session;
build `qmn.DapHub()`; `setBreakpoints` on a Python editor whose document has NO
uri answers `False` (the identity rule — `resolveEditorUri` takes the
DOCUMENT's uri first, so no session is even needed, DapHub.cpp:323-335 with the
door at :357); after `editor.document().setDocumentUri(...)` (the CodeDocument
door, CodeDocument.hpp:167 — the smoke already walks this exact door at
_smoke_checks.py:105) it answers `True`, `requestedBreakpoints` reads back the
SAME list (the `QVector<int>` pin) and `breakpointMap` reads back a dict (empty
before any answered reply — the `QMap<int,int>` empty case, pinned not
assumed); `attachProject` + `project()` round-trip the Python `ProjectSession`
(the non-owning QPointer crosses back, the hub/session precedent); all nine
signals exist as PySide attributes and connect; `startDebugging` against a
nonexistent program answers `True` (an async spawn is not yet a verdict) and
the REFUSAL then lands as `sessionEnded("transport never opened: StartFailed:
<Qt errorString>")` — pinned as OUR prefix plus a NON-EMPTY Qt tail (the Qt
text is version-dependent and does not name the program), with
`sessionStarted` never firing and `isDebugging()` back to `False`;
`stopDebugging`/`isDebugging`/
`isReady`/`adapterCapabilities` all answer honestly with no session (`{}`
before the handshake); and `client`/`setTransportFactory` do NOT exist
(`hasattr` probes — the G3 honest-absence loop grows), and the fan-out door
`editorsForUri` is CALLED (its `QList<CodeEditor*>` crossing, one element, the
reason it cannot be more named above). The one-Qt proof grows:
DAP must add NO second `libQt6Core` and no NEW module (the `.so` already needs
QtNetwork through protocol) — if `/proc/self/maps` shows anything else, an
auditwheel exclude moved. RUN FACT: the leg measures a REAL before/after diff
of the `/libQt6*` lines across the whole DAP block, and the delta is `[]` on
both drivers (build tree and repaired wheel). Test-authoring trap the leg hit
first, worth recording because it blurs the very thing it measures: pumping the
spawn verdict with `PySide6.QtTest` loads `libQt6Test.so.6` INSIDE the
measured window, and the delta then reports the test's own import — the pump
uses stdlib `time.sleep`.

FOUND AND KILLED at this machine (why the heading no longer says "bindings
only"): the new spawn-FAILURE leg refused to pass, and the refusal was a real
defect, not a bad pin. `Transport::transportError`'s FIRST slot is RpcClient's
own `onTransportError` (connected in its ctor), whose `markGone()` emits
`transportGone` SYNCHRONOUSLY — so `onGone()` runs NESTED INSIDE that
`transportError` emission, at THAT signal's slot order. Both clients connected
their `lastTransportIssue_` capture BELOW the `new RpcClient(...)` line, so the
capture was the SECOND slot and every ProcessTransport StartFailed built its
reason from an EMPTY `lastTransportIssue_`: `transport never opened: ` with a
bare tail. The comment at both sites claimed the opposite ("Connected BEFORE
transport->start(): the StartFailed error fires synchronously inside start()
and must already be captured") — true about `start()`, useless about SLOT
order, and the DAP path is not even synchronous there: `start()` returned true
and the verdict arrived later as `QProcess::errorOccurred`. Why no test ever
saw it: the only existing pins on these strings asserted NON-EMPTY (`tst_dap`'s
crash slot: `QVERIFY(!reason.isEmpty())` — the bare prefix satisfies that) or
asserted state and spawn count and never read the string at all (`tst_lsp`'s
bad-program slot). It started to matter the moment E2 made the reason
PYTHON-visible as `qmn.DapHub.sessionEnded`. E2 killed it: the same 3-line move
in `src/dap/DapClient.cpp` and `src/lsp/LspClient.cpp` (the capture connect
goes ABOVE the `new RpcClient` construction; both layers are C++-only, no wire
change, no public door touched), plus the missing `ServerDied` case in
`DapClient::errorKindName` — the LspClient twin already named it, the DAP
switch fell through to `Unknown`, and the most common adapter death of all
read `transport closed: Unknown: process exited with code 7`. Both clients were
fixed together on purpose: leaving the LSP twin broken would have made two
libraries behave differently under one identical comment. Pins, owned by this
machine: `tst_dap` gains
`dapHubSpawnRefusalReasonCarriesTheTransportIssue` (NO adapter involved —
execve refuses, nothing spawns, the no-spawn rule stands — prefix pin,
non-empty-tail pin, never-Ready-so-never-`sessionStarted`, no stderr, and the
post-death doors answer honestly), `tst_dap`'s crash slot trades its vacuous
`!isEmpty()` for the exact string `transport closed: ServerDied: process exited
with code 7`, `tst_lsp`'s `lspBadProgramPathFailsWithNoRestartLoop` grows the
same prefix + tail pins, and the wheel smoke pins the same shape end-to-end
through `qmn.DapHub`. Both halves of the pin are deliberate: the
`errorKindName` prefix is OUR stable vocabulary, the Qt errorString behind it is
not.
DoD: `--codegen` clean + its file list confirms every
`_generated` name; build-tree smoke AND repaired-wheel smoke + qtmonaco parity
green; the rejected log captured as an INTERIM baseline — E4's run, which wraps
the E3 doors too, is the log E5 accounts against, and the delta between the two
is named by E4's run (it also answers `answerRequestError`'s defaulted tail).
MET at this machine (2026-11-25 runs): the two drivers and the parity test are
green in both shapes (build tree, and the repaired wheel installed into a
scratch prefix with the repo off `sys.path`); the interim codegen log is
`/tmp/opencode/codegen_e2.log` (scratch, not in the repo). One thing this
machine did that the close ritual must not forget: proving the repaired-wheel
half meant BUILDING a wheel here, so `dist/` now holds
`qmn_native-1.12.0-cp310-abi3-linux_x86_64.whl` and `dist/repaired/` the
repaired `…-manylinux_2_34_x86_64.whl` — both still at the PRE-bump 1.12.0
version, and both are interim artifacts the E5 close replaces (the 1.9.0 drift
lesson is exactly this: a stale wheel in `dist/repaired/` plus a pydemo path-dep
that spells a gone version). Because that rebuild REPLACED the 1.12.0 wheel
pydemo's path-dep points at, `pydemo`'s headless run was re-greened here too
(`uv run --offline main.py --exit-after-ms 400`, exit 0) after refreshing the
gitignored `pydemo/uv.lock` — uv stores the wheel's hash, so a rebuilt wheel at
the same path makes a stale lock FAIL to install, not merely warn.

E3 THE ANSWER ROUTES GET THEIR PLAIN-TYPED DOORS (glue + tst_lsp/tst_dap legs;
pure C++ — the far side is the oracle) — this is the half the G3 record left
written-but-unbridged — "the route MUST speak a SIGNAL plus a plain-typed
answer door" (the car-E stub, :3682-3684) and the G3 record's half of the same
story: "its ANSWER route (`clientForSpec()->respond...`) does not: the
LspClient default answers for Python apps; documented, not bridged"
(:1655-1656). Decided here, from the code: - **The client-layer doors are
ALREADY plain Qt, but they are VOID** — `respondApplyEdit(QJsonValue id, bool
applied)` (LspClient.hpp:112) and `respondShowMessageRequest(QJsonValue id,
QJsonValue actionItem)` (:118-119) both `return;` early on a dead session and
otherwise throw away `session_->rpc->respond(...)`'s bool;
`DapClient::respond`/`respondError` (DapClient.hpp:133-134) ALREADY return
bool. So a SHELF door that speaks the truth needs exactly ONE widening below
the shelf: `respondShowMessageRequest` grows `bool` (`return
session_->rpc->respond(...)`; the null-session early return becomes `return
false`). That is an `src/lsp/` internal, NOT the frozen view/glue surface — the
layer is C++-only and never wrapped — and it is source-compatible for every
existing caller, which all discard the value (`LspHub.cpp:3210`'s applier,
tst_lsp:1574/:3808; VERIFIED: no `&LspClient::respond*` connect-by-pointer
anywhere). `respondApplyEdit` stays `void`: its only caller is the hub's own
applier, which self-answers, and E3 adds no applyEdit twin. What the shelf adds
is THREE doors, no new record type: `bool
LspHub::answerShowMessageRequest(const QString& specName, const QJsonValue& id,
const QJsonValue& actionItem)`, and on `DapHub` `bool answerRequest(const
QJsonValue& id, const QJsonValue& body)` plus `bool answerRequestError(const
QJsonValue& id, int code, const QString& message, const QJsonValue& data =
{})`. Every parameter is the same type family the G3 run already shipped across
(`QString`/`QJsonValue`/`int`/`bool`). - **The LSP door is spec-named, not
uri-named** — and that is a wire fact, not a taste: `window/showMessageRequest`
is a SERVER→client request, so only the wire that asked can carry the answer,
and the hub's relay signal already hands out the spec name
(`serverShowMessageRequest(specName, id, params)`, LspHub.hpp:456 as it
reads after this machine). The
door consumes exactly what the signal emits, resolves through `specEntry`
(LspHub.hpp:474 — CORRECTED at the run: the door resolves through the
lazy-start pin's READ side, `clientForSpec`, the relay's own way back, and
`specEntry` was deliberately NOT used: it CREATES and lazy-STARTS a spec it
only wants to reply to, and an answer door that can spawn a server is its own
bug class. The FAILED-entry case stays honest either way — a failed client
has no `session_` (LspClient.cpp:175 nulls it at teardown), and both respond
doors guard on `!session_`, so the door answers false) and forwards to that
client's respond door. A uri-keyed
variant would be a door that can answer the WRONG server. - **`applyEdit` gets
NO twin — recorded decision with its reason.** The shelf's applier answers that
request itself, always: `LspHub.cpp:3210` (`client->respondApplyEdit(id,
report.applied) // the truth, either way`), and `RpcClient`'s erase-once guard
(`openIncoming_.erase` inside `respond`/`respondError`, RpcClient.cpp:204-221)
makes a SECOND answer to one id physically impossible. A Python door that can
never win is worse than an honest absence, and the report the hub hands its C++
caller instead (`ApplyReport`, LspHub.hpp:387-392) stays a type the wheel never
carries — E4's drop accounting pins why. `respondApplyEdit` keeps its `void`
signature: the widening lands only where a bool route actually exists. -
**First-answer-wins now binds the SHELF route too, and no new policy is
minted** (AGENTS's ask answered in the open): the client-layer half is settled
— `dapReverseRelayHonestDefaultAndGlueFirstTurn` (tst_dap:1270, answers at
:1286) on the DAP side,
`showMessageRequestFirstAnswerWinsAndNullDefaultFollows` (tst_lsp:3768, answers
at :3808) on the LSP side — and the mechanism already enforces it one layer
down: `openIncoming_` registration happens BEFORE the handler runs
(RpcClient.cpp:401/:425/:432) and erase-once refuses the second. The hub doors
inherit it; the shelf adds no re-answer bookkeeping. - **The DAP id is the
request's `seq`** — `dapRequest(QJsonObject)` relays the whole request frame,
and the answer doors take the `seq` value out of it. A stale id never reaches
the codec: `RpcClient::respond` looks the id up in `openIncoming_` first and
answers false on an unknown or already-answered one, and only the surviving
frame goes to `DapCodec::buildResponse` (the codec's `baseResponse` re-read
reads that same registered frame, it is not a second lookup). Tripwires,
far-side first: tst_lsp grows the hub-door version of the two
`showMessageRequest` legs it already owns (:3768 onward — the
`MSGREQ-OK`/`MSGREQ-NULL-OK` markers stay the oracle, picked out of the
server's own `actions` array) PLUS a second-answer leg that pins the widened
bool near-side (`True` on the first answer, `False` on the second — the very
refusal `RpcClient::respond` already makes, whose comment reads
"unknown/already-answered: double answers are never sent") while its far side
sees exactly ONE answer frame; tst_dap grows a DapHub-driven reverse leg that
reuses dapfake's `reverse` mode UNCHANGED (its self-audit already validates
request_seq match, `success:true` and `body.ok`, and exits 2 on a lie,
main.cpp:292-308; `runInTerminal` keeps the shelf's honest default and
`progressStart` stays the client-layer static shelf — a hub leg must not
disturb either) plus an `answerRequestError` leg, whose envelope shape is
dapfake-audited through `DapCodec::buildErrorResponse` (DapCodec.cpp:66-86: the
whole error TABLE merges into `error`, so `code`→`error.id` and
`message`→`error.format`). No new dapfake mode is planned — if the run finds
one is needed, the close record says so rather than pretending.
MET at this machine (2026-11-25 runs): the three doors landed exactly as
specified, no new record type, and the ONE widening below the shelf is the
`void`→`bool` on `LspClient::respondShowMessageRequest` (declaration now
LspClient.hpp:122, the comment block above it carrying the reason for the
widening). Two things the run DECIDED beyond the stub, both from the code:
- **The `specEntry` sentence above is corrected in place** (the lazy-start
  trap — the door resolves through `clientForSpec`, the read side). A test
  pins the consequence: `showMessageRequestAnswerDoorRefusalsHaveNoSideEffects`
  calls the door with a NEVER-STARTED spec name and `clientForSpec` still
  reads `nullptr` for that name immediately afterwards — an answer door that
  spawns is caught red-handed, not just commented away (the same phantom
  call repeats mid-relay and still refuses).
- **No new dapfake mode was added, but the `reverse` mode's arms GREW — that
  is the sentence this paragraph owed the reader.** The stub said the tst_dap
  legs reuse the mode "UNCHANGED"; the run found step 1 (`startDebugging`)
  could not witness BOTH answer shapes, because the D2 slot's
  success:true/body.ok and the client layer's honest
  `error{id:0, format:"not handled: …"}` default were the only two spellings
  the arm knew, and an app-answered ERROR from the hub door would have read
  exactly like the default's refusal. The fix is a DISCRIMINATOR, not a mode:
  only the shelf door can put `error.id == 9001` on this wire (the client
  default invents `id:0` and the static shelf never sees this request), so
  the step-1 arm now accepts either shape and audits the error TABLE when it
  sees 9001 — the door's message in `error.format` and the OBJECT-data merge
  (`appId:"daphub-door"`, `DapCodec::buildErrorResponse`, DapCodec.cpp:66-86,
  read at this run) landing as members of the `error` table itself. The 9001
  branch sits FIRST and the original success:true/body.ok checks follow it
  verbatim (the tst-side D2 slot itself is untouched and stays green). A
  second dapfake growth came with it: `disconnect` in `reverse`
  mode now EXITS 2 if the battery never reached step 2 (main.cpp:489-496) —
  an early client exit silently skipping the answer legs would have made the
  mode's whole purpose vacuous.

Tripwires shipped (far side first, all read out of the code after the run):
tst_lsp's `showMessageRequestFirstAnswerWinsAndNullDefaultFollows` (now
:3785) grew the shelf-door block — answering INSIDE the relay through
`hub.answerShowMessageRequest`, pinning the widened bool near-side (`True`
first answer, `False` second) while the far side still sees exactly one
accepted answer (`MSGREQ-OK`, and no `MSGREQ-NULL-OK`), so the second frame
provably never travelled — and the new slot
`showMessageRequestAnswerDoorRefusalsHaveNoSideEffects` (:3947) pins the
refusal half: an unknown id answers false WITHOUT burning the real request (the Null default still answers it,
`MSGREQ-NULL-OK` arrives, the session stands). tst_dap's no-session sweep
(`dapHubRefusesEverythingWithoutAnAdapter`) grew both DAP answer doors
reading `false` with no wire at all — no local failure frame is invented —
and two new slots drive the reverse battery at the SHELF layer:
`dapHubAnswerDoorWinsTheReverseRaceAndTheShelfStands` (id = the relayed
frame's own `seq`; first answer wins, second refused; `runInTerminal` stays
the client-layer default's leg, `progressStart` stays the static shelf and
never reaches the relay — the D2 pin, proven one layer up; dapfake's exit 0
is the far-side "that is exactly the answer set I promised") and
`dapHubErrorDoorTravelsWholeErrorTable` (the 9001 leg: dapfake validates the
envelope end-to-end; the post-error success-shaped re-answer reads false and
writes nothing; and an in-envelope failure is NOT a death — `isDebugging()`
stands). One more shape decision lives in the code, not above it: the DAP
answer doors carry NO lifecycle state gate (unlike the forward `request`
door) — an answer is judged by `openIncoming_`, and inventing a
`kErrNotRunning`-shaped frame for a reverse answer would be a wire lie; the
`!client_` guard is the only near-side filter. The fakeserver's MSGREQ arm
comment was updated to say the answer may ride either door (markers
byte-identical — the far side cannot tell the doors apart, which is the
point). `answerRequestError`'s defaulted tail waits for E4's codegen log, as
the paragraph above promised. Runs: full ctest 7/7 green (lsp 73.52 s, dap
18.92 s, total 101.83 s), both new tst_dap slots green standalone, both
showMessageRequest slots green standalone.

E4 THE ANSWER ROUTES CROSS, AND THE LIVE DAP WHEEL LEG IS RUN (bindings + the
drop-inventory accounting + the manual live ritual) — the doors E3 added are
public and plain-typed, so the codegen run MUST wrap them: the load-bearing
direction of the audit flips here. A NEW public plain-typed door that shows up
in `mjb_rejected_functions.log` is a REAL regression, and that check is the
only automatic tripwire this car gets on the wrappability rule. The smoke grows
a shape leg for the routes (no adapter is ever spawned in the container —
lldb-dap/gdb are not there and the tst_glue NO-SERVER discipline rides):
`hasattr` probes prove the three new doors and the nine `DapHub` signals exist;
`hub.answerRequest(4242, {"ok": True})` on a hub with no session answers
`False`, and `hub.answerShowMessageRequest("nope", 1, {})` answers `False`
(both doors return false on an unknown id/spec — the honest near-side answer
with no wire at all). The G3 smoke leg's own comment ("The hub relays cross as
ordinary PySide signals (the answer route `clientForSpec()->respond...` is
C++-only - documented)", `_smoke_checks.py:224-226`) is exactly the sentence E4
turns into a real probe, and it gets rewritten in the same machine (a machine
owns its own comments). The WIRE truth of the routes lives in C++ (far-side
markers), the same split G3 shipped for the shelf — the record says it, it is
not implied. **And because the whole point of the car is "DAP across the
wheel", the manual live ritual is part of this machine, not a nice-to-have**: a
scratch Python script (NOT CI, NOT the smoke) driving `qmn.DapHub` against the
REAL adapters `tools/probe_dap.sh` uses (log:52-53 — `lldb-dap` FIRST, then
`gdb -i=dap`), pinning `sessionStarted` → `setBreakpoints` → answered reply →
`debugStopped` → `stopDebugging`, read out of the live wire. The recorded
numbers belong to the close record, and a leg that cannot run is written as
"did not run", never as a pass. Drop-inventory accounting (the DoD the AGENTS
rewrite rides, every figure read out of the archived logs, not derived): the
1.12.0 run's rejected log carries **35 glue-wide drop lines, not 16** — 34 on
`LspHub` (17 public doors + one `tr` line + 16 more lines that are private
seams and their rejections: the struct-carrier noise
`SpecClient`/`TriggerState`/`FoldFeed`/`HintFeed`/ `PullDiagFeed`, the
`QMap::const_iterator` returns of
`registrationAt`/`interactionView`/`hidePopupsEverywhere`, `connectViewTaps`,
`featureGate`, `pullModeClient`, `wireDocumentPosition`, `wirePosition`) and 1
on `ProjectSession` (`tr`). The count GREW with the shelf, machine by machine:
the 1.10.0 log has 26 (25 + 1) and the 1.11.0 log 31 (30 + 1), and at 1.10.0
only EIGHT public doors carried `FeatureHandler` — car C's
`requestSignatureHelp` is the ninth. No baseline ever counted the private
lines, and AGENTS's sentence named the halves wrong. The two `tr` lines
(log:281-282) are NOT hub signals: they are the static `tr()` every Q_OBJECT
class carries, rejected by the generator's own bundled system rule — the log
prints that rule verbatim (`matches class "^.*$" and "^tr$"`), and no `tr` rule
exists anywhere in `bindings/*.xml` (VERIFIED) — so they are counted separately
from the 17, never as a lost door. The VERIFIED public 17, by name:
`setTransportFactory`, `syncerFor`, `clientForUri`, `clientForSpec`, the eight
`request*` doors
(`Hover`/`Definition`/`References`/`Completion`/`SignatureHelp`/
`CodeActions`/`Formatting`/`Rename`), `resolveCompletionItem`, and the four
`ApplyReport`-returning appliers (`applyWorkspaceEdit`, `applyCodeAction`,
`applyReplyEdit`, `applyTextEditList`). So the AGENTS sentence is wrong twice
over: the callback family is NINE doors (eight `request*` +
`resolveCompletionItem`, all carrying `FeatureHandler`), and the appliers do
NOT drop on "the defaulted `LspClient*` tail" — all five apply lines (the four
public ones plus the private `applyDecoded`, log:759-763) report the SAME
reason: `unmatched return type 'qmn::glue::LspHub::ApplyReport': Cannot find
type entry`. One typesystem `value-type` entry would carry all five, which is
exactly why adding it is a DECISION, not an oversight to fix on the way:
`ApplyReport` stays unbound this car, because the wheel has no door that
returns it to Python in any shape the wheel needs — the applier runs HUB-side
on a server-primed `workspace/applyEdit` and reports refusals through the
`applyEditRefused` signal instead (LspHub.cpp:3210 answers with the truth). The
nine feature doors and the applier family stay C++-only honest absences, in the
same voice as the `set_lsp_header` line: zero call sites anywhere in `src/app`
(VERIFIED by grep — the only users are tst_lsp at :2920/:2964/:3013/:3444 and
`tools/probe_clangd.cpp` at :185/:206/:247/:292/:407), and the wheel's user
gets completion/hover/signature-help popups from the HUB's own taps, never from
an app-driven feature door. G3's other deferred half stays deferred for the
same reason: no generic feature door is added, so `RpcClient::Reply` never gets
a door to carry it and never becomes a `value-type` (PLAN:1652-1654). What
genuinely shrinks is the shelf's crossing cost, and the number the record
carries instead of the 16-sentence it replaces: `DapHub` crosses with **exactly
2 drops** (`setTransportFactory`, `client()`) plus the generic `tr` line: the
run that ships is E4's, and by then the answer doors already exist as
plain-typed members, so nothing in the wheel depends on the E2-then-E3 order
(the wheel THAT SHIPS is built once, at E5 — E2 built an interim 1.12.0-version
wheel to prove its own repaired-wheel DoD, and E5's close build replaces it, the
same drift class the 1.9.0 audit named). That is the sentence AGENTS should own,
and
the new log must show it. One new signature shape that run must also answer:
`answerRequestError`'s defaulted tail (`const QJsonValue& data = {}`, mirroring
`DapClient::respondError`, DapClient.hpp:134-135) — the log decides whether a
Python-visible overload exists; if it reports the tail, the fix is an explicit
two-arity pair on the SHELF door (still plain-typed, still one class), never a
`remove` rule.

The stale figure's other homes, and what E5 did with each: the number 16
lived in PLAN at car B's close record, car C's pinned-expectation paragraph,
car C's CLOSED append record, car D's close paragraph (forward-looking half),
the car-E stub's opening lines, and the Gate-3 risk-2 line — and in AGENTS.
Read against the logs, "16 drops" was never a line budget — it was the NAME
of a set, and the car-B and car-C audits were SET-DIFFS ("that baseline plus
exactly `requestSignatureHelp`, nothing else"), which is exactly why they read
as true while the line count grew 26 → 31 → 35 underneath them. So the three
HISTORICAL shipped records keep their words (they recorded set-diffs
honestly, and rewriting a shipped close record is its own dishonesty) while
the FORWARD-LOOKING sentences — car D's close paragraph, the car-E stub
opening, the risk-2 line — were rewritten IN PLACE at E5's close commit (none
of those three had ever reached git history), plus AGENTS, all pointing here
for the figures.
MET at this machine (2026-11-25 runs): the flipped audit ran BOTH ways and
held. The `--codegen` run (exit 0, log `/tmp/opencode/codegen_e4.log`,
scratch) shows **no rejection line for any of E3's three doors** — they all
crossed as ordinary wrapped members — and the glue-class drop set is
BYTE-IDENTICAL to the 1.12.0 baseline: a diff of the two logs' `qmn::glue::`
lines is EMPTY (34 `LspHub` + 1 `ProjectSession` + 9 `DapHub`, the DapHub
block still its six private-seam bookkeeping lines + `tr` + `setTransportFactory`
+ `client()`). No new `_generated` TU (the glue file list is unchanged) and no
three-copies edit, m7's precedent holding: plain-Qt-typed doors on an
ALREADY-bound class. The defaulted-tail question this paragraph posed got its
answer from the SMOKE, not the log: the log never mentioned the door, and the
plain 3-arity `answerRequestError(4242, 0, "msg")` call works from Python —
Shiboken carried the default itself, so the pre-authorized "explicit
two-arity pair" fix was NOT triggered and no shelf overload exists. Smoke legs
shipped (in `_smoke_checks.py`, growing E2's sections in place): the G3 relay
sentence rewritten to the crossed-answer-route truth plus
`answerShowMessageRequest` False on an unknown spec AND on a
registered-but-never-started spec (the lazy-start read-side half is pinned in
C++ by tst_lsp's `showMessageRequestAnswerDoorRefusalsHaveNoSideEffects`; the
Python side cannot see `clientForSpec`, dropped — the smoke pins SHAPE, never
wire); the no-wire `answerRequest`/`answerRequestError` False legs; and a
DEAD-session leg on E2's spawn-refusal corpse — the hub does NOT reset
`client_` at session end (only the next `startDebugging` replaces it,
DapHub.cpp:123), so that leg's False provably comes from the client's
`!session_` guard one layer down, read through the wheel. Container runs:
full pipeline EXIT=0 (build-tree smoke + qtmonaco parity green, Qt delta
`[]`), `--wheel` EXIT=0 (the interim 1.12.0 wheel REBUILT with the doors and
the grown smoke, repaired, then smoke + parity against the repaired wheel
with the repo off `sys.path`, Qt delta `[]`; `dist/repaired/` again holds an
interim wheel E5 must replace — the recorded drift class, and pydemo's venv
had to re-hash `uv.lock` for the third time for exactly that reason).
THE LIVE DAP WHEEL LEG RAN, both adapters, host-side through the pydemo venv
(no new install — PySide6 + the wheel path-dep were already there), scratch
script `/tmp/opencode/dap_wheel_ritual.py` (logs `e4_ritual_lldb.log`,
`e4_ritual_gdb.log`): PLAN's five anchors on the live wire, lldb-dap FIRST —
Ready with **28 caps fields**, `setBreakpoints [4]` answered with
`breakpointMap {4: 4}` and the verified dot at model line 4, `debugStopped
(thread 2751115, "breakpoint")`, the hub's caret feed agreeing at line 4,
`stopDebugging` riding `sessionEnded("terminated")` — and gdb -i=dap SECOND:
**26 caps fields**, `{4: 4}`, thread 1, `"breakpoint"`, caret 4,
`sessionEnded("stopped")`. WHEEL-DAP-RITUAL-OK, exit 0, twice. Two honest
printings the record keeps: NEITHER live adapter relayed a single reverse
request that session (`dapRequest` fired zero times both runs — the answer
doors' LIVE exercise therefore did not happen; their far-side audit stays
dapfake's, in C++, and the wheel-side legs pin only the refusal shapes — the
pinned five anchors never asked for a reverse leg and none was faked), and
the first lldb-dap attempt died in the SCRATCH script's own slot bug
(`sessionStarted` takes NO args; `list.append` crashed as a swallowed PySide
slot exception) — no repo code involved, the fixed script is what both OK
runs used. The ctest half of this machine is the E3 run's (no C++ changed
after the 7/7 run: 101.83 s); E4 touched only the smoke file and this record.

E5 THE CLOSE RITUAL (both wheels + the shelf literal + the record half) — the
full car-D close list, plus the half the 1.9.0 close forgot: bump BOTH package
literals to **1.13.0** (`CMakeLists.txt` + `pyproject.toml`) in one commit,
bump `QMN_GLUE_VERSION` to **1.1.0** and rewrite its comment (the "bumps ONLY
when the shelf itself breaks" wording is pre-crossing: since G3 a shelf break
is wheel-visible, so additive growth is a minor bump); `ninja -C build` +
`ctest` **7/7**; the packaging smoke (`cmake --install` + `examples/consumer` —
its glue TU grows the DapHub door read so the INSTALLED shelf is proven, the G1
rule); rebuild the wheel in the container (`--codegen` clean + the confirmed
file list, build-tree smoke, `auditwheel repair`, repaired-wheel smoke +
qtmonaco parity with the repo off `sys.path`); bump the pydemo path-dep to the
new wheel and run the headless green pydemo (`QT_QPA_PLATFORM=offscreen uv run
main.py --exit-after-ms …`) — that run is what catches a resolver drift, and
pydemo grows NO new door this car (the `--lsp`/`--dap` mirror doors are S2's);
re-run the live probes whose ground this car touched: `tools/probe_dap.sh`
against BOTH adapters (the ritual car 4 made mandatory, and E1 changed the
breakpoint paint it pins), and
`tools/probe_clangd.sh` as a REGRESSION guard only — its steps exercise none
of the new answer door, so the fakeserver markers stay that door's only wire
proof and the close record says so; the clangd step count gets re-read from
the run, not restated from AGENTS. Then update README/CHANGELOG/AGENTS (the
drop baseline, the alias-paint divergence being retired, the "one document,
many views" DAP bullet; the bench-hygiene paragraph rides unchanged) AND the
car-E-facing 16-figures PLAN itself carries forward — car D's close
paragraph, this car's own stub opening and the Gate-3 risk-2 line get
rewritten in the same commit, E4's paragraph being the record of the
real counts;
annotated tag `v1.13.0`, push main + tag — fresh ask before each out-of-tree
step.
MET at this machine (2026-11-25 close): the full ritual ran green. ctest 7/7
at the BUMPED head (101.70 s; `lsp` 73.46, `dap` 18.94). The packaging smoke
grew as this paragraph promised — `glue_smoke.cpp` now READS the three E3
answer doors through the INSTALLED shelf, and the LspHub leg re-asserts
`clientForSpec("clangd") == nullptr` right after the answer-door call (the
installed shelf's answer door does not spawn clangd either): both consumer
binaries green, no server and no adapter spawned. The container trio:
`--codegen` exit 0 (the drop set again 34 `LspHub` + 1 `ProjectSession` + 9
`DapHub`, ZERO rejection lines for the three doors, and the wrapper-TU file
list byte-identical to E4's run), the no-flag full pipeline exit 0 (build-tree
smoke + qtmonaco parity, Qt delta `[]`), and `--wheel` exit 0 — the shipping
wheel is `qmn_native-1.13.0-cp310-abi3-manylinux_2_34_x86_64.whl`,
rebuilt/repaired/smoke-green/parity-green with the repo off `sys.path`.
pydemo's fourth literal re-pointed to the 1.13.0 wheel, its lock re-resolved
(the wheel-hash trap bit AGAIN at exactly this bump — refresh the lock after
any rebuild), headless run exit 0, and pydemo grew NO new door this car (the
`--lsp`/`--dap` mirror doors are S2's). Live probes re-run at the head:
`tools/probe_dap.sh` PROBE-RITUAL-OK, 7 steps both adapters agreed (lldb-dap
**28** caps fields, gdb **26** — the same cap counts E4's wheel ritual
printed, C++ and Python reading the same adapters), and `tools/probe_clangd.sh`
PROBE-OK, **11 steps** on clangd 23.1.5, re-read from the run not restated —
and NONE of clangd's eleven steps exercises the answer door, exactly as this
paragraph predicted, so the fakeserver's `MSGREQ`/`MSGREQ-NULL-OK` markers
stay that door's only live-wire proof. E4's live-wheel legs ran against the
INTERIM wheel (1.12.0-spelled, carrying all of car E's code); the shipping
1.13.0 wheel carries the same crossing surface and the close trio above is
what proves it. `QMN_GLUE_VERSION` rode 1.0.0 → 1.1.0 with its comment
rewritten at the bump site (the first shelf bump ever — car D's close kept
1.0.0 deliberately). **CAR E CLOSED at 1.13.0**, as ONE commit (owner's call:
this car's design record never reached git history, so the record, the
machine run records, the code and the close ride a single commit — car D's
two-commit shape not repeated) plus the annotated tag. Car S1 (qmn-demo grows
into the live showcase) is the open car next.

### Car S1 — qmn-demo grows into the live showcase

The demo finally speaks every surface it can reach: a diff door (open
two tabs / two files through `setDiffDocuments` + the F7/F8 nav the
chords already carry), a grammar door (`loadGrammar` through a dialog +
language rebinding), a DAP CONTROLS leg (continue/step/stop when the hub
is alive — the status bar already speaks every shelf signal), and
`--tour` (the pin table above). tst_demo grows a slot per new door
(dapfake spawn allowed — the recorded exception; clangd legs stay
spawn-free). The 15-knobs settings surface and the `--lsp`/`--dap` door
shapes ride unchanged.

**S1 DESIGN RECORD (owner-reviewed 2026-11-25; machines below are build order).**
The exploration before the record corrected three points of the stub above —
recorded here because they change the machines:

- **F7/F8 were never chords anywhere.** `nextChange()/previousChange()` are
  M10 DOORS; the "the F7/F8 nav the chords already carry" phrasing spoke the
  CHANGELOG's Monaco-parity naming (the `nextChange/previousChange` pair IS
  F7/F8 in the qtmonaco/Monaco world, and `nextChange`'s own comment says
  so), but no key handler in the view or the app mentions F7/F8 (grep-verified
  at 1.13.0). S1 ADDS the chord pair to the view's key-press switch (the
  fold/zoom chord-table precedent, M13/M17) — additive, no new door. A bare
  F7 today falls to the switch's default and is swallowed silently
  (function keys carry no printable text, so the insert arm never sees them).
- **The diff door's "two tabs" shape is the STRING door's shape.** The
  pointer door refuses an original carrying ANY views (the zero-view gate,
  `setDiffDocuments`, CodeEditor.cpp:2672) — and every demo tab's document
  is editor-attached — so the honest demo shape (owner's call): `--diff A B`
  opens THREE tabs — plain A, plain B, and a third DIFF tab built through
  the string door (its own document IS the modified side, caret space =
  modified), FOCUS ON THE DIFF TAB. Pins ride the diff tab.
- **The DAP control route is C++-only at 1.13.0** — wheel-probed, not
  assumed: `DapHub::request`/`client()` drop by type absence and
  `dapfake steps` answers ONLY `continue` (+`terminate`); a `next` frame
  exits it 2. EVERYTHING ELSE the showcase reaches already crosses the
  wheel (live 1.13.0 wheel probe: `highlightSpans`, `setDiffDocuments`,
  `nextChange/previousChange`, `isDiffMode`, `loadGrammar`,
  `registerGrammar`, `grammarAddress`, `setCaptureRole`, and the whole
  `DapHub` control face EXCEPT the request/client pair). S2's door-for-door
  mirror therefore needs typed control doors — see S1-3.
  (The pydemo CLI is ALREADY behind on `--lsp/--dap` — that catch-up is
  S2's committed flag list from its stub, NOT pulled into S1.)

Owner decisions (2026-11-25): typed control doors ON THE HUB (the shelf
grows Python-visible this car); three-tab diff shape with diff-tab focus;
tour pins EXACT on a frozen built-in corpus; dapfake grows the step arm.

### Machine S1-1 — the diff door (view chord + demo door + `--diff`)

- **View**: the F7 / Shift+F7 pair (Monaco's spellings; the record's F8
  never was a real Monaco key — `previousChange` is Shift+F7. Consumer
  check ran 2026-11-25: the qtmonaco sibling lives at
  `/home/kai/kaigit/PYQTP/packages/qtmonaco` (AGENTS's stated path is
  stale — a close-pass docs fix), and it carries NO keybindings of its
  own for the pair (its F7/F8 heritage lives in the minified bundled
  Monaco assets, unreadable here) — the chord is OURS to define, and the
  tour pin table below freezes the exact mapping) joins the
  key-press switch's command band (before the caret-motion section, like
  the fold chords), plain-key match, no modifiers beyond Shift; calls
  `nextChange()/previousChange()` unchanged. The doors stay DIFF-GATED
  exactly as M10 shipped them (`if (!diff_) return;`, CodeEditor.cpp:2752/
  2773 — the record's first draft claimed a mode-agnostic hunk axis and
  the code says otherwise; the pinned M10 semantics ride untouched), and
  the tripwire pins BOTH faces: hunks walked in diff mode AND the chord's
  honest no-op on a plain (non-diff) editor.
- **Demo**: `MainWindow::openDiffPair(pathA, pathB)` — `openPath` A,
  `openPath` B, then a third tab whose editor gets
  `setDiffDocuments(textA, textB, languageForSuffix(B))`; focus lands on
  the diff tab; the door NEVER touches the two plain tabs' state. The
  diff tab registers through B's REAL path (the session's one-uri
  refusal lands the duplicate tab; the tab TITLE reads `B ⇄ A` but the
  registry key stays honest). CLI `--diff A B` rides the door — and its
  shape took TWO Qt6 traps at build (2026-11-25, both MEASURED with
  standalone probes, both pinned by the process-level tripwire):
  (1) `QCommandLineOption` has NO two-value-name ctor — the four-arg
  braced `addOption({"diff", desc, "a", "b"})` spelling binds the 4th
  string as the DEFAULT VALUE; `--diff A B` collected [A] with B a
  positional and the exit stayed 0 — a SILENT dead door.
  (2) `QCommandLineParser::process(const QStringList&)` SKIPS the list's
  first element as argv[0] — a scan-rewritten list that forgets to
  prepend `argv[0]` drops its own leading flag (the self-quit timer
  vanished and the spawned demo hung). The shipped shape: a raw-argv
  PRE-SCAN (`--diff` + exactly two non-flag tokens, else stderr + exit
  1 — never a silent zero), the three tokens removed, `argv[0]`
  prepended, the parser over the trimmed QStringList. pydemo's S2
  catch-up must expect the same for its argparse-free parity shim.
- **Tripwires** (all four shipped 2026-11-25, exact slot names):
  `diffNavChordsWalkHunksInDiffAndNoOpInPlainMode` (tst_codeeditor —
  the chord itself incl. the Ctrl+F7/Alt+F7 unclaimed-chrome leg and the
  plain-editor no-op; the door semantics stay M10's pinned tests);
  `diffDoorOpensThreeTabsAndDrivesTheNavThroughTheView` (tst_demo —
  three tabs, diff tab current, `isDiffMode`, caret after F7 injection
  exact on the tour corpus, the two plain tabs' text byte-identical,
  the failed-read half-pair leg);
  `diffCliDoorCollectsThePairAndFailsLoudOnMisShape` (tst_demo — spawns
  the REAL qmn-demo binary, the same CI-built-spawn class as the
  dapfake slots: pair-at-front and mid-list exit 0, zero/one-value
  shapes exit 1 with "EXACTLY two files" on stderr; this slot CAUGHT
  trap (2) — the pre-fix binary passed the trio leg vacuously).
- DoD: ctest green (7/7 at the 2026-11-25 build); no public view door
  added anywhere (the chord sits inside the existing keyPress switch).

### Machine S1-2 — the grammar door (`loadGrammar` dialog + rebinding + `--grammar`)

- **Demo**: `MainWindow::loadGrammarLibrary(path, id = {}, language = {},
  symbolName = {}, queryPath = {})` — `CodeEditor::loadGrammar` (the
  handle stays open forever; 0 = load/symbol failure → false + status) →
  `registerGrammar(id, addr, query, {})` (the view's door VALIDATES at
  itself: the zeroed bogus fixture loads with a non-zero address yet the
  registration refuses it, the table changes NOTHING) → tabs already
  speaking the target flip LIVE from the registration ALONE (every engine
  reconciles against the registry generation inside refreshIfNeeded — the
  tst_codeeditor live-UPSERT mechanism); the door's re-assert of
  setLanguage(id) on those tabs is a repaint nudge + the status вкладок
  count, NOT the rebind step. A tab that TRIED the id BEFORE the load
  stays plain: the engine drops unknown ids at its door (language()
  empty), reconcileRegistry early-returns on the plain state ("nothing
  attached can care"), so only a fresh setLanguage or the suffix table
  lights it — pinned honestly in the tripwire (вкладок: 0, then
  setLanguage, then the span-table EQUALITY leg). Defaults: `id` = the library stem (the loader's own derivation),
  `language` = `id`, `symbolName` = the `tree_sitter_<stem>` derivation,
  `queryPath` = explicit .scm path (empty = parse-only, NO sidecar magic
  — the CLI flag and the tour config name it). Fold node names stay OUT
  of the door (no consumer today; honest deviation from the first draft's
  "roleMap" wording — registerGrammar takes the query + fold names, not
  a role map). Future tabs need NO wiring: the suffix table is the
  session's (G2) — `MainWindow::setLanguageForSuffix(suffix, id)` is the
  new one-line forwarding door onto `ProjectSession::setLanguageOverride`
  (the CLI's `--grammar-suffix` pairs and the tripwire's future-tab leg
  ride it). Programmatic door = the CLI/test path (the no-modal rule
  holds); the Файл→«Загрузить грамматику…» slot is the mouse route only,
  stem id + derived symbol + parse-only defaults.
- **CLI shape** (corrected at build 2026-11-25 — the first draft's
  repeatable `--grammar <file> <id> <language>` rides the S1-1 trap (1):
  a Qt6 value option collects ONE token per occurrence and the
  multi-value braced spelling is the silent default-value misbind):
  `--grammar <file>` repeatable, each occurrence zipped BY INDEX with the
  same-index values of the single-value companions `--grammar-id`,
  `--grammar-symbol`, `--grammar-lang`, `--grammar-query <scm>` and
  `--grammar-suffix <sfx:id>` pairs; the process-level tripwire pins the
  zip (S1-1's spawn class). pydemo's S2 catch-up mirrors the SAME flag
  names door-for-door.
- **Fixtures**: the existing `qmn_pygrammar` (the vendored parser compiled
  a second time — a DISTINCT language pointer, the live-swap proof) and
  `qmn_fakegrammar` (the zeroed TSLanguage the door must refuse). tst_demo
  grows the env defines `QMN_TEST_PY_GRAMMAR`/`QMN_TEST_FAKE_GRAMMAR`/
  `QMN_TEST_PY_QUERY` (the vendored python highlights.scm path — the door
  names query FILES, never query text) + `add_dependencies` (the
  tst_codeeditor precedent).
- **Tripwires** (built green 2026-11-25):
  `grammarDoorLoadsRebindsAndRefusesTheBogusLibrary` (tst_demo) — the
  corpus opened as `witness.py` (built-in python, the GOLDEN span table)
  and `probe.pyext` (plain: the engine drops unknown ids, `language()`
  empty — a pinned truth, not an assumption). The load face: status
  `вкладок: 0` (registration reconciles only tabs ALREADY speaking the
  id — the probe was plain), then `setLanguage('pyext')` lights it and
  its spans EQUAL the golden table ROW FOR ROW (second compiled parser +
  same query == same table — the drift the tour leg 5 kills). The UPSERT
  face: same-id reload with a comment-only `.scm` file swaps the query
  LIVE through the engine's generation reconcile (comments-only spans,
  `вкладок: 1`, no setLanguage). The FUTURE-TAB face: `setLanguageForSuffix`
  then a fresh `.pyext` tab equals the swapped table. Three refusal faces
  each false + exact status + registry unmoved: LIBRARY (missing .so),
  QUERY (unreadable .scm — the handle loads, the table does not move),
  VALIDATION (libbogus.so LOADS non-zero yet the scratch-parser check
  refuses it). Teardown: `unregisterGrammar` + the suffix unbind — the
  registry is process-wide and the S1-4 tour slot's before-face leans on
  a clean `availableLanguages()`; the probe tab falls to plain on its
  next pass (pinned).
  `grammarCliDoorZipsOccurrencesAndFailsLoud` (tst_demo, the S1-1 spawn
  class): the full companion zip rides exit 0; and the stem-derived
  NEGATIVE (no `--grammar-symbol`: `libqmn_pygrammar.so` derives
  `tree_sitter_qmn_pygrammar`, which does not exist) FAILS LOUD by itself
  — stderr `--grammar failed` + exit 1, so a silent companion drop flips
  the positive leg on its own. Malformed `--grammar-suffix` pairs exit 1
  with the `<suffix:<id>` shape on stderr.
- DoD (met 2026-11-25): ctest 7/7 green (one NOTE outside S1's closure:
  tst_lsp's `lspCapabilityRegistryAndApplyEditDoor` flaked 2/8 ISOLATED
  runs that day, each failing run at ~91.5s = three of its own documented
  30000ms QTRY windows starved — the slot's own comment names the busy-
  host class; nothing in S1-2 links into tst_lsp (no view/glue/lsp source
  changed), the binary byte-matched the earlier 7/7 run, and the full
  ctest came up 7/7 twice). No public view door added; the Python doors
  already cross — no three-copies edit.

### Machine S1-3 — DAP controls: typed hub doors + demo doors + the dapfake step arm

- **Shelf (qmn_glue, additive)**: four plain-typed doors on `DapHub` —
  `continueDebugging()`, `stepOver()`, `stepIn()`, `stepOut()` — each
  `bool`: true iff the request went out (Ready + a known stopped thread;
  DAP's `threadId` rides the last `debugStopped`, the single-thread v1
  shape). They ride the existing fire-and-forget `request()` seam, so the
  wire shape (no event frames from the client, answers ride events) is
  byte-unchanged. `stopDebugging()/terminateDebugging()` already exist —
  the demo door for stop is pure app glue.
- **Codegen (three copies)**: NO new type — the methods cross on the
  already-bound `DapHub`; the close's `--codegen` run must SHOW the four
  doors in the generated face and the rejected-log diff (the E4/E5
  drop-SET baseline) gains nothing but the usual noise.
- **dapfake (support binary, NOT a ctest entry)**: the step battery lands
  in a NEW mode `steps2` (argv: frame path, line, col + the step-arm
  frame line), so the D3 `steps` pins stay byte-frozen. `steps2` = the
  full `steps` conversation plus `next/stepIn/stepOut` → ok + a SECOND
  `stopped` event (reason `step`, new frame line from argv), then the
  `continue`/`terminate` arms and the terminate-before-disconnect rule
  unchanged.
- **Demo**: `MainWindow::debugContinue()/debugStep()/debugStop()` status
  doors (Step = stepOver, the everyday button; the hub's own answers ride
  the already-wired status signals) + CLI `--debug-continue`,
  `--debug-step`, `--debug-stop` (the tour calls the doors directly).
  Stop routes through `terminateDebugging()` where the caps allow (the
  dapfake/adapter terminate-before-disconnect demand, live-probe-pinned).
- **Tripwires**: `dapControlDoorsStepStopAndReapThroughTheDemo` (tst_demo,
  `steps2`) — the exact status-string sequence pause → step → pause(new
  frame, caret on the new frame line) → continue → terminated/ended;
  the caret-follow pin (OWNER-only is fine: the tour opens ONE C tab); the
  teardown exits dapfake 0 (the terminate arm). The hub-level typed-door
  pins live in tst_dap (same grow rule).
- DoD: shelf minor bump queued for the close (1.1.0 → 1.2.0, additive
  Python-visible growth — the E-close comment at the bump site carries the
  rule); tst_dap + tst_demo + full ctest green.
- **BUILT 2026-11-26** (host ctest 7/7 green, the S1-2 lsp flake class did
  NOT reappear — 108.7s total, `dap` 19.3s = the grown binary). Built-face
  deltas and the records the code pins:
  (1) The four doors share one private `threadControl(command)` helper
  riding `request()`; true iff `isReady() && lastThreadId_ != 0`. The
  thread memory is RETIRED by zeroing `lastThreadId_` in the hub's
  `continued` and `terminated` event arms — no existing reader survives
  those emissions, so NO D3 pin moved. A fifth public `stoppedThreadId()`
  door was considered at build and DROPPED: the surface stays exactly the
  four PLAN names.
  (2) `MainWindow::debugStop()` refuses only when there is no session
  (`!dapHub_ || !isDebugging()`); it calls `terminateDebugging()` (which
  internally falls back to `stopDebugging()` where the caps say no) and
  does NOT read that false as a refusal — the hub's `sessionEnded` string
  is the session's real report.
  (3) The CLI flags are a QUEUED RIDE, not startup calls (a control door
  called at startup could only ever refuse — the session is async):
  `MainWindow::queueDebugRide(actions)` + a private `maybeFireDebugRide`
  fired from the ALREADY-wired `debugStopped`/`debugContinued` status
  lambdas; step/continue press at a `stopped`, stop at `stopped` OR
  `continued`; the queue is cleared on sessionEnded, on disarm and on
  re-arm. LOUD face: the flags WITHOUT `--dap` are stderr + exit 1.
  The presses ride a 300 ms BEAT (`QTimer::singleShot`), not the signal
  emission itself — the first shape fired each door inside the emission
  and the ride slot pinned the defect: every status string flickered by
  in one round trip, unreadable and unobservable. The beat makes the
  CLI walk readable, keeps the doors out of the hub's emission
  re-entrance, and a session that dies mid-beat meets an honest refusal.
  (4) `steps2` grew one arm the demo walk forced: a `setBreakpoints`
  answer (ALL verified at the same line — the dots are witnesses, the
  step ride is the point). The demo stores its {2,6} pair BEFORE
  startDebugging (the hub's legal order), so the Ready push lands in
  steps2 too. `steps` mode keeps that arm FATAL — its D3 pins never
  push a breakpoint and stay byte-frozen, next/stepIn/stepOut there
  still exit 2 on purpose.
  (5) Tripwire slot names (all four green at first run after the beat
  fix): `dapHubTypedControlDoorsGateStepAndRetireThroughTheWire`
  (tst_dap — the gates where the client cannot audit itself: false
  pre-Ready, false Ready-but-never-stopped (deterministic: the stopped
  event only ever follows our own `configurationDone`), false again
  after `continued`, false after the session ends; plus the steps2
  happy leg where the far side audits `arguments.threadId==7` on EVERY
  step arm and the post-step stackTrace answers the argv[5] line — band
  2→3, caret (2,5)→(3,5), the 2-hint set shrinks to the ONE
  ` = 42` hint at (3,1));
  `dapControlDoorsStepStopAndReapThroughTheDemo` (tst_demo — the same
  walk through the DEMO doors with the exact Russian status literals,
  because they ARE the tour's pin literals — pause `(breakpoint)` →
  `debugStep()` → pause `(step)` → `debugContinue()` → `продолжено` →
  `debugStop()` → `сессия завершена (stopped)` — plus the three refusal
  faces after the end and the disarm face; dapfake exits 0 = the
  far-side receipt of debugStop's terminate-first routing);
  `debugRideQueueWalksTheSessionWithoutAnyManualPress` (tst_demo, IN
  PROCESS — the CLI queue's semantics with NO hand on the doors, the
  slot that caught the flicker defect and pins the beat);
  `debugCliRideFlagsNeedTheAdapterAndRideClean` (tst_demo, the S1-1
  spawn class — flags-without-`--dap` exit 1 naming `--debug-step` on
  stderr, and the full adapter+file+three-flags walk exit 0 on the
  self-quit timer, pinning the parser registration from both sides).

### Machine S1-4 — `--tour`: the SHARED PIN TABLE (the risk-3 artifact)

The table below is THE artifact both demos mirror (one table, two drivers).
Rules: the tour is a scripted walk of the DEMO's OWN doors (the tour calls
`openPath/setDiffDocuments`-via-`openDiffPair/loadGrammarLibrary/debug*`
— never a private seam), prints one probe-style line per pin
(`PASS n: leg — detail`, the `probe_dap.sh` shape), prints skips as skips,
EXITS NONZERO at the FIRST failed pin (the print lands first), otherwise 0.
Output rides `qDebug()` (the ctest face captures it at the message
handler; the CLI face installs its own stderr printer for the run —
off a TTY Qt routes debug logs to the journal, see the BUILT record).
Waits ride a local spin helper (processEvents + 20 ms tick + deadline —
Qt6::Test NEVER links into `qmn_demo_app`: only test binaries see it).

**The corpus** — frozen literals in the shared tour file
(`src/app/ShowcaseTour.{hpp,cpp}` in `qmn_demo_app`; S2 re-declares the
same strings as Python literals — the corpus itself is the drift check).
FOUR files, as frozen at build (the block's original draft had drifted —
its 4-line tour.py carried neither the `sum ` leg-3 selection nor leg 2's
`lineCount()==5`, and "model lines 1 and 4" disagreed with the demo's
stored breakpoint PAIR, see the BUILT record's delta list below; THE
LITERALS BELOW ARE THE TRUTH S2 COPIES BYTE-FOR-BYTE):

```python tour.py                       (5 lines, NO trailing newline)
import sys
values = [1, 2]
x = sum (values)
def greet():
    return x  # greet
```
```text diff_orig.txt / diff_mod.txt  (the exact pair, 5 lines each, TWO
alpha\none\nbeta\ntwo\ngamma          replace-hunks at MODIFIED lines 1
alpha\nONE\nbeta\nTWO\ngamma          and 3 (0-based))
```
```c demo.c
int main(void) { return 0; }
```
There is NO separate DAP source: **tour.py ITSELF is the dap-dapfake
leg's session document** — tab 0 never closes and the door's auto-start
rides `editorAt(0)`, so the steps2 frames carry tour.py's abs path (the
DAP leg identity-pins `editorAt(0) == the boot-leg editor` first).
probe.pyext + future.pyext are grammar-leg DERIVED copies of tour.py's
content (same golden table), not frozen entries. tour.py is deliberately
NOT executable (no shebang, no exec bit) — see the live-adapter face.

**The golden highlight table** (the highlight leg prints it row-per-span
over tour.py's whole document — 15 spans, from the frozen vendored py
query; the grammar legs pin the pyext tabs' spans EQUAL it; this is THE
drift killer between the two drivers): `0-6:Keyword 7-10:Variable
11-17:Variable 18-19:Operator 21-22:Number 24-25:Number 27-28:Variable
29-30:Operator 31-34:FunctionBuiltin 36-42:Variable 44-47:Keyword
48-53:Function 61-67:Keyword 68-69:Variable 71-78:Comment`

**The printed table** — 14 rows, frozen order. Measured offline face
(`QMN_TOUR_NO_LIVE_DAP=1`, exit 0, 11 PASS + 3 SKIP); the detail texts
are the printed ones (abridged where marked `…`). NOTE the row numbers
are the PRINTED counter, not the code's leg labels (the code walks 9
legs: the grammar leg prints rows 6–8, corpus and teardown print their
own rows; `qmn-demo --tour` numbers and S2 mirrors the ROW TABLE, leg-
for-row):

```
PASS 1: corpus — 4 frozen files under <dir>
PASS 2: boot — 1 tab, lineCount 5, caret {0,0}
PASS 3: model — setPosition {2,4}, selection 'sum ', insertTextEdits
        's'->`sums `, undo byte-identical
PASS 4: highlight — 15 spans: <the golden table>
PASS 5: diff — the door's 3 tabs (tour-side count 4, the witnesses
        still open), diff focused, F7 walk 1->3->3->1->1,
        text == modified corpus
PASS 6: grammar — before-face: pyext absent, a pre-set tab stays plain
        (language() empty, zero spans)
PASS 7: grammar-load — load==вкладок: 0, probe stays plain until
        setLanguage, spans EQUAL the golden table, future .pyext tab too…
PASS 8: grammar-refusal — bogus library false + exact status, registry
        unmoved
PASS 9: settings — 4-knob subset (tabStop 7, ruler 80, softWrap on,
        Dark preset) rode options()+theme() and collected back, baseline
        restored
SKIP 10: lsp-clangd — clangd is not on PATH …   (live host: PASS —
        claimed + 3 diagnostics after `bad(` on clangd 23.1.5)
PASS 11: dap-dapfake — exact status walk: запущена -> пауза 7
        (breakpoint) [band 2, caret {2,5}, dots {2,6} verbatim past EOF,
        hint {2,1}=' = 42' first-wins] -> step [пауза 7 (step), band 3,
        caret {3,5}, hints 0 on def greet()] -> продолжено [band
        cleared] -> завершена (stopped) -> three exact refusals ->
        адаптер остановлен; sequence exact
SKIP 12: dap-lldb-dap — <reason>    SKIP 13: dap-gdb — <reason>
        (ctest face: `%1: the ctest face forces the PATH legs off (the
        --lsp no-guarantee law) — the host ritual owns these rows`;
        CLI kill-switch: `%1: scoped off by the operator (QMN_TOUR_NO_-
        LIVE_DAP=1) — the binary may well be installed, the leg just
        did not run`; discovery face: `%1 not found on PATH`)
PASS 14: teardown — every leg tab closed, every hub disarmed, tab
        count 0 …
```

**Doors per leg** (ONLY the demo's public doors + public VIEW doors,
never a private seam; S2's wheel names ride 1:1 on the demo doors —
`qmn.Monaco`'s `open_path/open_diffs/load_grammar`-style surface is
S2's own catch-up question, pinned at S2): boot `openPath`; model
`setPosition/selectedText/applyTextEdits/undo/toPlainText`; highlight
`highlightSpans`; diff
`openDiffPair` + raw F7/Shift+F7 `QKeyEvent`s through `QApplication::
sendEvent` + `position()`; grammar `loadGrammarLibrary/setLanguageFor-
Suffix/setLanguage/availableLanguages` + the bogus fixture; settings
`applyEditorSettings/collectSettings/options()/theme()`; lsp
`setLspEnabled` + `openPath(demo.c)` + `applyTextEdits("bad(")` +
`diagnostics()`; dap `setDapAdapter(program, {"steps2", <tour.py abs>,
"3","6","4"})` (armed LATE -> auto-start registers tab 0 = tour.py) +
`debugStep/debugContinue/debugStop` + `breakpointLines/highlightedLines-
Start/position/inlayHints/dapEnabled`; teardown `closeTabAt` +
`dapEnabled/lspEnabled`. Every wait rides the local spin helper;
Qt6::Test is NEVER linked into `qmn_demo_app`.

**BUILT 2026-11-26** — `src/app/ShowcaseTour.{hpp,cpp}` (in
`qmn_demo_app`; `demo_main.cpp` registers `--tour`), tst_demo's
`tourTableRunsGreenMinusTheServerLegs`. Delta vs this car's original
spec (all owner-settled in code-reading; the code + the printed faces
above ARE the record):

- Corpus: FOUR files (the spec's separate DAP source is DROPPED —
  tour.py is itself the session doc, tab 0 never closes, the auto-start
  rides `editorAt(0)`; the DAP leg's first pin is that tab-0 identity).
  The spec's `import demo` 4-line draft is REPLACED by the 5-line
  literal block above — `sum (values)` is what makes the {2,4} +
  4xShift+Right `sum ` selection and the 15-span golden table work.
- `DapHub::setBreakpoints` takes 0-BASED MODEL lines and the demo's
  stored PAIR is `{2, 6}` (MainWindow.cpp, wire lines 3/7) — the spec's
  "model lines 1 and 4" note was wrong. On the 5-line tour.py line 6 is
  PAST EOF, and `breakpointLines()` reads the pair back VERBATIM (the
  decoration store keeps what it was given; no dot painted past EOF) —
  pinned exactly. steps2 argv is `{"steps2", <tour.py abs>, "3", "6",
  "4"}` (DAP 1-based frame lines; MODEL 2 then 3 -> band 2 -> 3, carets
  `{2,5}` -> `{3,5}`, the tst_demo S1-3 slot's frozen pair byte-for-
  byte). The model's `x = sum (values)` frame line yields exactly ONE
  value hint `{2,1," = 42"}` (first-wins over dapfake's WRONG-DUP `x`);
  the `def greet():` step frame yields ZERO hints — the tst slot's
  2->1->0 shape was THAT fixture's line content, not a law.
- The whole spoken status sequence is pinned BYTE-EXACT and IN ORDER
  (`QStatusBar::messageChanged` collector on a scope-lifetime receiver,
  so no pin can be overtaken by a later face): arm face `адаптер %1 —
  сессия начнётся с первой вкладкой` -> запущена -> пауза (breakpoint)
  -> пауза (step) -> продолжено -> завершена (stopped), then the three
  exact refusal faces (шаг / продолжение / остановка) and the disarm
  face `адаптер остановлен`.
- The diff leg's tab arithmetic rides the live tour (tour.py + probe/
  future witnesses still open): count 4 / currentIndex 3 — the 3-tab
  shape stays pinned in tst_demo; the tour-side pin is on the FOCUS and
  the F7 walk (the frozen hop table itself is the S1-1 strict-edge
  no-wrap law, pinned in `tst_codeeditor`).
- The settings leg rides a 4-knob SUBSET (tabStop 7, ruler 80, soft-
  Wrap ON — pinned against the OFF baseline via `!collected.softWrap-
  Enabled` — Dark preset) and RESTORES the baseline afterwards, so
  later legs see the demo's defaults; the 15-knob surface itself
  untouched.
- Fixture plumbing (CLI `--tour`): corpus dir under a temp dir unless
  `QMN_TOUR_OUT` names one; build-tree guesses off the executable, each
  overridable by env (`QMN_TOUR_PYGRAMMAR/PYQUERY/FAKEGRAMMAR/DAPFAKE`);
  <=3 positional tail args override (corpusDir, dapfake, bogus); the
  bogus candidate is `build/tests/libbogus.so` (OUTPUT_NAME `bogus`);
  clangd/lldb-dap/gdb ride PATH (`QStandardPaths`),
  `QMN_TOUR_NO_LIVE_DAP=1` prints those legs as skips, and a NAMED-but-
  missing adapter path (`QMN_TOUR_LLDBDAP`/`QMN_TOUR_GDB`) is a LOUD
  stderr + exit 1. Same law on the fixture side (measured): an env-
  NAMED-but-nonexistent grammar lib is NOT a skip — the leg FAILs with
  the door's own face (`FAIL 7: grammar-load — loadGrammarLibrary
  returned false`) and the table stops there; only a DISCOVERY-EMPTY
  path prints its SKIP.
- **The pin table channel**: the CLI face installs its own stderr
  message handler around the run — off a TTY Qt routes `qDebug()` to
  the JOURNAL and a piped `--tour` printed ZERO pin lines (measured);
  the tst face captures at `qInstallMessageHandler` and restores.
- LIVE-adapter face (host: clangd 23.1.5 + lldb-dap + gdb present,
  re-measured at this build): rows 1–11 all PASS (clangd claimed
  demo.c, 3 diagnostics after `bad(`; the dapfake leg's exact walk
  green on the live table too); row 12 FAILs with the adapter's own
  face — `DAP: пуск отклонён: (no message)` — because the auto-start
  launches tour.py ITSELF, which has no shebang and no exec bit
  (ENOEXEC); the table stops at the first FAIL (exit 1), so the gdb
  leg never prints. This
  exit-1 is the owner-ACCEPTED live face (settled 2026-11-26): the
  exact live adapter pins stay `tools/probe_dap.sh`'s (its launches use
  REAL binaries); an operator scopes the ritual to the offline-green
  table with `QMN_TOUR_NO_LIVE_DAP=1` (measured: exit 0, 11 PASS +
  3 SKIP).
- ctest face: the slot runs LAST in tst_demo (slot order is
  load-bearing — the grammar slots' own `unregisterGrammar("pyext")`
  teardown runs BEFORE it, so the grammar before-face's honest "pyext
  absent" holds; the tour leaves pyext registered behind itself and
  nothing runs after). The slot pins the printed table ITSELF: 14
  lines, frozen PASS/SKIP prefixes in frozen order, zero FAIL, the
  golden 15-span LITERAL (so the S2 drift artifact is frozen in CI,
  not only printed), the diff detail's `1->3->3->1->1` walk, the
  dap-dapfake detail's frozen witnesses (`dots {2,6}`, both carets,
  `= 42`, `sequence exact`), `EQUAL the golden table`, `baseline
  restored`, `tab count 0`, and both forced-off SKIP reasons (the
  honesty law is part of the pinned table). The
  tour NEVER spawns clangd/lldb-dap/gdb from ctest (the `--lsp`
  no-guarantee law); dapfake IS spawned (the CI-built far-side oracle;
  its exit stays 0 through the terminate arm). Tripwires: the two slots
  `tourCliDoorFailsLoudOnBadTailAndMissingNamedAdapter` (the CLI wiring's
  loud faces — a spawn that NEVER runs the table, the knot stays intact)
  and `tourTableRunsGreenMinusTheServerLegs` (tst_demo, 23 slots now);
  the offline CLI face (14 rows, exit 0) and the live host face above
  were both MEASURED runs, not assertions.
- DoD (met 2026-11-26): the 14-row table prints and tst_demo pins it
  (23 slots); ctest 7/7 green on the shipping run PLUS three extra
  `-j 7 --repeat until-fail:3` full passes (the LAST of those ran with
  the recorded tst_lsp liveness fix below in the tree); the offline CLI
  face exits 0
  (11 PASS + 3 SKIP, honest reasons) and the live host face exits 1 at
  row 12 (the owner-accepted adapter face). No new public view door
  (`CodeEditor.hpp` untouched — only the S1-1 `.cpp` no-wrap law), the
  four plain-typed `DapHub` doors ride the already-bound class (m7
  precedent, no three-copies edit), and `Qt6::Test` stays out of
  `qmn_demo_app` (the link line proves it; the tour's waits ride its
  own spin helper).
- NOTE (CAPTURED defect + fix, in `tests/tst_lsp.cpp` only): a full
  ctest run showed `lsp` Failed; the slot was caught red-handed from
  the log BEFORE any rerun:
  `hubViewHandoverKeepsWireFeedsAndMarksStanding` — its LAST liveness
  leg sampled `reqCount(stderrSpy, "textDocument/foldingRange") >
  asksAfterJoin` immediately after `waitUntil(version()==2)`. The
  mechanism is a fixed-race, not load magic: on an edit the fold feed
  re-arms at `kFoldRefreshMs` 300 ms and the syncer flushes at
  `kDefaultDebounceMs` 400 ms, so the version bump returns ~100 ms
  after the ask is SENT — and that was the whole budget for the ask's
  round trip into the fakeserver's stderr echo landing in the spy.
  Measured face: **6/30 isolated failures at this head AND 6/30 in a
  throwaway `HEAD` (= v1.13.0) worktree** — the flake PREDATES S1 (the
  earlier "matches the recorded starved-host class" attribution was
  WRONG and is retracted: it is a DIFFERENT slot than
  `lspCapabilityRegistryAndApplyEditDoor` and the cause is the
  100 ms window, not starved 30 s QTRYs). The fix follows the slot's
  OWN idiom (the leg two steps up already `waitUntil`s on the req
  count): the pin now WAITS for the far-side witness — a dead feed
  still fails (the ask never arrives, the 8 s wait times out), only
  the "must arrive inside the version pump" coupling died. Verified:
  0/30 isolated after the fix (was 6/30) and the `-j7
  --repeat until-fail:3` full-suite stress (the load that surfaced
  it) came up 7/7 ×3, 1563 PASS lines, zero failures. This change is
  a TEST-only edit — no src/ file beyond the already-recorded S1 set
  rides it.

CI shape: tst_demo's `tourTableRunsGreenMinusTheServerLegs` builds a
`TourConfig` with the fixture paths (`QMN_TEST_PY_GRAMMAR`,
`QMN_TEST_PY_QUERY`, `QMN_TEST_FAKE_GRAMMAR`, `QMN_TEST_DAP_SERVER` —
the DAP slot composes the steps2 args itself), clangd/lldb-dap/gdb legs
forced off, and asserts the tour function returns TRUE with legs 1–9,
dap-dapfake and teardown all PASS — the table ITSELF is thus pinned in
CI; the tour binary flag stays a live ritual, never a ctest entry (the
knot). The live shape (host): `qmn-demo --tour` resolves clangd/lldb-
dap/gdb from PATH and prints the full table; the S2 close diffs the two
tours' printed tables leg-for-leg.

### Machine S1-5 — the close (target 1.14.0)

Two package literals + the wheel half (rebuild + repair + smoke + the
FOURTH literal `pydemo/pyproject.toml` re-point + green headless pydemo —
the 1.9.0 lesson), the SHELF literal 1.1.0 → 1.2.0 (S1-3's Python-visible
growth; the bump-site comment carries the rule), the `--codegen`
rejected-log diff against the E4/E5 drop-SET baseline (the four hub doors
must be ABSENT from the log; a drop the log does not show crossed by
accident — both ways), CHANGELOG + README/AGENTS wording (the F7/F8
chord joins the keymap records; the `--diff/--grammar/--tour` CLI joins
the demo records), then the fresh out-of-tree ask as always.

### Car S2 — pydemo mirrors the showcase door-for-door

**DEFERRED (owner decision 2026-11-28, not cancelled).** The car as
designed below mirrors S1's showcase door-for-door and re-pins it from
the wheel. Its tripwire VALUE (the two printed tables diffed
leg-for-leg) only pays while the showcase-mirror story is the product
showcase; the owner judged that story lost the dogfooding contest to
GATE 4 (an IDE living IN the library finds API holes the mirror
cannot). What survives regardless: pydemo stays the wheel smoke the
close ritual already runs (headless green at every wheel-shipping
close — that leg of S2 is ALREADY paid), and the attach-ctor lifetime
question S1-4 recorded in PLAN stays open for whoever wants Python
multi-view. REVISIT RULE: if a real Python consumer shows up, S2
un-defers as pre-booked below, unchanged.

argparse grows the SAME flags (`--diff`, `--lsp`, `--dap`, `--dap-arg`,
`--dap-program`, `--tour`), the same Russian UX, the same status-bar
visibility route. This car CANNOT precede car E (the DAP doors are the
wheel crossing) and its tour legs mirror S1's pin list. The headless
green run stays a close ritual (the 1.9.1 lesson); the LIVE tour
against real clangd + lldb-dap is the gate-close ritual alongside
`probe_dap.sh` and `probe_clangd.sh`.

### Car Py — the PyPI half (last, infra)

**DEFERRED (owner decision 2026-11-28, rides the S2 deferral).** The
CONTAINER pipeline keeps shipping wheels at every close (that half is
the paid close ritual, unchanged); what defers is the test.pypi.org
PUBLISH path below. Revisit when publishing actually matters to the
owner.

The staged `[tool.cibuildwheel]` config grows the missing before-all Qt
bootstrap (the container trick — the PySide6 wheel ships no Qt headers;
the mirror.yandex.ru fetch is already proven), a real publish job for
tagged releases, and the auditwheel-exclude sync rule holds (two homes).
DoD honest: a 1.x.y wheel on test.pypi.org installs clean in a bare
container and the smoke runs from there. This car never blocks the
gate-close tour.

### Explicitly NOT in this gate (owner decision 2026-11-21)

Full GRAPHEME segmentation stays a separate future train: `col` →
graphemes would move the caret/click/selection/LSP-position semantics
across the whole surface and LSP positions are UTF-16-defined, so the
train needs its own mapping-layer design (the record stays in the
README's not-implemented list). `set/get_lsp_header` stay absent ON
PURPOSE (the ±H tax record). Markdown-in-hover and semanticTokens
painting stay "by design" where they are written.

### Gate 3 risks

1. **Core surgery temptation** — cars D and 0's perf fix both reach into
   core; the frozen-surface rule keeps them additive; the perf fix
   rides a timing slot whose FAILURE MODE IS A VACUOUS PASS (the
   recorded style), never a false red on CI.
2. **The rejected-log drift** — car E changes what Python sees; the audit's
   drop SET must be RE-PINNED from the log, not eyeballed (both the 1.6.1
   and 1.7.0 codegen traps were silent drift). RETIRED at car E machine E4:
   reading the archived logs showed the "16 drops" baseline was a SET NAME,
   never a line budget — the honest counts (34 `LspHub` + 1 `ProjectSession`
   at 1.12.0, 9 more on `DapHub`) live in E4's paragraph, and E4/E5 both
   diffed the drop SET against the archived baseline instead of trusting
   any number.
3. **Showcase drift vs the mirror rule** — S1 and S2 must stay
   door-for-door; the tour pin list is SHARED between them (one table,
   two drivers), and that table is the drift tripwire.
4. **Tour honesty** — a tour that skips everything still exits 0 by
   design; the gate-close ritual is the LIVE run (clangd + lldb-dap +
   gdb + dapfake all present), recorded in the CHANGELOG entry like the
   probe ritual's outcome was, or the gate may not close.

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

## Top risks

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



