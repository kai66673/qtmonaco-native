# AGENTS.md

Native code editor widget for Qt6, built from scratch on a raw `QWidget`
(own piece-table model, own QPainter rendering). No Scintilla, no
QPlainTextEdit, no Chromium. Long-term hobby project; roadmap in `README.md`,
phased plan in `PLAN.md`, shipping history in `CHANGELOG.md`, and a
plain-language owner dashboard in `STATUS.md`.

## Hard rule: how the OWNER is addressed (owner decision 2027-01-01)

The owner said plainly: he lost the plot — he cannot read the house style any
more, and it cost him the sense of control. RULE, binding from 2027-01-01:

- EVERY text aimed at the owner — chat replies, questions, close reports,
  commit messages meant to be read — is PLAIN language (Russian for
  owner-facing prose; no gate/train/car/pin/ledger vocabulary, no shouty
  capitals, no record-style compression). An owner-facing question he cannot
  parse is NOT an answered question (the U1 law, extended to ALL prose).
- Standard IT abbreviations ARE allowed ONLY when they carry an explanation
  or are listed in `STATUS.md`'s dictionary; if a new one appears in
  owner-facing text, add it to that dictionary in the SAME change.
- `STATUS.md` is the owner's dashboard — ONE page, plain Russian: what is
  ready, what is missing, what is parked. It is UPDATED AT EVERY CLOSE (and
  at any change of the readiness picture), so the owner never has to read
  `PLAN.md` to know where the project stands.
- `PLAN.md` / `PLAN-archive.md` / `AGENTS.md` stay the agent's memory —
  the house style is fine THERE and nowhere else.

## Current state (v1.26.0 — **GATE 8 — the PORT train — CLOSED
2027-01-02 BY OWNER DECISION (opened 2027-01-01 BY OWNER REQUEST — the
owner answered the Russian gate-close question the same day the last leg
turned green: the gate CLOSES, no further car; the CLOSED banner rides
the top of `PLAN.md`'s GATE 8 section):
(a consumer project on PySide6 Qt 6.7.3,
Linux + Windows; the owner's three opening answers + the probe facts are
PLAN's GATE 8 record): CAR L67 (the Linux wheel built against PySide6/Qt
6.7.3, `1.26.0+qt67` local identity, built from a COPY — the repo pins
stay 6.12) IS CLOSED 2027-01-01 with NO version move (PLAN's CAR L67
record carries the four measured 6.7.x packaging facts — no CMake
configs in the 6.7 wheels (portcmake synthesizes them), the
`include/QtCore` layout, the self-nesting mirror archives, the Qt-floor
re-pin — the 31-TU generator-set agreement, the Qt-6.12-only QPointF
drag-event ctors NAMED as the tests-only incompatibility with `tests/`
dropped from the port build, and the five named controls; the wheel
lives at `dist/qt67/repaired/`, the consumer ritual is
`bindings/tests/consumer_port_check.py`); CAR WIN (the Windows line) IS
CLOSED 2027-01-02 (run 74: `windows-port67` green END-TO-END at
`a6e5e7f` — the wheel `qmn_native-1.26.0+qt67-cp310-abi3-win_amd64.whl`
rides as the job's artifact, fourteen findings all fixed at their sites,
NO version moved; the close record is PLAN's CAR WIN section) — its
owner question was ANSWERED EARLY (the owner took
the PREBUILT wheel: we build it, GitHub CI's Windows runners proposed
as the machine); its OPENING RECORD IS WRITTEN (2027-01-01, PLAN's CAR WIN section:
the Windows 6.7.3 mirror facts, the no-auditwheel/no-SONAME pairing
weakness named, the /proc-absent maps-leg adaptation named, machines
WIN-1 the ci.yml windows job + WIN-2 the clean-venv witnesses); **WIN-1
LANDED 2027-01-01** (the job + `bindings/port_windows.py` + the WIN32
branches + the psapi twin of the one-Qt legs; the Linux port67 pipeline
re-ran green after the shared refactor); **THE OWNER PUSHED 2027-01-01
(main + tags v1.24.0/v1.25.0/v1.26.0) AND THE WINDOWS JOB IS LIVE** —
THREE findings from the real runs, all fixed at the site: the two-level
Qt-root nesting; the MSVC-STL parse wall — its mechanism was chased
TWICE and the first chase was WRONG (the "always-on
`-fdelayed-template-parsing`" theory died when the cancel flag reached
the real parse command line and the wall did not move; the flag is
gone), the TRUE face is the STL headers themselves: STL **14.44**
ships `static_assert(false)`-style conformance constructs
(N4950/N4971/N4993) that the 2023 libclang in the 6.7.3 generator
rejects at parse time (measured era grep: 0 markers in microsoft/STL
tag `vs-2022-17.6`, 62 in `vs-2022-17.14`) — the fix is the ERA AT THE
PARSE LEVEL: the driver fetches the 17.6-era `stl/inc` and prepends it
as a user `-I` ahead of clang's auto-detected MSVC dirs, behind a
self-checking era guard (two controls, C-W1 clean fetch + C-W2 planted
marker SHOUTS; the `windows-2022` image-pinning stays for the COMPILE
but is named in PLAN as never able to pin a PARSE, clang probes the
newest toolset regardless), and the runner log's line-1 warning
"Unable to locate Clang's built-in include directory" — my fix for it
(pointing the parse at the image's LLVM) was ITSELF a wall, recorded:
the image's LLVM 20 builtin headers need clang-20 builtins the 2023
libclang lacks, so the pin is GONE and the warning stands as the
proven-harmless face (run d495c18 parsed the same intrin chain via
MSVC's own headers, silent); and both pipelines'
rejected-log path reading a never-existing file and printing 0
(silent-zero, fixed to search the real places). THE ERA SHADOW WORKED
ON THE REAL RUNNER (run ede07ec: the assert wall GONE, the generator
finished - `Done`, 31/31 TU sets identical, rejected log read honestly
at 2140 lines, a platform-dependent count whose identity law rides
smoke+parity, not the number) AND THE FOURTH FINDING IS IN OUR OWN
portcmake SYNTHESIS: Windows `str()` paths embed BACKSLASHES and CMake
reads `\h` as an invalid escape - fixed with `as_posix()` at the two
substitution sites plus a guard on the injected VALUES (the guard's
first version scanned the whole text and killed a clean Linux run on
the macro's own REGEX backslash - the vacuous-control class, caught
locally, controls C-W3 fake-Windows SHOUTS + C-W4 clean pass + the
wall reproduced in real configure mode (C-W5 backslash fixture dies
at the runner's exact '\h' face, C-W6 as_posix fixture runs; a
script-mode probe is VACUOUS here - it rejects the command before
unescaping its arguments, and an untaken if(WIN32) body is never
parsed, which is why Linux never showed this face). THE FIFTH FINDING
IS OUR OWN CODE, NOT THE PORT: `qMax(0, tail.length())` into a
brace-init TextPosition narrows qsizetype to int - MSVC makes that a
HARD ERROR, GCC only WARNS (every Linux build rode it silently;
measured at qminmax.h on both Qt series - it is the COMPILER'S
strictness, NOT a 6.7 bug, and the record says so because the next
MSVC finding invites that wrong guess). Fixed in the SHARED source
(cast before qMax; a line length always fits in int), and the whole
src/ tree was scanned for the class (-Wnarrowing, exactly ONE site,
scanner teeth pinned by a positive-control fixture). THE SIXTH FINDING
(run 19155ee): THE GENERATOR RUNS TWICE - the driver's pre-pass AND
the shipped codegen-in-build step in bindings/CMakeLists.txt - and
only the pre-pass carried the era shadow, so the in-build parse died
on the 14.44 N4971 asserts AFTER every library layer compiled clean
under MSVC. The era path now rides BOTH: CMAKE_ARGS
-DQMN_ERA_STL_INC (channel facts READ at the installed scikit-build-
core source: shlex-split spaces, backslashes eaten, only
CMAKE_BUILD_TYPE/CMAKE_INSTALL_PREFIX filtered) into a cache option
that port_pins inserts into the copy - refuses by name when
set-but-missing, inert when unset (Linux). Controls C-W8 (bogus path
refuses at configure) + C-W9 (MSVC-headers dir MUST break the
in-build parse - the teeth of the fix) + C-W7 (Linux pipeline
unchanged-green). THE SEVENTH FINDING (run 0338a7e): THE ERA CROSSED
AND THE WHOLE WRAPPER COMPILED - the link of _qmn.abi3.pyd then died
on `LNK1104: cannot open file 'python3.lib'` (a BARE name): CPython's
PC/pyconfig.h embeds `#pragma comment(lib,"python3.lib")` into every
TU when Py_LIMITED_API is set (our portcmake carries it - honest
abi3), and link.exe answers directive names only via /LIBPATH, which
lack the interpreter's libs dir (FindPython's own python311.lib full
path does NOT answer a python3.lib directive). Fixed in the port copy:
patch_port_cmake inserts an if(WIN32) block handing the DIRECTORY of
FindPython's Python3_LIBRARY (Support.cmake: Development.Module
REQUIRES the LIBRARY artifact on Windows) via target_link_directories,
refusing by name when unfindable; inert-and-unparsed on Linux.
Controls C-W10 (WIN32 forced ON in a configure-mode fixture: the dir
lands on the target's link.txt - the two VACUOUS shapes it took to get
teeth are recorded: script mode rejects add_library, property-reading
proves nothing) + C-W11 (missing dir refuses) + C-W12 (unpatched copy
carries no block). THE EIGHTH FINDING (run 6ca51ef) WAS MY OWN WRONG
VARIABLE, CAUGHT BY MY OWN GUARD: the block read `Python3_LIBRARY`
(singular), which FindPython NEVER defines - the result is
`Python3_LIBRARIES` (plural; a REQUIRED_VAR for Development.Module on
Windows, Support.cmake 145-157/3038, possibly `optimized`/`debug`
keyword PAIRS). The block now strips the keywords, takes the first
path, refuses by name when missing/NOTFOUND, and links its DIRECTORY.
The guard's loud refusal at configure beat the silent empty-search-dir
ride back to the link wall - the impostor-face law paying rent on its
author's code. C-W11c NAMES the impostor shape (singular-only still
refuses by name), C-W10b pins the keyword-pair reading; and the
harness learned to select its fixture by CONTENT (a sorted-glob picked
an old tree and read VACUOUS). THE NINTH FINDING (run c82ae9a): THE
RIGHT VARIABLE IS NOT A GUARANTEE - the corrected guard shouted
honestly again: `Python3_LIBRARIES ... NOTFOUND` while
find_package(Python REQUIRED ... Development.Module) had printed FOUND
(Support.cmake 4.5.2 makes it a REQUIRED_VAR there, lines 1680/3041-
3043 - and the find still passed without an import lib). THIRD
FindPython face in three readings, so the site law: FindPython vars
are NOT trustworthy carriers of the import-lib fact here; THE
INTERPRETER IS. The driver's py_libs_dir() checks <sys.base_prefix>/
libs and its python3.lib stub (each absence FATAL by name) and hands
the dir via CMAKE_ARGS -DQMN_PY_LIBS_DIR="..." (quoted for shlex);
the copy's option refuses unset/missing-stub by NAME and feeds
target_link_directories. Controls C-W13/C-W14/C-W14b + the driver-
helper probe, all with teeth; C-W7 Linux green. Consequence recorded:
FindPython attached NOTHING to Python::Module on this runner, so the
directive-resolved python3.lib stub is the ONLY Py_* symbol supplier -
consistent with the Py_LIMITED_API compile of the wrappers. THE TENTH
FINDING (run 87a1781): THE FIX WORKED AND THE WITNESS MOVED - the
runner LINKED `_qmn.abi3.pyd`, BUILT the wheel (`cp310-abi3-win_amd64`,
1 136 215 B) and INSTALLED it into the clean venv, then `import _qmn`
died: `ModuleNotFoundError`. THE FACE: Windows' import matcher knows
ONLY the plain `.pyd` suffix plus the consuming interpreter's own
tagged suffix (CPython dynload_win.c `_PyImport_DynLoadFiletab`) -
there is NO `.abi3` suffix on Windows, while Linux's dynload_shlib.c
HAS `.abi3.so` (which is why the shipped wheel's `_qmn.abi3.so` name
always worked); the name came from our own portcmake twin
(`SHIBOKEN_PYTHON_EXTENSION_SUFFIX ".abi3"` + the macro's WIN32
SUFFIX `.pyd`), a spelling the real PySide6 6.7.3 win_amd64 wheels
never use (read as witnesses: `Shiboken.pyd`, bare). Fixed in the
patched copy's if(WIN32) block (`OUTPUT_NAME "_qmn"`; the import
symbol `PyInit__qmn` does not move), and the driver now READS its own
artifact: `check_wheel_contents` prints every wheel entry and
requires exactly `_qmn.pyd` at the root before any venv dance (the
silent-zero law spent on the artifact). Controls C-W15 (fixture
presets the macro's `_qmn.abi3`+`.pyd` shape, the block resets it -
teeth: the one line removed brings the dead spelling back) + C-W16
(fabricated wheels, bad spelling FATALs by name) + the re-run C-W13/
C-W14/C-W14b/C-W12 + C-W7 Linux green. THE GREEN LINK IS NOW
WITNESSED (run 87a1781); the NAMED ABSENCE is the green IMPORT of
`_qmn.pyd` in the clean venv - next suspect named in advance: DLL
resolution at import (the shim's one-Qt preload is the mechanism).
THE ELEVENTH FINDING (run 3340ec6): THE TENTH FIX IS PROVEN (`_qmn.pyd`
6 477 312 B at the wheel root, `import qmn` GREEN) AND THE ELEVENTH
ARRIVED AT THE WITNESS ITSELF - the one-Qt count died:
`K32EnumProcessModulesEx failed`. The psapi twin of the /proc-maps
witness (written at WIN-1 - my "NOT in the driver yet" was WRONG,
corrected at the site) had NEVER RUN before. MECHANISM (ctypes docs;
no local Windows to reproduce - named absence, the runner is the
witness): no declared `argtypes` means ctypes passes the HANDLE as a
32-bit C int, x64 zero-extends, the -1 pseudo-handle arrives as
`0x00000000FFFFFFFF` - ERROR_INVALID_HANDLE. Fix: explicit
`argtypes`/`restype` on the three kernel32 doors; AND the witness got
RUNTIME TEETH - a blind enumeration would feed the copy count AND the
`Qt delta: []` reading a VACUOUS green, so `_loaded_paths()` now
SHOUTS `module enumeration BLIND` unless it sees `kernel32.dll` (the
zero-with-teeth law spent on the witness itself). Controls C-W17
(CONTENT pin: drop a declaration and the leg dies; Linux /proc leg
unchanged) + C-W7. THE GREEN SMOKE + PARITY + CONSUMER CHECK in the
clean venv is now the named absence - every build-side leg (generate,
patch, compile, LINK, wheel, contents, install, import) is a green
witness.
THE TWELFTH FINDING (run f920a98): THE ELEVENTH FIX IS PROVEN (the
one-Qt witness reads honestly on Windows - ONE `Qt6Core.dll` from
PySide6's own dir - and the signal legs ran), and the smoke died at a
SHELF PIN, not the wheel: the scratch uris in the G3/E2 legs were
Linux-shaped LITERALS over symbolic paths that never touch disk, and
Windows normalizes "/tmp/x" drive-relative (Qt answered `file:///C:/
tmp/...`). Fixed with per-platform independently written (path, url)
pairs - Linux literals byte-identical, Windows an explicit-drive
symbolic path; plus a STANDING leg: run_checks scans its own file
and SHOUTS at any leaked quoted absolute-tmp path (C-W18) - the scan
pattern is BUILT char by char, because a written pattern of its own
shape trips the text scan over itself (met twice locally before the
shape held). THE GREEN SMOKE + PARITY + CONSUMER CHECK stays the
named absence.
THE THIRTEENTH FINDING (run af5d515): the shelf legs are green on
Windows; the DAP-spawn PIN was the platform-bound half - `isDebugging
is True` after `startDebugging` is a LINUX face: Windows answers the
failed spawn INSIDE the call (qprocess_win.cpp setErrorAndEmit nests
through the whole gone-chain before the door returns), Unix defers it
to the event loop (childStartedPipe QSocketNotifier) - both READ at
qtbase v6.7.3; the trap that the blocking pipe read belongs to
`startDetached`, not `startProcess`, died as a wrong theory before
any fix; `enterFailed`'s once-per-episode guard keeps sessionEnded
exactly-once on both faces (checked at the source first). Final face
identical on both platforms; the intermediate state pinned PER
PLATFORM. Control C-W19 (flip the nt face back - the leg dies).
THE FOURTEENTH FINDING (run 66b9fa5): smoke AND parity are GREEN on
the Windows runner (the one-Qt witnesses read honestly, one copy each
- `Qt delta: []` is now a real reading); the LAST leg died because
consumer_port_check.py carried a SECOND hand-copied Windows
enumeration and the eleventh fix had landed in only the first copy -
the three-copies drift class, named here from the binding world.
Fixed to ONE shared copy: the consumer loads the sibling helper by
PATH via importlib (sys.path stays venv+wheel only), the BLIND
self-test rides along, the /proc regex half and the dead `import re`
dropped. Control C-W20 (consumer CODE carries no enumeration - the
scan STRIPS COMMENTS first, the u2G lesson re-paid on new ground;
teeth: re-inline a copy and it SHOUTS); Linux consumer ritual re-ran
green. THE FOURTEENTH FIX LANDED AND THE LAST LEG READ HONESTLY: run 74
(commit `a6e5e7f`) is GREEN END-TO-END on the Windows runner — smoke +
parity + consumer check all pass in the clean venv, the consumer one-Qt
leg names ONE Qt6Core.dll — and CAR WIN IS CLOSED 2027-01-02 with NO
version move (the `+qt67` identity tag is not a package bump); the
wheel is the job's uploaded artifact. GATE 8's two ordered cars (L67,
WIN) are COMPLETE as ordered. **GATE 8's TEST-PORTABILITY TAIL — the
named open item on the DISTRO CI legs — IS CLOSED 2027-01-02** (owner
ask «Осталось починить тесты для arch и ubuntu»; PLAN's close block
carries the three environment mechanisms and TWO DEAD THEORIES, each
retired with its control named VACUOUS): the pixel probes in
`tst_codeeditor` now OWN the environment the ink rides — its own main
pins the measured offscreen PALETTE on the QApplication (the palette is
an image lottery: this host resolves dark #323232/#ffffff, BOTH distro
twins resolve the light Fusion default, and every color pin was written
against the dark face), and points `FONTCONFIG_FILE` at
`tests/portable_fonts.conf` (include the system setup, override ONLY
rgba→grayscale — ubuntu's LCD fringes forged 71 false red pixels on
plain text); two fixture pins went font-relative (the popup slot owns
its height `pad + 21*lh − 4`; the diff-wrap band point rides the
fragment's LAST EDGE, not a fixed −4 px — a 1-px slip at cw=8.42 vs
8.39 was that leg's only real ubuntu face). NO version moved, NO
public/wheel surface, ctest stays TEN; the witness is host + the arch
twin + the ubuntu twin all at 10/10, controls C-P1/C-P9/C-P2/C-P5/
C-P6/C-P7/C-P3' with teeth (C-P4 is the dead theory — a cell-slide
nudge fix, VACUOUS, REMOVED; the ink-COVERAGE tolerance is HALF-ALIVE:
it has real teeth at `diffChromePaintPixels`' fixed-ink probe, where
DejaVu has no fully-covered pixel, and my first "VACUOUS" verdict there
was a wrong-slot control artifact — the law that a control must run
the slot that CONSUMES the mutation), the
battery's own v1 harness twice failing the mutation law at ITSELF
(`FAIL!  :` invisible to `^FAIL +:`, an empty-string revert anchor
leaking a mutation into the baseline) — recorded because the next
battery inherits the shape.
THE PREREQUISITE: GitHub CI sees only pushed state; in this leg the
pushes are the assistant's on the owner's instruction (done through
`87a1781`); the gate adds NO public C++/wheel surface — its deliverable
is WHEELS, the feature half is already shipped.
BEFORE IT: GATE 7 CLOSED 2027-01-01 AT v1.26.0 BY
OWNER DECISION (asked at CAR M's close, answered the same day — no fourth
car; the CLOSED banner rides the top of `PLAN.md`'s GATE 7 section): CAR S CLOSED at 1.24.0 — the ELEVENTH feature door
`LspHub::requestWorkspaceSymbol` (C++-only, the shelf literal STAYS 1.2.0) +
the quick-open `@` face (PLAN's CAR S record carries the close + the mv/
mtime restoration law); CAR P — per-producer problem marks + the owner's
gutter layout Y + the aggregated gutter tooltip — CLOSED at 1.25.0 (PLAN's
CAR P record carries BOTH machines, the flip pair for the I5 stripe law,
the pair-composition control lesson and the copy-restore harness law);
CAR M (the demo mirror, lifting GATE 3's S2/Py deferral) CLOSED
2027-01-01 AT 1.26.0 — pydemo mirrors qmn-demo DOOR-FOR-DOOR (the same
CLI flags, byte-copied Russian status strings, the LSP/DAP rides, the
`--tour` mirror; under identical scoping the two drivers' 14-row tables
are BYTE-IDENTICAL, and on live faces both agree leg-for-leg — PLAN's
CAR M record carries the close, the three NAMED CLI-audit findings, and
the Cyrillic-prefix bug the car owns); ALL THREE SEEDED GATE 7 CARS
(S, P, M) ARE CLOSED and THE OWNER ANSWERED THE GATE-7 CLOSE QUESTION THE
SAME DAY — GATE 7 CLOSES, NO FOURTH CAR;
M-4 (the PyPI publish) STAYS DEFERRED by the owner's А answer; GATE 4 CLOSED 2026-11-29 at `v1.20.0`; GATE 5 —
the USE train — CLOSED 2027-01-01 AT v1.22.0 by owner decision**: U0 CLOSED at
1.21.0, U1 DEFERRED at its opening, U2 CLOSED at 1.22.0 (all four machines;
LEDGER catch #6 CLOSED with the car; its line-ending finding stays a NAMED
ABSENCE); U3 the diff tab and U4 blame were NOT opened and are demoted to seeds
— the full close record + the three owner decisions are the CLOSED banner at
the top of `PLAN.md`'s GATE 5 section); GATE 6 — the WIDGET train — CLOSED
2027-01-01 AT v1.23.0 by owner decision: W0 CLOSED as an audit, W1 SHIPPED
at 1.23.0, W2 CLOSED as an audit, all three ordered cars complete — the
CLOSED banner rides the top of `PLAN.md`'s GATE 6 section). **THE THREE
GOVERNING OWNER DECISIONS
(2027-01-01): (1) ceremony = TOTAL MINIMUM — a clean build + green full ctest
is the whole close gate; mutation controls / RECORD blocks / the full wheel+
codegen+packaging+live-ritual ride are tools at discretion, never mandated;
close records are a paragraph. (2) THE FREEZE NOW COVERS ONLY THE WHEEL FACE —
the bound types/doors + the `qmn.Monaco` shim stay additive; the C++ API of
every layer MAY change BREAKING-STYLE with a MAJOR bump + fixing
`examples/consumer`; wrappability binds only doors that GO TO THE WHEEL; a
C++-only door is free again. (3) **GATE 6 CLOSED 2027-01-01 AT v1.23.0 — the WIDGET train, owner-
named 2027-01-01 and owner-closed the same day (the CLOSED banner is at the
top of PLAN's GATE 6 section): W0 grapheme clustering → W1 East-Asian cell
widths → W2 IME. THE W0 AUDIT CLOSED IT THE SAME DAY: the work SHIPPED AT M2 (motion/
clicks/word-motions/backspace/delete are cluster-correct via the PUBLIC
QTextBoundaryFinder — the opening's "no public cluster API" fact was WRONG,
corrected at the site); W2's frozen answer (inline preedit, buffer-clean,
dotted underline) is ALSO already the shipped shape (pre-audit recorded; W2
CLOSED AT ITS OWN TURN AS AN AUDIT, 2027-01-01 — verified leg by leg at the
current sites, ZERO code changed, NO version moved; THE CANDIDATE WINDOW is
the IM server's job (the view pins the anchor), no live IM in ctest by the
no-clangd class of law, the event's attribute-range fields honestly UNUSED). W1 CLOSED 2027-01-01 AT 1.23.0 — THE CELL AXIS IS
NOW THE GRID: a CLUSTER owns cells (EAW W/F = 2, combining 0, ambiguous 1,
emoji = 2 — the owner's answer; the table `src/view/CharWidthData.inc` is
generated by `tools/gen_charwidth_tables.cpp` from the machine's ICU 78.3
because unicode.org GETs die on this network), fed through ONE arithmetic
(`cumCells`/`colAtCell` per GeoSlot) into xInLine/xForCol/positionAt/caret/
selection/wrap map/anchors AND the paint (`paintGridLine` — one drawText
per cell plateau); pure narrow lines keep the ENGINE path bit-for-bit. THE
WRAP MAP NOW BREAKS CJK PER CLUSTER (QTextBoundaryFinder::Word — the v1
whitespace-only break set is RETIRED, the Latin punctuation/digit seams are
the accepted face); the M2 engine-advance pins FLIPPED as a named pair
(family = EXACTLY 2 cells, ink gap is the truth). Offsets + LSP positions
STAY UTF-16 (W0-A). NAMED ABSENCES: the diff ORIGINAL column keeps v1
engine geometry; IM-preedit offset stays engine advance; phantom cells
past the layout budget are 1 unit = 1 cell.** THE W1 EMOJI QUESTION WAS
ASKED AND ANSWERED THE SAME DAY (2027-01-01): emoji = 2 CELLS (wide = EAW W/F
OR default-emoji-presentation material; a VS16 forces the wide reading, the
text-presentation EPI like © ® ™ stay 1). THE ANSWER SET + the full audit
records are PLAN's "GATE 6" section.** **THE ORDERED TRAIN W0 → W1 → W2 IS
COMPLETE AS ORDERED AND THE OWNER CLOSED GATE 6 THE SAME DAY — NO TRAIN IS
OPEN; the next train is the owner's to name.** The carried seeds: U3/U4 (above),
symbol quick-open behind `LspHub::requestWorkspaceSymbol`, per-producer
diagnostics behind the LspHub/tasks coexistence limit, and GATE 3's
still-deferred S2/Py. All gate records — GATE 1–3 in `PLAN-archive.md`,
GATE 4–6 in `PLAN.md` — stay WHOLE as the layers' design record, not as
orders of battle.

- Gate 1 (editor v1) froze the public API at tag `v1.0`; Gate 1.5 (usability
  train M20–M24) closed 2026-11-12 at tag `v1.5.0`; **GATE 2 CLOSED
  2026-11-21** at tags `v1.9.0` + `v1.9.1` — the whole ordered train
  shipped: M25 soft wrap → M10 diff → M8 LSP/protocol (seven machines) →
  the glue shelf G1–G3 → **car 4 DAP (machines D1–D4, probe ritual green
  on lldb-dap AND gdb)**. **GATE 3 — decided the day Gate 2 closed (2026-11-21),
  CLOSED 2026-11-28 with S2/Py DEFERRED by owner decision**: debt paydown + the live showcase —
  eight ordered cars: defect pair (CLOSED at 1.9.2 — the core now carries
the lazy per-piece newline index) → M10b (CLOSED at 1.10.0 — WordDiff
inline wash + two Theme roles, the WEIGHTED diff row axis, original-side
wrap) → M8b (CLOSED at 1.11.0 — fold-provider seam, signatureHelp, LSP
inlay hints, pull diagnostics; the live clangd probe grew four legs, 11
steps PROBE-OK on clangd 23.1.5) →
  **multi-observer core (CLOSED at 1.12.0 — the ONE public widening is the
  attach ctor `CodeEditor(CodeDocument*, QWidget*)`: the core keeps an
  observer LIST (not a slot) and the document installs its own mux slot
  re-asserted LAST, the document owns ONE shared `HighlightEngine` whose
  viewport is a per-surface SET, and `LspHub`/`ProjectSession` go
  DOCUMENT-scoped — the view JOIN (one `didOpen`, one syncer, one version
  stream whoever types), paint fan-out over the view list, and the
  owner-death HANDOVER that keeps the wire and the feeds standing)** →
  **wheel-2 (CLOSED at 1.13.0 — `DapHub` crosses the wheel as the shelf's
  third Python member with NO new record type, `ProjectSession::
  editorsForUri` retires the DAP alias-paint divergence (breakpoint dots,
  dap diagnostics, the stopped band and the value hints fan out over EVERY
  live view; the DAP CARET stays OWNER-only and hands to the next view
  after a handover), and the three plain-typed ANSWER doors
  (`LspHub::answerShowMessageRequest` — resolved through `clientForSpec`,
  an answer door NEVER spawns a server — plus `DapHub::answerRequest`/
  `answerRequestError`) cross with ZERO codegen rejections while the 17
  `LspHub` feature doors STAY honest C++-only absences; the live DAP wheel
  ritual ran on lldb-dap AND gdb -i=dap, and the shelf literal made its
  first bump 1.0.0 → 1.1.0)** → **car S1 CLOSED at 1.14.0 — `qmn-demo`
  grows into the showcase IN PLACE, NO second binary: the `--diff` trio
  (original | modified | focused diff tab) with F7/Shift+F7 hunk chords
  (strict-edge, no wrap), the `--grammar` load/rebind door (loud refusal
  faces), `debugStep`/`debugContinue`/`debugStop` demo doors riding four
  NEW plain-typed `DapHub` control doors (`continueDebugging`/`stepOver`/
  `stepIn`/`stepOut` — Ready + stopped-thread gate, the thread memory
  retires on `continued`; wheel-side visible, the shelf's SECOND bump
  1.1.0 → 1.2.0, MINOR additive on the already-bound class), and
  `--tour` — the 14-row scripted pin table over a FROZEN built-in
  corpus (golden 15-span highlight table, byte-exact dapfake status
  walk, presence-shaped clangd/live-adapter legs; exit NONZERO at the
  first failed pin, honest SKIP reasons; a LIVE ritual, NEVER a ctest
  entry, while tst_demo pins the TABLE with the server legs forced
  off)** → S2 and Py are **DEFERRED by owner decision 2026-11-28**
  (the showcase-mirror story lost the dogfooding contest — the
  deferral + revisit records sit at their PLAN sections; pydemo keeps
  riding its headless close-ritual smoke either way) — **GATE 4 — OPENED
  2026-11-28 and CLOSED 2026-11-29 AT TAG `v1.20.0`** (the owner answered the
  I6-close question that day: the gate CLOSES, no car I7): the IDE dogfood
  train, `qmn-ide-demo`
  living ONLY on the exported surface; the deliverable is the LEDGER
  of API holes and the headless QtCore-only library seams it earns
  (first: `src/search/`); **cars I0+I1 CLOSED at 1.15.0 (2026-11-28,
  the pair-close as planned): I0 = the IDE skeleton — `qmn_ide_app`
  STATIC lib + thin `ide_main.cpp`, ONE project door (tree root +
  workspace root + `.qmn/lsp.json` fold on one door), the
  ONE-tab-per-path FOCUS law, the loud CLI root refusal, tst_ide's 11
  offscreen slots with the no-spawn law riding tst_demo's shape whole;
  I1 = the QtCore-only `src/search/` engine (a REAL export
  `qmn::search`, the paced SearchSession walk over signals,
  synchronous loud refusals, the wholeWordNestedSlide tripwire —
  REJECTED matches SLIDE, never jump; tst_search's 19 guiless slots =
  the naive-reference property pair on a fixed seed) + the IDE's
  Find-in-Files panel (rows/refusals/cancel/reveal pinned in tst_ide;
  the measured bench record: 81 ms generated corpus / 142 ms repo
  tree — the caps pinned in ctest, never wall-clock) — and **LEDGER
  catch #1 found and CLOSED the SAME car: `CodeEditor::setSelection`
  went PUBLIC** (the additive reveal channel; tripwire
  `tst_codeeditor::programmaticSetSelectionDoorReveals`; m7's
  no-three-copies rule rode); ctest is now NINE entries (`search`
  guiless + `ide` offscreen)** → **car I2 CLOSED at 1.16.0 (2026-11-28,
  the single-car close per the rhythm): quick-open (Ctrl+P) + the
  command palette (Ctrl+Shift+P) in the IDE, and the `src/fuzzy/`
  scorer promoted as the second born-headless lib (real export
  `qmn::fuzzy`, own GUITLESS ctest entry — the 10th; the law: max-total
  subsequence score, boundary/camelCase +4, adjacency a PAIR bonus +2,
  ties resolve to the lex-earliest position vector — pinned by a
  40 000-pair fixed-seed fuzz vs a brute-force full-enumeration
  reference); LEDGER catch #2 found and CLOSED the SAME car: the quick-
  open file pool had no enumeration face (`fileMatched`/`fileSkipped`
  carry only hit/skipped files) — the impossible-query workaround was
  NOT taken, `SearchSession::startList` + the `fileListed` signal
  landed additively (SAME walk/filters/pacing/stop faces, contents
  NEVER read; `fileListed` fires ONLY in list mode, the I1 signal
  contract pinned unchanged both ways); the chord-table audit rode as
  a TRIPWIRE (Ctrl+P/Ctrl+Shift+P/Ctrl+W mask against the view's frozen
  table: Key_P/Key_W absent from it; the popup's Esc is child-scoped so
  the view's Escape stays the editor's own); symbol quick-open DECIDED
  at the car — NOT shipped, the `requestWorkspaceSymbol` seed moves to
  I3 where the door gets asked; ctest is now TEN entries (`fuzzy`
  guiless)** → **car I3 CLOSED at 1.17.0 (2026-11-28, the single-car close):
  LSP DEPTH in the IDE — definition (F12), references (Shift+F12, the
  Find-in-Files panel's SECOND producer over the engine's own FileMatch
  currency, `resultsProducer()` says who owns the panel), rename (F2,
  applyReplyEdit ⇒ ONE undo group, a refusal keeps the overlay open), code
  actions (Ctrl+., applyCodeAction; a purely-command/create item stays
  honest VISIBLE and refuses THROUGH the applier — v1 never runs a server's
  arbitrary command), formatting (Shift+Alt+F, applyTextEditList) and the
  OUTLINE dock. The car's ONLY new shelf surface is the TENTH feature door
  `LspHub::requestDocumentSymbol` (the tenth FeatureHandler sibling — raw
  Reply, featureGate's LOCAL refusals, `documentSymbolProvider` gate,
  `initialize` now declares `textDocument.documentSymbol
  {hierarchicalDocumentSymbolSupport:true}`; it drops from the wheel BY TYPE
  ABSENCE, the shelf's TENTH honest C++-only absence, so the three codegen
  copies are untouched and the shelf literal STAYS 1.2.0 — additive but NOT
  Python-visible). Five new chords are mask-FREE (the view's frozen table
  binds no F12/F2/plain-F-with-modifiers/Ctrl+period); the outline's refresh
  POLICY is the app's (open / tab switch / 600 ms edit debounce / the dock
  button / the manual door / a palette command — the door has NO auto-feed),
  its refusals clear the dock LOUDLY, a generation counter retires
  superseded pulls, and a claimed document whose server is still handshaking
  gets a BOUNDED out-loud wait (10) because at the hub's door a slow server
  and a dead spawn wear the same -32002 face. Both wire shapes decode
  app-side (the flat SymbolInformation[] REBUILT from containerName by
  "last earlier namesake adopts" — the nesting face `outlineParentAt` is how
  that gets pinned). TWO real behavior fixes the drills earned: the session
  open lands BEFORE `tabs_->addTab()` (addTab's currentChanged used to fire
  the outline's first ask before the document was registered), and the
  outline never posts to the SHARED status bar (its own dock label is the
  face — tst_ide's project-message pin caught the steal). NO new VIEW API
  this car: the I1 `setSelection` widening carried every reveal; the app TU
  decodes wire positions through PositionConverter / `mirrorText` /
  `positionEncoding` (qmn_glue PUBLIC-links qmn_lsp) and stores NO
  protocol/lsp value in an app header. Far sides: the fakeserver grew the
  `documentsymbol`/`symflat` MARKER-PROTOCOL legs (the advertise block reads
  the client's hierarchical claim back; exit 2 on the OFF-provider wire),
  tst_lsp grew three machines (byte-pinned witnesses both shapes, the
  flush-before-ask proof, LOCAL refusals with the reqCount silence witness),
  and the live clangd probe grew definition/references/documentSymbol legs
  (PROBE-OK, 14 steps, clangd 23.1.5 — a LIVE ritual, never ctest).
  `requestWorkspaceSymbol` is STILL UNSHIPPED (no I3 feature asked for a
  workspace-wide list) — carried to the car that asks (symbol quick-open) and
  asked again at gate-close review; no Ctrl+click jump (no view click-out
  door, the app never steals the view's mouse); code-action rows are the
  answer's snapshot (no staleness guard app-side — the applier's version
  guard covers documentChanges only); ctest stays TEN entries (no new
  binary — the fakeserver is a support target, now also a dependency of
  tst_ide)** → **car I4 CLOSED at 1.18.0 (2026-11-28, the single-car close):
  TASKS + THE PROBLEM MATCHER in the IDE — `.qmn/tasks.json` read by APP code at
  the openProject door (ONE config door: tree root + workspace root + lsp.json +
  tasks.json), a `QProcess` runner that is NOT a terminal (one-shot, NO
  shell/PTY/stdin, `MergedChannels` for TRUE arrival order, one run at a time,
  NEVER auto-run, terminate→kill grace, dies at a project switch and at window
  close), the OUTPUT PANE as a REAL `CodeEditor` under the M19 read-only LOCK
  (readOnly is an OPTIONS knob — the view keeps its own setter private; the lock
  refuses typing/undo/redo while copy, selection and the programmatic replace
  stay free, and tst_ide pins that dogfood bet on the real editor), a paced
  WHOLE-TEXT REPLACE with a 2000-line tail cap and a VISIBLE hidden count (the
  APPEND door NOT taken — the close MEASURED it: ~236 µs per 2000-line replace,
  ~0.12 µs/line, so one burst per 60 ms pace is ~0.4 % of a core; the tail follow
  rides `setSelection` + the view's own `revealAt(…, Minimal)` — ZERO new view
  API), two matchers `gcc`/`msvc` (+ `none`) whose REGEX ARITHMETIC makes the
  cross-refusal SYMMETRIC (no name table), the noise a real build prints staying
  TEXT, and the PHANTOM row (a compiler naming a gone file) VISIBLE with
  `openFile`'s own loud refusal at the reveal; problems land in the SAME results
  panel as its THIRD producer (`resultsProducer()` gains "problems";
  severity/message live app-side in a parallel table — the search records
  UNTOUCHED) and in the M5 diagnostics feed tagged `source = "qmn-tasks"` riding
  the DapHub merge/restore posture (the pins merge over a foreign producer AND
  restore it exactly), with `LspHub`'s whole-list `published` paint EVICTING task
  rows recorded as the coexistence limit rather than pinned as a pass.
  `qmn::fuzzy`'s THIRD user = the task picker (the third popup on the I2 overlay
  law), TWO new chords (Ctrl+Shift+B / Ctrl+Shift+R — mask-free, the view binds
  NO Key_B/Key_R EVER). ZERO glue surface, ZERO new library, ZERO new view API:
  the `--codegen` rejected log is IDENTICAL to 1.17.0 (1825 rejected lines, 47
  generated files, ZERO app lines) and the shelf literal STAYS 1.2.0. Far side:
  `tests/faketask/` joins the CI-built spawn family (`QMN_TEST_FAKE_TASK` — the
  fakeserver/dapfake class, exit code the oracle, its TEXT the fixture the
  matcher eats, and it WRITES the file its own diagnostics name so the reveal leg
  gets a real file); NO PATH compiler is EVER spawned by ctest, while the
  real-toolchain story is the live ritual (real g++ over a seeded error: 2 rows
  out of 8 real lines, the never-invent law holding against a REAL compiler;
  PLAN's I4 record carries the repo-build numbers). THREE real behavior fixes the
  drills earned: ONE Esc QAction per popup (the picker's second made the shortcut
  map AMBIGUOUS — Qt matched NEITHER and the QLineEdit ate the Escape; the
  negative control re-ran and reproduced the failure), the project-switch reset
  ORDER (retire the finished run's faces FIRST, then kill — a killed live run's
  own testimony was being erased), and the paced replace's selection reset
  documented as v1's cost. THE THREE CAPS ARE CLASS CONSTANTS a test can NAME
  (`kOutputMaxLines` 2000 pane tail / `kProblemMaxRows` 500 PANEL rows /
  `kProblemFeedMax` 2000 feed — the panel cap never caps the gutter feed, and both
  skip faces ("ещё N не показаны", "(матчер пропустил N)") are pinned with a
  mutation control on `kProblemMaxRows`). THE CLI'S EXIT CODE IS THE TASK'S (0 →
  0, 1…255 VERBATIM — the far-side oracle law — anything else → 1 with the
  WHICH-kind truth in the printed summary; a wrapper that reports success for a
  failing build is a lie); a run NEVER saves or reverts a DIRTY buffer and the
  reveal rides the FILE's line number (pinned as the divergence, not smoothed
  over). tst_ide grew 28 → 44 slots, ctest stays TEN entries
  (faketask is a support target, also a dependency of tst_ide)** → **car I5
  CLOSED at 1.19.0 (2026-11-29, the single-car close): THE GIT CHANGE GUTTER,
  split by Design A (the owner's decision at the opening) — THE BASE LIVES IN
  THE VIEW, THE APP SUPPLIES TEXT.** View side: `setBaseText(const QString&)` /
  `clearBaseText()` / `refreshBaseChanges()` (the manual escape) + ONE new
  view-nested record `BaseChange{line, span, baseLine, baseSpan, kind}` with the
  nested `BaseChangeKind{Insert, Delete, Modify}` **read OFF the layer's counts**
  (a 0 count on one side is what makes a hunk pure; the view NEVER guesses) + the
  read doors `baseChanges()` / `baseChangesCoarse()` / `baseMarksStatus()` over
  `BaseMarksStatus{NoBase, Live, Stale, TooLarge, DiffMode}`. THE CAPS WERE
  CHOSEN FROM THE OPENING MEASUREMENT and are named class constants a test can
  NAME: `kBaseLiveMaxLines` 20000 (the debounced per-burst compute),
  `kBaseMaxLines` 200000 (the pair's absolute bound, ~90 ms), `kBaseDebounceMs`
  250 PRIVATE ON PURPOSE (an interval is a cost policy, NOT a number a test may
  chase); the pair is `max(buffer, base)` in LINES; a refused burst KEEPS its
  marks and says `Stale` (every later burst refuses again — Stale is never a
  one-shot label), the absolute cap refuses up front as `TooLarge`, and
  `TooLarge`'s precedence over `Stale` is pinned because a face naming the
  smaller number would lie about what the compute costs. THE GEOMETRY LAW HELD AS
  A TEST, not a promise: `gutterWidth()`, `contentLeft()`, `foldZoneLeft()` and
  the text's x are BYTE-IDENTICAL armed / cleared / coarse / stale / refused —
  the stripe paints INSIDE the existing frame (the fold zone's own left strip;
  the widget's own left margin with the gutter Off), ZERO new zone, ZERO
  mapping/geometry primitive, ZERO shift. Marks and diff mode are MUTUALLY
  EXCLUSIVE: diff mode SUPPRESSES the marks and KEEPS the base, `setBaseText`
  inside diff mode touches NOTHING (`DiffMode` IS the refusal's face), and
  `clearDiffDocuments()` restores the marks SYNCHRONOUSLY (no re-arm, no "when do
  they come back" race). **LEDGER CATCH #4 — `CodeEditor::baseMarksPending()` is
  this car's THIRD `CodeEditor` widening, found by a TEST's NEED and not by a
  feature ask**: a debounce is waited on through its OWN face, never through a
  magic 250 ms (I4's "never pin wall-clock" law), and the same face became the
  app's revert guard. Three theme routes (`BaseChangeAdded` / `BaseChangeModified`
  / `BaseChangeDeleted`) so the ink is theme-routed, not painted by a literal.
  App side: **`src/app/GitFace.{hpp,cpp}` (QtCore ONLY) is the READ-ONLY face** —
  three subprocess calls (`rev-parse --show-toplevel`, `show HEAD:<rel>`,
  `status --porcelain -z --ignored`), NEVER a mutation, NEVER auto-run, exactly
  THREE triggers (project open / the manual door / AFTER A TASK RUNS, because a
  task can commit), NO watcher and NO polling (the opening's limit, CARRIED BY
  NAME), and typing costs NO spawn (the marks move from the CACHED base string).
  `LC_ALL=C` + `LANG=C` + `GIT_OPTIONAL_LOCKS=0` are load-bearing at the site,
  and THE PARENT-PROCESS LAW IS NOW RECORDED: `QProcess` inherits the parent's
  signal dispositions and an offscreen GUI process HAS `SIGCHLD` blocked at the
  moment of the spawn, so a plain `waitForFinished()` never reaps and burns a FULL
  core at 100 % (90 s of wall-clock observed for a 4 ms command) — `runGit` drives
  its OWN bounded, reaping loop. EVERY REFUSAL IS A NAME (eleven: `no-project
  no-git no-repo no-blob untracked ignored binary too-large outside-repo timeout
  failed`) and the sentence is built in exactly ONE place; three rules are pinned
  as DATA: git's `"exists on disk, but not in 'HEAD'"` is `no-blob` and NEVER
  `untracked` (the wording also covers a STAGED-NEW file, which git counts as
  tracked — only the status map's `??` may say `untracked`); THE
  COLLAPSED-DIRECTORY INHERITANCE (git lists a new directory ONCE as `newdir/`,
  files inside inherit its XY by a prefix walk — never a code invented for a
  file); and **THE IMPOSTOR FACE** — an exit-0 `rev-parse` whose answer is EMPTY
  is `failed`, NEVER `no-repo`, because an unearned repository verdict about the
  user's tree is exactly the invention this car refuses. THE APP'S CAPS ARE
  CLASS CONSTANTS TOO, handed INTO the face by `setLimits` (`kGitBlobMaxBytes`
  4 MiB / `kGitStatusMaxEntries` 20000 / `kGitWaitTimeoutMs` 5000 /
  `kGitRearmMaxTabs` 16 — the face keeps NO second set of numbers), with the
  public `setGitCapsForTest` door re-handing small values so a cap can be MADE to
  fire; both skip faces are COUNTED AND SHOWN, and THE CAP DIVISION IS PINNED —
  the app's cap is BYTES, the view's is LINES. Tree colors ride a file-local
  `GitStatusDelegate` (deliberately NO `Q_OBJECT`) over Qt's OWN
  `QFileSystemModel` — APP CHROME, deliberately NOT a `CodeEditorTheme` role —
  with the wired face `projectTreeDelegateName()` (`"qmn.git.status"` answered by
  a `dynamic_cast`, `"qt.default"` when the wiring is gone) and the color table
  pinned as data (an INVALID `QColor` =
  clean/unknown = paint nothing). Nav is Alt+J / Alt+K (the view's frozen table
  binds NO `Key_J`/`Key_K` EVER, and the chord slot runs its NEGATIVE CONTROL AS A
  LEG — a bare `j` MUST type, or "the view typed nothing" is vacuous); the palette
  grew FOUR rows (now **20**) and **THE REVERT HAS NO CHORD, ASSERTED AS DATA**
  (`commandShortcutAt(18/19)` are empty strings) — a destructive act in v1 is a
  door + a palette row, never a mistype away. Revert goes through the
  ALREADY-PUBLIC `applyTextEdits` as ONE undo group per shape, behind a guard
  chain that refuses LOUDLY on an uncached base / a pending recompute / any status
  but `Live` / a record that fits neither side (the view never clamps its marks, so
  the app refuses instead), and its line math rides `document()->lineText()`
  because `lineLength` is PRIVATE and the exported-surface law is the reason (car
  I3's precedent). THE GIT SPAWN LAW, pinned: ctest spawns git ONLY over a scratch
  repo the slot itself builds (`git init` + `-c user.name/-c user.email` + a
  commit, in a `QTemporaryDir`), NEVER this repository and NEVER a user tree; where
  git is absent the expectation ADAPTS BY NAME (`no-repo` → `no-git`, both NAMES,
  never a fake pass), and the pathological faces (`timeout`, `failed`) come from
  FAKE tools on PATH — including the fixture law the swap itself taught: a
  stuck-`git` script must call `/usr/bin/sleep` ABSOLUTELY, or the slot's own PATH
  swap makes `sleep` unfindable, the script exits at once with an EMPTY answer and
  the leg silently pins the impostor face instead of the timeout it claims (the
  leg now pins BOTH ends of the wait: it never hangs AND it actually waited).
  **19 C++ MUTATION CONTROLS RAN: 17 WITH TEETH, 2 RETIRED AS VACUOUS AND NAMED**
  (the retired two: the project switch's map clear alone, and the `Insert`-only
  theme-role remap — the ink pin rides a MODIFY hunk), and every failure is listed
  at the pins, in a pointer block at the end of each test file. THE WHEEL HALF
  ADDED THREE MORE CONTROLS, all three with teeth (the record-face kind flip, the
  injected shim name, the typo'd raw door name — see the wheel bullet). FIVE
  behavior fixes the drills earned: the
  lying `""` probe face for an UNOPENED project, one of git's two no-blob wordings
  missed, the dock label and the `gitSummary()` door having two sources, the
  impostor probe, and `gitBaseFaceForPath` letting a stale/absent per-path entry
  OUTRANK the repository's own answer. **THE WHEEL CROSSING WAS TAKEN** (the
  opening said the three-copies law fires, and it did — but the THIRD copy needed
  NO EDIT, because the record lives in an already-listed header: the 1.6.1 drift
  shape IN REVERSE, recorded so the next car reads the shape and not a scare):
  the rejected-function log is BYTE-IDENTICAL to 1.18.0 (1825 lines; the new
  surface is ABSENT from it because it CROSSED), the generated list grows by
  EXACTLY TWO names (one TU + its header; the two nested enums ride the OWNER
  class's TU — no file of their own), the TU name was predicted from the pattern
  and CONFIRMED against the file list before compiling, and the crossing is
  pinned FROM PYTHON (a `_smoke_checks.py` leg with a control that proves it has
  teeth, plus a parity-test honest-absence PAIR: `qmn.Monaco` gets NO
  change-gutter name at all — qtmonaco has none — while raw `qmn.CodeEditor`
  carries the whole set). **THE SHELF LITERAL STAYS 1.2.0**: the codegen log, not
  the intent, decides the class, and this car's new surface is a VIEW-nested
  class, not glue — the shelf's own literal is not this car's business at all,
  and the installed package reads `qmnConfigVersion` 1.19.0 against
  `qmnGlueConfigVersion` 1.2.0). `--git-report <dir>` is the LIVE
  RITUAL's face, NEVER a ctest entry (its exit code: 0 = the report RAN, a
  reported refusal is the TRUTH; 1 = the ask was impossible). Over this repo it
  read 30 status entries + 12 files armed mid-car and 36 + 12 at the doc-final
  tree, the report's OWN caps (50 rows / 12 files / 8 rows per file) printing
  their excess, and the wall-clock pair (1.40 s / 213 ms) is the run class, never
  a budget.
  tst_codeeditor grew 12 legs (305 passed / 0 failed / 2 skipped — the 2 are the
  pre-existing X11-primary pair; eleven of the twelve new legs + three pre-existing
  base/font/theme legs run as a 14-leg group in 1.58 s standalone), tst_ide grew
  44 → 59 slots (61 lines incl. init/cleanup), and **ctest STAYS TEN entries at
  10/10** (six runs of the final binary tree read 138.5 / 137.0 / 133.8 / 134.1 /
  133.6 / 133.6 s — wall-clock, never a pinned budget);
  BLAME stays OUT of the gate by owner exclusion, and the ordered train
  I0…I5 is now COMPLETE as ordered — **the owner ANSWERED the I5-close question
  (2026-11-29): GATE 4 does NOT close yet, car I6 (diff-export) IS THE OPEN CAR.**
  Its opening record (PLAN's I6 section, written BEFORE any code): catch #3 is
  answered AT THE GATE LEVEL (the `qmn::diff` promotion to a real export is a
  gate decision, and the gate made it — executed by machine J1: `EXPORT_NAME diff`
  + installed `LineDiff.hpp`/`WordDiff.hpp` + a THIRD external `examples/consumer`
  smoke TU, `qmn_view`'s INSTALL_INTERFACE re-named, `tst_diff` already a ctest
  entry so ctest STAYS TEN), the app-side consumer is ONE visual face only — a
  renamed file's GUTTER armed from `git show HEAD:<old path>` (NO fourth git call,
  NO tree-face change, `GitStatusDelegate`/`gitTreeColorFor` untouched, and the
  view stays VCS-BLIND: the word "rename" never enters a view type), the wheel
  crossing is TAKEN as the biggest yet (raw `qmn.LineDiff`/`qmn.WordDiff` = TWO
  owner classes + SIX nested records = EIGHT bound types, plain-Qt, no QObjects;
  **the shim gets NOTHING** — qtmonaco has no diff arithmetic, so an invented
  `Monaco.diff_lines` would be a fake parity hook), blame STAYS OUT (the exclusion
  not lifted; the record writes only that the exported layer is what a future
  blame train would stand on), and **NEW LEDGER CATCH #5 OPENED AT THE OPENING**:
  the `_qmn` extension has NO link home for the diff library (since 1.19.0
  `qmn_view` PRIVATE-links it and CMake drops a PRIVATE archive from a STATIC
  export ⇒ an undefined-symbol failure at WHEEL IMPORT, the 1.7.0 drift class on
  the LINK side) — fixed at the wheel build, proven ONLY by an import+codegen
  PROBE as J3's FIRST leg, and this is the first car since G3 that edits all THREE
  copies. Machines J1 promotion / J2 rename arithmetic + arming (every limit a
  NAMED class constant; ambiguity and over-cap and binary all refuse BY NAME; the
  threshold VALUE is an owner question at J2's opening, never a borrowed default) /
  J3 the crossing; NO code until the machines are read. **J1 LANDED 2026-11-29
  (the promotion is in the installed artifact, the third consumer leg runs in BOTH
  CI jobs, `tst_diff` grew its two Σ-symmetry slots, and five mutation controls ran
  — four with teeth, C5 retired as VACUOUS); J2 LANDED 2026-11-29 (its own close
  record is PLAN's "J2 CLOSED" block; the CAR stays open on J3)** — its threshold
  VALUE and the report face, BOTH ANSWERED at J2's opening on 2026-11-29 and
  NEITHER borrowed: the threshold is **0.70** as
  `IdeWindow::kRenameMinSimilarityPermille = 700` over INTEGER PERMILLE
  `1000×(denom − D)/denom`, `denom = max(lines(old), lines(new))`,
  `D = Σ hunk(originalCount+modifiedCount)` (the Σ identity machine J1 pinned from
  the INSTALLED headers, spent here for the first time; integers so a pin can NAME
  the number a threshold compares — a float near the edge is how a test goes quietly
  true; git's 50 % is a borrowed default this project refuses; a wrongly armed base
  is a story about another file), the caps are **20 candidates PER SIDE + 100 pair
  COMPUTES** (`kRenameCandidateMax`/`kRenamePairMax`, owner-chosen from the cost
  curve), and `--git-report` **DOES** grow the rename face with the caps counted and
  shown — over this repository the honest answer is ZERO candidates (the report at
  this car's own tree prints `rename-no-candidate (3)` for the car's own three
  untracked files, exit 0). **J2's OPENING PROBE FOUND THE TWO FACES and the code
  honours them: a STAGED rename arrives from git as the pair ALREADY NAMED
  (`R  <new>` + NUL + the ORIGINAL path — a field the I5 parser deliberately skips
  today), while a rename the user made in the worktree arrives as TWO UNLINKED
  ROWS (` D x` and `?? x2`) with nothing linking them, so the 0.70 arithmetic runs
  ONLY where git stayed silent and a git-declared pair is READ BACK, never
  re-derived (live witness: `1000‰, git` with **сравнено пар 0** — zero
  computes); the 4 MiB blob cap + the NUL-bytes binary test now apply on the
  WORKING side too, because before this car only `headBlob` refused a binary and an
  untracked file is read from disk, not from git (control C8b makes the half-true
  sentence visible).** THE PAIRING IS A NEW APP TU, `src/app/RenameMap.{hpp,cpp}`
  — the ONLY TU in the repo that includes `diff/` (control C13 gives that pin
  teeth) — `qmn_ide_app` links `qmn_diff` PRIVATE (the I1 `qmn::search` precedent),
  `GitFace` stays a client of NO qmn layer and only learns to KEEP the `R ` row's
  original path (`renameOrigin`/`renameNewPaths`/`renameOldPaths` +
  `statusPathsAbsolute()` + `blobMaxBytes()` read-back), and the pass runs ONLY at
  I5's THREE triggers (project open / the manual door / after a task run) — NO
  watcher, NO polling, NO re-pair at the tab door (control C10's failure IS one
  spawn per file open, forever). THE ARM DOOR IS NOW PAIR-FIRST: a moved file's base
  comes from the OLD path's blob, asking `headBlob` about the NEW path answers
  `no-blob` (true of the path, false of the file), and the marks are the USER's
  edits — byte-pinned as ONE modify block (lines 3–4) + ONE insert (line 12) over a
  git-named pair, with the worktree pair pinned as the CROSS-WITNESS that the app's
  Σ and the VIEW's marks agree over the same pair. **EVERY refusal wears a
  `rename-` NAME so the pairing's vocabulary never masquerades as I5's base
  vocabulary** (`rename-ambiguous` in BOTH directions — forward 1 refusal, reverse 2,
  the split case; `rename-coarse` where `budgetExhausted` is TRUE and the sentence
  names the layer's own 2048-edit budget, read BACK via `RenameMap::autoEditBudget()`
  — no second copy of the layer's number; `rename-cap` counted and shown on BOTH
  sides; `rename-dissimilar` where the permille ratio falls under the threshold;
  `rename-binary`/`rename-too-large`/`rename-unreadable`/`rename-empty-pair`/
  `rename-no-candidate`), AND **THE CAR FOUND ITS OWN HONEST ABSENCE:
  `rename-unseen`** — `faceFor` used to answer `""` for a path the pass never
  considered, which is the SAME face a standing pair answers, and a door that cannot
  tell "the app vouches for this pair" from "the app never looked" lies by silence;
  the arm door reads `oldPathFor` directly instead of inferring a pair from an empty
  face, and the tab's truth line prints ONLY a refusal sentence. THE SPEND,
  MEASURED: the arithmetic is NOT the cost (one pair at 10 950 lines = 14 ms, 100
  heavy pairs = 300 ms AT the cap) — the SPAWN is (each old-side read is a `git
  show` at 2.7–4.3 ms, car I5's pair), so old-side blobs are MEMOIZED per pass and
  the candidate cap is what bounds the multiplication. **17 CONTROL RUNS, 16 WITH
  TEETH, 1 RETIRED AS VACUOUS AND NAMED — and the vacuous one REPAIRED A PIN:** C12
  injected `int renameHack() const;` into a view header and the grep-as-data leg
  stayed GREEN, because a word-BOUNDARY regex never sees a word FUSED into an
  identifier; the scan was rewritten to IDENTIFIER PIECES (the camelCase/`_` seams),
  the only reading that catches `renameHack` AND stays silent over the view's own
  honest vocabulary (`GutterDigits` = "dig-GIT-s", `captureName` = "capt-REName" — 9
  false hits under a plain substring scan); the re-run plus C12b (`repoRootFor`) and
  C15 (`int git() const; int untracked() const;`) all shout by name. That leg ALSO
  runs the SAME scan over `src/app/GitFace.hpp` as an INLINE CONTROL — a zero over
  the view headers means nothing if the scan sees nothing anywhere. THE TREE-FACE
  LAW HELD AS DATA: an `RM` row answers car I5's `modified` face exactly as before,
  `GitStatusDelegate`/`gitTreeColorFor` untouched, the view's public headers carry
  ZERO VCS pieces and ZERO `#include "diff/`, `setBaseText`/`clearBaseText`/
  `refreshBaseChanges` remain the whole view interface, and THE VIEW NEVER SPAWNS —
  the app hands it TEXT. NO new view API, NO new chord, NO new ctest entry. **SIX
  FIXTURE DEFECTS THE DRILLS CAUGHT, each recorded because the next car's fixture
  inherits it:** `QByteArray::replace` MUTATES (the first corpus helper returned 40
  copies of ONE line and the dying pin blamed the LAYER's tie-break — the LAYER was
  innocent), `QByteArray("A\0B\0C\n")` from a char* is strlen-truncated (the HEAD-side
  binary fixture committed TEXT and pinned NOTHING — use the size form), an
  uncommitted `.qmn/tasks.json` inside a scratch repo is itself an added CANDIDATE
  row, a line-0 edit is a TIE-BREAK not a story (no anchor above it; kind pins live
  at INTERIOR edits), an UNOPENED path answers the ABSENT reading `no-blob` so an
  `untracked` pin opens the tab first, and the `rename-unseen` face above — plus a
  real one-line app defect the LIVE report caught BEFORE any test: a backslash-`%%`
  in the dissimilar sentence, GCC swallowed the escape and the face printed "70%%".
  **AND THE INCIDENT THIS CAR OWNS:** a scripted region edit copied ~65 000
  characters of `tst_ide.cpp` (a python `index()` pair evaluated in the wrong
  order), the control script then matched the COPIED region, and the repair was
  PROVEN by a diff-vs-HEAD count — 842 added, ZERO deleted; the law that came out:
  scripted text surgery on a file that carries the car's uncommitted work is
  followed by a diff-vs-HEAD add/delete count, NEVER by a checkout. tst_ide grew
  59 → 70 lines (nine `i6…` slots), **ctest STAYS TEN entries at 10/10** (the
  pairing adds no binary; last full run 134.63 s, wall-clock, never a budget), and
  the live `--git-report` ritual ran green over this repo + six scratch repos with
  its OWN named report caps (12 pair rows / 12 refusal rows, excess printed). **J3
  IS THE OPEN MACHINE**: the wheel crossing is the biggest yet (raw `qmn.LineDiff`/
  `qmn.WordDiff` = TWO owner classes + SIX nested records = EIGHT bound types,
  plain-Qt, no QObjects) — and it LANDED 2026-11-29, closing the car at 1.20.0.
  **THE CROSSING IS NOW PINNED FROM PYTHON, AND THE MACHINE'S MOST VALUABLE OUTPUT IS
  A FACE ABOUT THE ENGINE THAT NO C++ TEST HAD PINNED BEFORE.** The codegen PROBE ran
  FIRST and all THREE copies grew (the typesystem's new `<namespace-type name="diff">`
  with the two owner classes + six nested records; `bindings/CMakeLists.txt`'s two
  HEADERS entries and NINE predicted `_generated` TU names; and
  `build_in_container.sh --codegen`'s header list — the first edit of that third copy
  since G3): the generated set moved **44 → 62 by EXACTLY the nine predicted
  `.cpp`/`.h` pairs with ZERO files lost**, the predictions CONFIRMED against the
  generator's own file list BEFORE compiling, and **the rejected-FUNCTION set is
  BYTE-IDENTICAL to the archived 1.19.0 (1825 lines, `comm` empty both ways) with ZERO
  `qmn::diff` lines in it** — every door the layer ships CROSSED. CATCH #5 CLOSED
  WITHOUT A LINK LINE: `nm -DC` on the 1.20.0 wheel reads ZERO undefined `qmn::diff`
  symbols and TEN defined `init_qmn_diff*` symbols whose wrappers CALL those entry
  points FROM Python and ANSWER, so the opening audit's `$<LINK_ONLY:…>` finding STANDS
  as the close record and the ledger keeps its shape: an opening audit predicting a
  LINK hole must read the ARTIFACT and the PROPAGATION MECHANISM, not only the export
  line. **THE WHEEL CAUGHT A REAL HOLE IN THE LAYER: the six nested records had NO
  `operator==`** — every OTHER bound record carries one and Shiboken turns it into
  `__eq__`, so a Python comparison of NON-EMPTY record lists fell back to IDENTITY and
  such pins were VACUOUS (the first wheel run proved it by failing). The operators are
  additive, under the car's clause (a new face in this layer only when a CONSUMER OF
  THIS CAR asks — the wheel leg asked), and they carry a library-face witness: the new
  `tst_diff` slot `boundRecordFacesCarryValueEquality` (five single-field flips per
  kind, `Row`'s `-1` blank cells as ORDINARY members, record-of-records equality — a
  defaulted compare that skipped a field fails HERE, not at import) plus control **C19**
  (remove one operator: the test STOPS COMPILING, `no match for 'operator=='` named at
  the lines). **THE FACE THE WHEEL FOUND ABOUT THE BUDGET FLAG — a REFINEMENT of J1's
  "an exhausted result does not lie about COST", which turns out to be HALF the face** —
  pinned at the library by the second new slot `exhaustedFlagIsAboutTheSearchNotTheShape`:
  (1) **the flag is a claim about the SEARCH, not about the ANSWER** — `k1 m1 m2 k2` at
  budget 3 answers THE SAME hunks AND THE SAME rows and the same Σ=4, and only
  `budgetExhausted` moves, so "exhausted" means "no minimality guarantee", never "this
  shape came out coarse"; (2) **once the flag is set, Σ IS AN UPPER BOUND AND IT CAN
  OVERSTATE** — a pair whose true script is TWO separate single-line edits answers ONE
  merged block with Σ=6 against the true 4 (the budget BOUNDARIES read off a probe: that
  pair exhausted at 3 / clean at 4; an 8-line disjoint pair exhausted at 15 / clean at
  16). Which is exactly why the IDE's rename arithmetic refuses a coarse pair BY NAME
  (`rename-coarse`) instead of feeding Σ to the similarity ratio — a law J2 shipped
  before J3 knew why. **`kAutoEditBudget` DOES NOT CROSS, and the ABSENCE is pinned by
  NAME** on both classes (`dir()` of the installed classes shows only the doors and the
  nested types): a limit is C++'s cost policy, the Python caller commands the budget
  through the DOOR, and the legs pin the FACE and never the NUMBER — `kBaseDebounceMs`'s
  law in its wheel form, `RenameMap::autoEditBudget()` the C++ read-back. **THREE OF MY
  OWN PINS FAILED AGAINST THE REAL LAYER and the record carries them**: the budget-0
  fallback does NOT change the shape of a one-hunk pair; a budget EQUAL to the distance
  is not always enough (3 is exhausted for a D of 4); and a guard written `x != y or
  flag` was vacuous in the other direction. The law that came out: **mirror every wheel
  pin at the LIBRARY face FIRST** (`probe_budget.cpp`, `probe_word.cpp`, then
  `probe_pins.cpp` asserting the whole expectation table against the built archive) **and
  only then spend the wheel run.** THREE WHEEL CONTROLS WITH TEETH, on COPIES against
  the INSTALLED repaired wheel, cwd=/tmp, repo off `sys.path`: **W1** flip an expected
  hunk boundary → exit 1 and the AssertionError PRINTED the real table; **W2** INJECT
  `Monaco.diff_lines` on the shim → the honest-absence loop shouted; **W3** TYPO a raw
  door (`tokenize` → `tokenizeX`) → the presence loop shouted; each followed by the
  UNMUTATED copy going GREEN. **TWO CONTROL-HARNESS FAILURES, RECORDED BECAUSE THEY ARE
  THE CLASS OF NOTHING THIS CAR REFUSES:** the bash harness died on SHELL QUOTING
  (`syntax error near unexpected token (`) and produced NO verdicts at all, and its
  python replacement's injector never matched (`anchor: 0`) yet the run CONTINUED with
  an UNMUTATED copy and REPORTED W2/W3 AS VACUOUS — a verdict about its own quoting, not
  about the pins — while its "clean baseline" died at exit 2 on a missing scratch dir, so
  that green witness never existed either. The third harness hands the WHOLE driver to
  the container OVER STDIN (no `-c` nesting, no quote layers), mutates with plain heredoc
  python on COPIES, and makes the injector's anchor assertion **FAIL THE LEG**: all three
  controls then had teeth and both baselines were green. THE LAW: **a mutation harness
  must fail its mutation, never report through it.** THE CODEGEN AUDIT IS READ BOTH WAYS
  with the same treatment: **C17** deletes the typesystem's `<value-type name="Row"/>` →
  the generated list loses EXACTLY `qmn_diff_linediff_row_wrapper.cpp` + `.h` (62 → 60)
  while `bindings/CMakeLists.txt` STILL lists that TU (the 1.7.0 drift shape reproduced
  from the file list — the shape that configures CLEANLY and silently compiles nothing
  for the type); **C18** injects an UNWRAPPABLE door
  (`probeUnwrappable(std::function<void(int)>)`, include added so it really parses) → the
  rejected log grows by EXACTLY ONE line naming the door (1825 → 1826) while the file
  list is UNCHANGED (the door drops, the types stay) — the control that gives the "ZERO
  `qmn::diff` lines in the rejected log means everything CROSSED" reading its teeth,
  because without it an empty log could just mean the log is blind. Both reverts are
  TARGETED PATCHES with the injected text's hit count asserted, and the unmutated re-run
  restored 62 files / 1825 rejected lines EXACTLY; **the C18 RESIDUE LESSON:** an earlier
  attempt's revert tripped on a unicode em-dash in my own comment text and the injected
  door STAYED in `src/diff/LineDiff.hpp` until it was removed by patch and verified
  absent by grep — a harness that mutates and does not revert is worse than no harness.
  THE SHIM mirrors the TWO OWNER CLASSES only (`__all__` now TEN names; the six records
  ride INSIDE the classes, the I5 `BaseChange` shape; the raw module path is
  `_qmn.qmn.diff.LineDiff` and the identity `is qmn.LineDiff` is pinned BOTH ways off the
  installed wheel) and **`qmn.Monaco` GETS NOTHING**, pinned as the honest-absence PAIR:
  EIGHT invented snake_case names absent from the instance AND from the class, SEVEN
  names absent from the module root, NINE raw names present on the two classes, plus the
  negative half (`qmn.LineDiff` carries no `diff_lines`). THE DIFF CLASSES' IMPLICIT
  DEFAULT CTORS ARE NOT REMOVED — the wheel does not hide what C++ hands out, the
  instance carries NOTHING, and the smoke pins the trivial isinstance instead of
  inventing a refusal (unlike the view's editor-owned ctors, where a garbage-collected
  owner would decide car D's lifetime contract badly). **THE PYDEMO HUNK DOOR (the
  owner's answer at J3's opening) RUNS ON THE SHIPPED WHEEL:** `main.py --diff-hunks A B`,
  handled BEFORE any `QApplication` because it touches NO widget — the whole
  consumer-ask the crossing exists for; it walks hunks as records, recomputes **D = Σ IN
  PYTHON** (the THIRD independent witness: J1 from the installed headers, the app's ratio
  math, here a re-derivation from the returned records), counts the alignment rows and
  their -1 blank cells, feeds the FIRST modify-hunk's line pair to `WordDiff` (printing
  the honest absence when the pair has none) and shows `tokenize` tiling the first line;
  **exit 0 = the walk RAN** (a zero-hunk pair prints "изменений нет (истина, а не
  отказ)" — the TRUTH, not a failure, the `--git-report` posture), **exit 1 = the ask was
  impossible**; its ONE cap (20 hunk rows) is a named constant with the excess COUNTED
  AND SHOWN, and every printed number was cross-checked against the same pair computed
  through the C++ library. Never a ctest entry. **ctest STAYS TEN entries at 10/10**
  (134.43 s at the code close, 135.15 s on the final doc-tree run — wall-clock, never a
  pinned budget), `tst_diff` grew **25 → 27
  slots** (27 → 29 in the binary's `Totals:` line, the reading J1's record used), and the
  packaging smoke re-ran against a fresh `cmake --install` of THIS tree with all THREE
  consumer legs green (diff, glue, core — each exit 0) and ZERO `internal_diff` hits in
  the installed `qmnTargets`. **THE VERSION PAIR MOVED AT J3, NOT AT THE CLOSE — A
  DEVIATION RECORDED AT THE SITE:** a crossing needs a wheel to probe and a wheel whose
  version never ships is the 1.8.0/1.9.0 artifact-ambiguity class, so the TWO package
  literals plus pydemo's fourth went 1.19.0 → 1.20.0 TOGETHER, which is the law the 1.9.0
  audit actually pinned. **CATCHES #3 AND #5 RECORD CLOSED AT THIS CAR'S CLOSE** (#3: the
  promotion in the installed artifact + the external consumer TU + the wheel's eight
  bound types answering from Python — a catch closes when a project OUTSIDE this
  repository asks the layer and gets an answer, not when a CMake line changes; #5: the
  wheel witnesses above), so **THE LEDGER HAS NO OPEN ENTRY at the I6 close** (#1/#2/#4
  closed in their own cars) and **THE GATE 4 QUESTION IS THE OWNER'S, ASKED AT THE CLOSE:
  does GATE 4 close, or grow a car I7?** **THE OWNER ANSWERED IT THE SAME DAY
  (2026-11-29): GATE 4 CLOSES, NO CAR I7** — the annotated tag `v1.20.0` and the push
  are the owner's act, done on the owner's instruction. **NO TRAIN IS OPEN: the next
  train is the owner's to name**, and the seeds its opening record would read are
  already written down (symbol quick-open behind `LspHub::requestWorkspaceSymbol`, the
  per-producer diagnostics replace the LspHub/tasks coexistence limit needs, the
  grapheme train, a blame train standing on the exported `qmn::diff`, and GATE 3's
  still-deferred S2/Py).** NO terminal
  by owner
  decision; the frozen-surface/additive + wrappability + skip-honesty laws ride
  UNCHANGED** → Grapheme segmentation
  is OWNER-EXCLUDED from this gate (its own future train — the README
  not-implemented record stays). The full design record is the
  **`PLAN-archive.md`** "GATE 3" section — read it (and the "GATE 2" records
  it consumes, also in `PLAN-archive.md` since the 2026-11-30 split; GATE 4's
  records LIVE in `PLAN.md`)
  before starting a car. Never start work for a later gate while an
  earlier one is open.
- **GATE 5 CAR U0 CLOSED 2026-11-30 at 1.21.0** (the USE train's first car:
  inlay DISPLAY MODE + the anchor PAINT POLICY; machines U0-1 view d4e0095,
  U0-2 app/IDE cc2f9d9, U0-3 wheel+close in the 1.21.0 close commit — the
  close records RODE THOSE COMMIT MESSAGES with PLAN carrying the site
  stamps, the I6 machine-record shape spent on a USE car). THE VIEW LAW:
  `InlayHintsMode{Off,Always,WhileCtrl}` on CodeEditorOptions (DEFAULT Always
  = shipped behavior minus the overlap) + paint-time policy — an EOL anchor is
  FREE (producer-blind: a DapHub stop value rides it, a face not an exception),
  a whitespace run ≥ label length FREE, an anchor ON TEXT (the measured 93%
  that opened the car) or a short run or a fold-hidden line HIDDEN, never
  shifted, never clamped (virtual space is CAR U1's business; until then the
  hidden hint is honestly ABSENT) — + the two int count doors + the view's own
  Ctrl counter (by-KEY, autoRepeat-ignored, focus-out reset); the view NEVER
  rewrites the fed list (hide is paint policy). THE NESTING FACT the code
  proved: the enum CANNOT nest in CodeEditorOptions (include cycle; a nested
  scoped enum is not forward-declarable) — it nests in `CodeEditor`, the
  literal I5 `BaseChangeKind` shape, and the PUBLIC door stays options-only
  (M19). THE APP FACES (the owner's four answers): ONE face builder (the
  git-summary one-place law), the zero-paint status post ONCE per project-open
  at the tab door — **the app has NO hint-feed event to react to; "at the
  first zero-paint feed" reads as "the first DOOR event finding a settled
  zero-paint truth"**, the post rides ONE zero-delay flight because openFile's
  own focus line lands AFTER currentChanged returns (the ordering face,
  control C-A2), the latch is the nag's ONLY guard because the hub and its
  feeds SURVIVE a project switch (car I5's session law); the .clangd
  recommendation gate carries a FOURTH reading the code found —
  `mode == Always` (blaming the tree for a mode the USER chose is the
  invention this gate refuses; the detector reads at ask time, never cached);
  the IDE NEVER writes `.clangd` (absence pin: scratch tree byte-unchanged
  after every ask); the IDE has NO settings dialog (the knob's lever is the
  palette cycle row + face doors; U2 opens the file-backed face). THE
  FAR-SIDE FIXTURE FACT: the fakeserver's RET anchors sit at token lines' EOL
  — FREE — and OUT ALWAYS clamps to the document END, also free; a zero-paint
  face under Always is IMPOSSIBLE on plain text with the CI fake — the fixture
  arms `foldingrange` AND closes a fold through the view's own `toggleFold`
  (3 fed → 0/3); the no-fold control answers 4/1 (the single hidden hint is
  ` <h> ` at 0:0 ON TEXT); fold-armed-but-OPEN answers 1/2, the truth at that
  moment. THE WHEEL (U0-3): ONE `<enum-type>` line and NOTHING else — the
  I5 nested-type law held exactly (the other TWO copies untouched, zero new
  `_generated` files, file list STAYS 62); the codegen audit ran THREE times
  (reconstructed v1.20.0 BEFORE witness, AFTER, restored-after-revert —
  rejected-set md5 7d0750741faa9081cb20e4097be1d991 byte-identical; **the
  archived 1825-line baseline FILE IS GONE (it lived in /tmp/opencode,
  cleaned) and NO transparent count reproduces "1825" at the reconstruction
  (the raw set is 1844 lines INCLUDING the generator's 8 `*` separator lines
  and 7 blanks) — the identity claims ride md5/comm against the RECONSTRUCTED
  witness, and the close record says so plainly instead of quoting the lost
  figure**; control U-W1 with the line commented out grows the log by EXACTLY
  FIVE lines all naming `Cannot find type entry for
  "qmn::view::CodeEditor::InlayHintsMode"`, and that run pinned a face no C++
  record spelled: PRIVATE view doors DO surface in the rejected log when their
  type is unresolvable and skip SILENTLY when it resolves). TWO WHEEL REALITY
  CORRECTIONS my own drafts assumed away, recorded because the next pin
  author inherits them: **`setInlayHints` SORTS AT THE DOOR by (line,col)** —
  M5-era paint order; an unsorted feed reads back SORTED (the first smoke run
  failed MY feed-order pin; the C++ legs already fed sorted); and **an
  UNREFERENCED transient `qmn.CodeEditor()`'s options() wrapper SEGFAULTS
  (parity rc 139)** — options is editor-owned, ctor remove="all", the wrapper
  borrows: hold the editor by a name at every pin site (the law is written at
  the parity site now). `CodeEditorOptions` is NOT a shim-root export either —
  **`__all__` stays TEN names**, the options object is reached only through
  `editor.options()`. THREE wheel controls W2 (flipped count) / W3 (injected
  `set_inlay_hints_mode` on the shim — the honest-absence loop shouted) / W4
  (typo'd raw door) all with teeth on COPIES, injector anchors asserted == 1,
  unmuted baselines green BEFORE and AFTER (the I6 harness law; driver over
  STDIN, the I6 quoting law). PYDEMO grew the 16th field / 15th options knob:
  dataclass + apply/collect PAIR + the dialog's combo (row order = enum order,
  labels/meanings byte-mirrored) + the live face line seeded from the focused
  editor's OWN count doors; the dialog mirror was probed LIVE on the final
  wheel. THE CLOSE: the TWO package literals + wheel rebuild + pydemo's FOURTH
  literal at 1.21.0 together (the I6 wheel-machine bump shape, now STANDING),
  SHELF literal STAYS 1.2.0 (a view knob is not glue), ctest STAYS TEN entries
  at 10/10 (final run 135.77 s, wall-clock, never a budget), packaging smoke
  green (three consumer legs, ZERO `internal_diff` hits), the live clangd
  probe re-ran PROBE-OK 14 steps (feed face untouched; the ritual, never
  ctest), the wheel-hash trap hit AGAIN at the rebuild (`uv lock
  --upgrade-package qmn-native` is the fix). FIFTEEN mutation controls across
  the car (4 C-V* view + 7 C-A* app + 3 W* wheel + U-W1 codegen), every one
  with teeth, zero retired, all reverted and re-greened (residue greps clean).
  NO new ctest entry, NO new chord (the frozen table rides untouched), the
  frozen surface grew ONLY by the enum knob + two int doors.
- **CAR U1 (virtual space) DEFERRED 2026-11-30 AT ITS OWN OPENING BY OWNER
  DECISION — zero code written, zero artifact, no version literal moved, ctest
  stayed TEN.** The gate opening called U1 "the hint-overlap root"; **that was
  WRONG and the correction rides the commit** (the live-record exception, the U0
  wheel-note shape). Measured BEFORE any code, over live clangd 23.1.5 through
  the IDE's own `LspHub` route (hub caps read back, never retuned), 16 real repo
  files / 26 164 lines / 2 762 hints: 93–95% of anchors ON TEXT, 0 at EOL, and
  **0** anchors on a whitespace run that reaches EOL — so the past-EOL band this
  car was scoped to makes **0 of 2 762** hints newly paintable. THE STRUCTURAL
  READING, not a sample accident: clangd anchors at TOKEN boundaries, so
  past-EOL space only ever serves an anchor that is ALREADY at EOL, and U0 paints
  an EOL anchor FREE with no label limit (`CodeEditor.cpp:8017-8018`). THE
  CONTROL GIVES THE ZEROS TEETH: the same classifier over a hand-made fixture
  answers `ws-to-eol = 2` / "the band newly paints 2 of 2, 2 cells past EOL", and
  the same probe's trailing-whitespace counter reads **2 there against 0 over the
  real corpus** — a zero that reads non-zero somewhere is a reading, not a broken
  counter (the I5/C12 lesson, re-spent on a classifier). THE OWNER'S FOUR
  SEMANTICS ANSWERS WERE TAKEN AND STAY FROZEN for the day the car is
  un-deferred: the band is ONLY a past-EOL tail (never space before the text,
  never space inside a line); a label may occupy a range iff EVERY real column in
  it is whitespace, past-EOL columns being free — so an anchor whose run reaches
  EOL gets the FREE face an EOL anchor already has, and no U0 pin flips; a click
  in the void would land IN the band, clamped to its edge, UNITS-only door
  changes, ZERO new mapping primitives, `docWidthPx_` not grown; the car is caret
  + navigation + paint + selection READING with NO typing — and the derived law
  that an edit act at a band caret normalizes to the real EOL, because the view
  never manufactures whitespace (`visualColOf` already clamps the column,
  :6102-6113). THE CONSEQUENCE THE OWNER NAMED when taking the DEFERRABLE option
  the gate opening had pre-authorized: hints inside a line stay ABSENT (0 of
  2 762 would change) and the shipped mitigation stays U0's policy + the
  `.clangd` recommendation (0% → 63.3% on the live subset); a click in the void
  keeps clamping to EOL (the mainstream face, pinned at `tst_codeeditor.cpp:736`
  and `:791`); and an EOL hint label keeps its paint-only overhang that no caret
  can follow — an incoherence kept KNOWINGLY. THE CODE FACTS AND TRAPS for a
  future un-deferral sit in PLAN's U1 record: `clampPos` :985-990 is the ONE
  clamp site; `xForCol` clamps at :876 while `xInLine` already maps
  `col > laidOut` to cell math (:865-869); `positionAt` clamps at
  :955-957/:960-961/:980 and to `rp.segEnd` :940; the core's `offsetOf` clamp
  (TextBuffer.cpp:761-767) is what makes the band's SELECTION READING come free;
  `segIndexOfCol` :5458-5469 answers one row PAST the line for a column past EOL
  (the soft-wrap trap to pin); and the pinned motion faces a band must not break
  — Right-at-EOL wraps to the next line (:9676-9681), plain End is the REAL line
  end (:9766-9771), Up/Down re-clamp the column (:9686-9717). **THE TENSION THIS
  OPENING FOUND AND DID NOT SMOOTH: the Q4 answer's word "navigation" collides
  with the shipped Right-at-EOL-wraps face; the record's recommended reading is
  wrap STAYS + the band entered by the CLICK (Sublime-style), and an
  un-deferral asks the OWNER that one question first.** The full code
  facts-and-traps list lives in PLAN's U1 record. **THE OTHER SEED
  THIS OPENING NAMED, because the 93% deserves a named home: SPACE INSIDE THE
  LINE** — a virtual column interleaved between real ones, rendering shifted
  (VS Code's model) — would make **100%** of the live feed paintable, and it is
  NOT a car: a per-line column↔x offset map consumed by every paint, hit-test,
  popup anchor, ruler, wash, diff column and base-mark path is a NEW mapping
  primitive, so it opens at a GATE, not inside a USE train. **THE OWNER-QUESTION
  LAW THIS OPENING PAID ITS PRICE FOR:** the first question set went out in
  English and the owner could not read it — a semantics question the owner cannot
  parse is NOT an answered question; every owner-facing set from here rides the
  owner's language, with a worked example and the cost of each option. **CAR U2
  IS THE OPEN CAR** (settings + session + LEDGER catch #6's save face): its
  opening record was written BEFORE any U2 code, its questions went out in Russian
  with worked examples and were ANSWERED on 2026-12-01 (the answer set and the six
  measurements they were taken from live in U2's opening record), and it ships NO
  `virtualSpace` knob — the feature it would toggle does not exist.
- **CAR U2 OPENED 2026-12-01 — SETTINGS + SESSION + THE SAVE FACE; the opening
  record (PLAN's "Car U2" section) was written BEFORE any U2 code and is the
  contract.** WHAT THE OPENING MEASURED (six scratch probes in `/tmp/opencode/`,
  logs `u2-cost-1.log` … `u2-cost-10-intern2.log`, never committed, never ctest):
  **the cost of opening a tab is NOT the file, NOT the parse and NOT the LSP** — 12
  real C++ tabs through the IDE's own doors cost 74.5 ms/tab in a git tree and 63.3
  ms/tab with NO repo (the ~11 ms delta is I5's git face), while the SAME bytes
  renamed `.txt` cost **0.5 ms/tab** — the control that gives the zeros teeth. The
  stage split: read 0.14–1.0 ms, `setPlainText` 0.02–0.25 ms,
  `ProjectSession::openDocument` (the lazy-clangd edge) 0.05–0.9 ms,
  **`setLanguage("cpp")` 67–90 ms**. Size does not enter because an offscreen view
  has an EMPTY parse window (car D). The attach is **PER ENGINE, not per process**:
  six fresh documents each pay ~65–77 ms, a same-engine re-set costs 1 µs, and
  per-language totals on fresh documents run cpp 65–77 / javascript 11–17 / python
  8–11 / c 5–8 / json 0.04 ms, unknown id 4–7 µs (the honest refusal already costs
  nothing). INSIDE the attach, two `ts_query_new` calls are ~90%: highlights (4 280
  shipped bytes) 53.3–60.9 ms + the composed 22-name fold query (534 bytes)
  8.9–10.6 ms, while the compose is 0.04 ms, the capture-name loop 0.000 ms and the
  two `match?` regex compiles 0.04 ms — so **the per-engine residual is 2.5–3.1 ms,
  measured in ONE process, not subtracted across processes**. THE MEMORY PRICE OF
  THE FIX WAS EARNED ON THE SECOND ATTEMPT (the first run measured its own
  allocator — 126 KB/entry at 40 copies vs 34.8 at 200, non-linear, RSS never
  dropped after delete: it earned NOTHING, and the record says so); the slope design
  with a json control in the SAME process reads **~14–16 KB per interned compiled
  cpp query MARGINAL** (the first batch rides a fresh arena: 194 KB/copy for the
  first 25) and **0.0 KB/entry for the 512-byte json query** — cost rides query
  SIZE, not object count, and the entry count is bounded by USER-initiated grammar
  loads, never by tabs. THE SETTINGS/SESSION FILES ARE NOT A COST AXIS AT ALL: a
  17-field settings document is 389 bytes compact / 493 pretty and parses in 2 µs;
  a 12-tab session payload is 1 065 bytes, written in 47 µs, read+parsed in 20 µs;
  `QMainWindow::saveState()` for the real docks is **184 bytes raw / 248 base64**,
  byte-identical to the gate opening's witness. **AN ANSWER THE OWNER CHANGED AT
  THIS OPENING, RECORDED AS A SWAP, NOT A SILENT FIX:** his first answer for session
  restore was "лениво", given before the residual was measured; lazy then buys only
  2.5–3.1 ms/tab and costs a new face to pin ("what does a restored tab show before
  its first focus"), so he took EAGER + the per-language cache instead. THE GATE
  OPENING'S PRE-NAMED `kSessionWriteDebounceMs` **DOES NOT EXIST in this car** — the
  owner chose writing at window close and project switch over a timer, so there is
  no debounce to wait on and catch #4's face-law has nothing to govern here. THE
  FIVE ANSWERS: (1) **the save WRITES the file** — one door + one palette row +
  `Ctrl+S`, allowed because the view's frozen table binds NO `Key_S` EVER (zero
  `Qt::Key_S` case labels — the audit runs as a leg with the negative control that a
  bare `s` MUST type; I5's no-chord rule for a DESTRUCTIVE act is NOT copied by habit
  to a constructive one, and the chord's PRESENCE is pinned as data the way revert's
  ABSENCE was); NO autosave ever; `markSaved()` right after every load (NO API
  widening — `CodeDocument::markSaved()` is already PUBLIC and the app reaches it
  through `document()`); the tab's dirty marker; every failure refuses BY NAME under
  a `save-` vocabulary. (2) session restore EAGER + cache, cap `kSessionMaxTabs = 16`
  as a NAMED constant with the excess COUNTED AND SHOWN. (3) session home
  `.qmn/session.json` at the project root, content = tabs (path/caret/active) +
  `saveState()`, and the app's OWN files join the tree-paint AND rename-candidate
  exclusions (the I6 fixture lesson: an uncommitted `.qmn/tasks.json` in a scratch
  repo IS itself a candidate row). (4) the precedence table AS DATA — view defaults →
  ONE app path `$XDG_CONFIG_HOME/qmn-ide-demo/settings.json` (absence is NOT an
  error, no message) → project `.qmn/settings.json` → an explicit `--settings <file>`
  whose absence makes the ask impossible (LOUD, nonzero exit, the `--git-report`
  posture); a malformed file REFUSES LOUDLY BY NAME (the `tasks.json` posture, NOT
  `lsp.json`'s silence) because a human wrote it; unknown keys refuse by name; **all
  16 `EditorSettings` fields get a lever** (font, `themePreset` and `readOnly`
  included) because `EditorSettings` IS the template. (5) **THE LANGUAGE ENTITY, THE
  OWNER'S OWN WORDS: "в реестре не объекты языков, а фабрики классов языков; парсинг
  query происходит при инстанцировании объекта класса (в конструкторе), по
  необходимости, лениво" — AND THE OWNER NOTED HE PROPOSED IT EARLIER; NO SUCH RECORD
  EXISTS IN THIS TREE** (searched `PLAN.md`/`PLAN-archive.md`/`AGENTS.md`; nearest
  neighbours are M23's language-scoped properties and the post-1.8.0 runtime-
  extensible grammar registry), so this car OPENS it as an owner decision. The
  search's real yield is the reason the entity is needed by WORK: "the language"
  lives in FOUR unjoined homes — the view's `LangEntry` (grammar fn + query TEXT +
  `foldNodes` + role overrides), `LanguageProperties` (one per id per VIEW), the
  glue's suffix→language map (`ProjectSession::languageForSuffix`, fed by
  `.qmn/lsp.json`'s `languages`), and NOTHING app-side. THE CONTRACT THAT ANSWER
  FORCES, named before code: an internal, NON-public, NON-bound `Language` object
  (wheel untouched, three copies untouched, shelf literal untouched) holding the
  `TSLanguage*` + the COMPILED highlights `TSQuery` + the COMPILED fold `TSQuery`
  + the capture-name→kind table + the predicates, IMMUTABLE after construction; the
  registry holds FACTORIES + entry data and instantiates ON DEMAND, the first engine
  that asks pays; `TSQuery` is immutable in tree-sitter (cursors are separate), so
  sharing is legal, and the MUTABLE half — parser, tree, viewport windows, folds,
  spans — stays per engine. **INTERNING BY (`TSLanguage*`, query-text bytes), because
  otherwise a COLOR KNOB would cost a 53–61 ms COMPILE**: `setCaptureRole` changes no
  text, so the compiled queries ride across generations and only the kind table and
  predicates rebuild (measured 0.000 / 0.04 ms) — that is the owner's "по
  необходимости, лениво" spent where it bites: a parse happens for a NEW query TEXT or
  a NEW grammar, never for a color change, never per document, never for a language
  nobody opens. LIFETIME is **never-delete** (live engines hold raw pointers; ~14–16
  KB per interned query; the count is user-bounded) — the same stance the registry
  already takes for grammar libraries, recorded as a leak SHAPE rather than smoothed.
  MACHINE ORDER IS A COST LAW, NOT A PREFERENCE: **U2-1 (the factory registry) runs
  FIRST**, because `kSessionMaxTabs` is picked from the post-cache curve and a cap
  chosen before the fix would freeze a number about a cost the car removes; then
  U2-2 the save face (catch #6 CLOSES at this car's close, and its all-open-dirty pin
  FLIPS to all-open-clean as a named PAIR, never a silent edit of the old pin), U2-3
  the settings chain (`XDG_CONFIG_HOME` swapped AND restored before any further
  claim — I5's PATH-swap law; and the IDE NEVER writes a settings file silently — the
  `.clangd` never-write posture pinned as an absence), U2-4 the session (the I3
  "session open lands BEFORE `tabs_->addTab()`" order law rides as a TRIPWIRE, the
  caret restore spends catch #1's `setSelection` — the third car to use it, no new
  view API). **WHAT U2 CHANGES NOWHERE ELSE: NO public view API, so the codegen audit
  is EXPECTED BYTE-IDENTICAL (the I5 shape, read BOTH ways), NO new chord beyond the
  save's, ctest STAYS TEN, NO new library (the settings/session readers are app TUs
  in `qmn_ide_app`, QtCore-only, the `GitFace` precedent), no live-clangd ctest
  dependency.** ONE SCRATCH SIMPLIFICATION NAMED SO IT IS NOT RE-QUOTED: the
  fold-query cost for `c`/`json` was measured over the CPP node list, so those two
  numbers are an UPPER BOUND; the cpp fold number IS the shipped shape (20 of
  `kFoldCpp`'s 22 names compose; json rejects all 22 → composed source EMPTY →
  `foldQuery_ = nullptr` → folding on the indent scan alone, which is also the
  witness that `composeFoldQuery`'s grammar filter works). And the outlier face the
  first `u2_ts_split` run printed (487 / 506 ms for the cpp `query_new`, 37 ms for
  c's) is a one-off: two re-runs of the SAME binary read 60–64 ms and 4.6–5.4 ms —
  the car D law re-taught, an interleaved pair from one build, never a lone run.
  **U2-1 (THE LANGUAGE FACTORY REGISTRY) CLOSED 2026-12-01 — the view half, and THE
  OWNER'S SHAPE IS NOW CODE:** `LangEntry` IS the factory record (a RECIPE — grammar
  pointer + query TEXT + fold node names + role overrides + a PRODUCT pointer null
  until an engine asks), `HighlightEngine::Language` is the compiled IMMUTABLE half
  and its CONSTRUCTOR is the parse, `internQuery` keys compiled queries by
  (**grammar pointer**, **source bytes**) and NOTHING is ever freed — the layer now
  carries ONE `ts_query_new` site and ZERO `ts_query_delete` sites, so never-delete
  is a property of the code, not a comment — and `applyQueries` only RE-ADOPTS: two
  interned pointers plus two per-engine COPIES (the capture-kind table and the pattern
  predicates stay per-engine, the compile is shared). The product is per LANGUAGE ID
  (role overrides are per id), the compiled query is shared ACROSS ids by
  (grammar, text) — that split is why a color knob costs nothing. THE ORACLE is the
  internal, non-installed, non-bound `internedQueryCount()`: process-wide, never
  resets, so every pin reads a DELTA, and it bumps once per `ts_query_new` EXECUTED —
  an interned hit never moves it, which is what gives the cost legs teeth. THE PAIR
  (interleaved 3+3 and 4+4, each side linked against its OWN worktree baseline — the
  model-bench law, never "now vs a number in a file"): 12 cpp documents' language
  attach **60.7–70.9 ms/tab → 5.2–5.9 ms/tab**, with the FIRST document still paying
  the whole attach (61.5–70.6 ms) because laziness means someone pays, exactly once
  per (language, query text); through the IDE's own `openFile` door **67.8–73.3 →
  9.3–9.6 ms/tab** (the opening's "≈0.89 s for 12 cpp tabs" confirmed as the before
  side); and VmHWM over those 12 tabs **83.4–83.8 MB → 75.9–76.0 MB** — read exactly:
  that is TWELVE per-engine compiled query sets gone, NOT twelve interned entries,
  since the opening's ~14–16 KB is the MARGINAL cost of one MORE interned entry in a
  warm process, a different quantity. SEVEN control runs, SIX with teeth (the product
  kept across a recipe write / the intern lookup bypassed / the GRAMMAR dropped from
  the intern key / the factory made EAGER / the table made a throwaway / the
  repaired-C-V5 re-run); **C-V5 ("a null compile answer is not interned") read VACUOUS
  on its first run and the reason is real — two documents of one id never reach the
  intern table twice because the per-entry PRODUCT CACHE answers them — so the PIN was
  repaired (a RECIPE EDIT drops the product and forces the ask back to the table), not
  the control retired.** THE PIN DEFECT THE SLOT'S OWN FAILING LEG CAUGHT FIRST: a
  registry write instantiates NOTHING (its own laziness), so reading the counter
  straight after `registerGrammar`/`setCaptureRole` is VACUOUS — every cost leg forces
  the engine pass (`grab`/`highlightSpans`) BEFORE the counter read, and the slot
  carries that ordering law. U2-1 moved NO version literal, added NO ctest entry,
  touched NO binding and NO installed header (`HighlightEngine.hpp` is neither, so the
  three copies are untouched and the close's codegen audit is EXPECTED
  BYTE-IDENTICAL), and the opening's `kSessionMaxTabs` rationale ("~3 ms/tab attach")
  was corrected AT THE SITE to the measured 9.3–9.6 ms/tab — the correction riding the
  commit, not a silent rewrite. `tst_codeeditor` grew one slot / 41 assertions / 7 legs
  (**313 → 314 passed, 0 failed, 2 skipped**, the 2 the pre-existing X11-primary pair),
  ctest STAYS TEN at 10/10 (this machine's tree ran 140.09 s and then 145.13 s —
  wall-clock, a run class, never a budget), and the baseline worktree was REMOVED
  once the pair was taken.
- **CAR U2 MACHINE U2-2 CLOSED 2026-12-02 — THE SAVE FACE (LEDGER catch #6's answer)
  AND THE CLOSE GUARDS, app-side ONLY.** THE SAVE DOOR is ONE door
  (`saveActiveFile()`) with ONE face channel (`saveFace()`/`saveSummary()`, the
  sentence built in exactly ONE place — the git chrome's two-sources defect is why):
  `QSaveFile` (atomic: temp in the target's own dir + one rename) +
  `document()->markSaved()` — **NOT `LspHub::saveDocument`, because that door would
  also run `willSaveWaitUntil` and its reply EDITS the document asynchronously,
  possibly after our bytes are already on disk; the recorded consequence is that the
  IDE never sends `didSave`, so pull-diagnostics never re-arms on save** (the server
  already holds every keystroke through `didChange`, so nothing is lost). THE OWNER'S
  SIX ANSWERS RIDE THE CODE: a clean document writes NOTHING (`save-unchanged` — the
  disk's foreign bytes stay foreign, pinned by the BYTES, not by a mtime claim); a
  VANISHED file is WRITTEN and the face calls itself a CREATE (`save-created`, never
  `save-written` — a refusal would strand the edits, v1 has no save-as door); a CLEAN
  tab closes normally and a DIRTY one NEVER closes without an ask (the `×` door, the
  `Ctrl+W` chord and the palette row all run through ONE guarded body — `close-dirty`
  WITH THE COUNT; the window's `closeEvent` ignores while any tab is dirty), and the
  ONE route past either is a chord-LESS palette row that writes its destruction down
  as `close-discarded` (car I5's destructive-act law, spent a second time:
  `commandShortcutAt(24)` is an empty string as DATA, exactly as revert's absence
  was); the M19 read-only lock is READ BACK through `options()->isReadOnly()` and
  never written around (`save-readonly`) — writing past a lock the app itself put on
  the view would make the lock a lie. **THE VOCABULARY IS DATA**: u2G scans the app
  TU's CODE lines (comment halves stripped — the comments are where the car EXPLAINS
  its names) for quoted `save-`/`close-` literals and asserts SET EQUALITY both ways,
  with C-S11 (a dropped name back in the code) and C-S13 (a shipped name renamed →
  missing AND extra at once) giving it teeth. The four write-side names are keyed by
  **STAGE plus Qt's own kind**, measured, not guessed: `save-open-failed` /
  `save-target-unwritable` (open-side OpenError / WriteError), `save-rename-failed` /
  `save-write-failed` / `save-commit-failed` (commit-side) — and `save-permission`
  DROPPED because no path produces `PermissionsError` (a name with no producer is the
  class of name this project refuses; the kind's words ride Qt's own half of the
  sentence). **THE DOOR'S RETURN CONTRACT, pinned because the bool alone CANNOT tell
  the readings apart: `false` means the ask FAILED and the stored face names WHY; an
  ask that needed no writing returns TRUE with its own NAME** — a caller that wants
  the KIND reads the face, never the bool. THE FLIP PAIR is pinned BOTH sides in one
  slot (the correction stands: car I0…I6 never wrote an all-open-dirty pin to flip):
  a bare `CodeEditor::setPlainText` leaves the document modified (catch #6's engine,
  C-S14 kills THAT leg) and every `openFile` tab reports `isModified() == false` with
  no marker (C-S1, the app's `markSaved()` removed, kills the other). The dirty marker
  is `● ` written by ONE label builder off ONE path currency and wired to
  `CodeDocument::modificationChanged` — C-S5 (marker never shown) and C-S20 (the
  wiring gone) are DIFFERENT deaths, the second pinning the marker's MOVEMENT, which
  a label pin alone would not. **THE LINE-ENDING FACE THIS MACHINE OPENED AND DID NOT
  SMOOTH: the loader folds CRLF/CR to LF (car I0), `markSaved()` at load asserts the
  SEMANTIC content and not a byte identity, so a CRLF file opens CLEAN with an LF
  buffer, `save-unchanged` refuses to write and the disk keeps every `\r` — and the
  user's first edit-then-save rewrites EVERY ending in the file.** Pinned as the face
  (u2H), and the honest absence is named: NOTHING in this app knows a document's
  original line endings, so U2-3 gets NO such lever and this record is where that is
  written down. THE FOLD GOT ITS FIRST TEETH AT THE APP DOOR nine cars after it
  landed: its ORDER is load-bearing (CRLF pairs first, lone CR second — C-S18 swaps
  them and every CRLF splits twice) and a trailing pair costs ONE line, not two (my
  first pin expected a phantom empty last line; a scratch fold probe showed the
  BUFFER was right and my reading wrong — the core's rule is newlines + 1). THE
  PERMISSION FIXTURES ARE ENVIRONMENT-AWARE: u2D MEASURES whether DAC bites and
  asserts in BOTH branches, because CI's archlinux job runs AS ROOT where a
  chmod-0444 file does NOT refuse — the fixture the fleet cannot bypass is a
  DIRECTORY at the target path (measured: that answers at OPEN, which refuted the
  opening's guess that it is a rename-side face), and where DAC does not bite the leg
  pins the environment's truth (the save lands) rather than faking a refusal. Ctrl+S
  is legal because the view's frozen table binds NO `Key_S` EVER, and the audit leg
  runs the negative control (a bare `s` MUST type) — plus a SECOND chord fact this
  car made data: the palette is at **25 rows** (23 through U0 + the save + the named
  escape), the save row's hint `Ctrl+S` is pinned as PRESENCE the way I5 pinned
  revert's ABSENCE. FIVE FIXTURE FACTS the drills earned (each recorded because the
  next slot inherits it): `QTest::keyClick` with NO modifier types the LOWERCASE
  glyph (three byte pins expected a capital they never sent — every byte pin here is
  lowercase ON PURPOSE); a splice that writes this file from a text block SWALLOWS one
  level of C++ escapes (spell `\\r`/`\\n` in an inserted slot and verify the inserted
  bytes); `QDir(path).rmdir(name)` takes a CHILD of `path`; `QCloseEvent` has
  `isAccepted()`, not `accepted()`; a value-returning helper cannot hold a `QVERIFY`
  (an unreadable file answers a NAMED `<unreadable:…>`, never an empty string a byte
  pin would pass on). TWO PROBE FACTS U2-4 MUST READ: the tab strip is MOVABLE and
  `QTabBar::moveTab` carries `tabData` (the path) together with `tabText` — a drag
  cannot label a tab by another file's path, and the user's tab ORDER is part of the
  session's shape, not noise. TWENTY CONTROL RUNS, TWENTY WITH TEETH, ZERO RETIRED
  (a 17-run batch, then a FULL 20-run re-run once the last two fold controls landed;
  all reverted and re-greened — pre-baseline 81 passed / 0 failed, post-baseline 82 /
  0, the 8 new u2 slots), with THE INSTRUMENT NOTE recorded: the
  residue grep flagged two `save-permission` lines that are COMMENTS explaining why
  the name does not exist — the naive grep is the wrong instrument for a vocabulary,
  u2G's comment-stripping scan is the right one. `tst_ide` grew **74 → 82 passed / 0
  failed / 0 skipped**; U2-2 moved NO version literal, added NO ctest entry (TEN
  stay), touched NO binding, NO installed header and NO public view API, so the
  close's codegen audit is EXPECTED BYTE-IDENTICAL (read BOTH ways, the I5 shape).
- **CAR U2 MACHINE U2-3 CLOSED 2026-12-02 — THE SETTINGS CHAIN, app-side only.**
  `src/app/SettingsChain.{hpp,cpp}` (QtCore ONLY, the `GitFace` precedent) reads the
  THREE discovered layers at ONE door in the owner-approved precedence order —
  hand-built `$XDG_CONFIG_HOME/qmn-ide-demo/settings.json` (fallback `$HOME/.config/…`
  when XDG is unset OR RELATIVE; `QStandardPaths` deliberately NOT used, it answers a
  different place than the approved face) → project `.qmn/settings.json` → the asked
  `--settings` file — and the window mirrors each report behind read doors
  (`SettingsLayer{App,Project,Explicit}` / `SettingsStatus{Applied,Absent,Skipped,
  Refused}`, nested enums, codegen-neutral on an app class). THE MERGE LAW IS ONE
  LINE: each layer decodes ONTO A COPY (`EditorSettings layerState = *merged;`) and
  hands the whole copy back only if it survived — a REFUSED layer contributes NOTHING
  (owner answer 1, whole-file refusal) while a surviving layer's UNNAMED fields ride
  through unchanged (answer 3, field-by-field); the first draft wrote THROUGH into the
  accumulated state and the half-merge was visible in the reader's own drill before
  any test existed. THE FIVE REFUSAL NAMES (one prefix, pinned as DATA by u2Q's
  comment-stripping SET-equality scan over BOTH owning TUs, with four+1 ghost names
  kept out): `settings-malformed-json` (parse error OR non-object root, ONE name),
  `settings-unknown-key` (a deliberate DIVERGENCE from tasks.json, which ignores
  unknown keys), `settings-bad-value` (kind/wholeness/enum-name/font-subkey — every
  field tests the JSON KIND it wants because `toX()` coerces silently),
  `settings-unreadable`, `settings-missing-file`. ABSENCE is a STATUS for the two
  discovered layers (no `settings-absent` exists); the DOOR CONTRACT repeats U2-2's —
  `reloadSettings()` FALSE only for asked+missing/unreadable, asked+malformed returns
  TRUE wearing its own name. TWO TRIGGERS ONLY (the project door + ONE chord-less
  palette row at registry **26**, its chord ABSENCE pinned as data): NEVER a watcher,
  NEVER a timer (pinned from one face: rewrite the file, pump 150 ms, nothing moves),
  NEVER a WRITE (the tree's names AND bytes stand across every ask — the `.clangd`
  posture), the OUTPUT PANE is deliberately outside the apply loop (runner-owned
  lock, no second writer), and the chain reads the ENVIRONMENT at every ask — so
  `tst_ide::init()` now NEUTRALIZES `XDG_CONFIG_HOME` for EVERY slot (cleanup
  restores) and env-swapping slots ride an RAII `EnvSwap` (car I5's PATH law,
  promoted because `openProject` every slot drives now reads the chain). The font
  has THREE readings and pins read `demoDefaultCodeFont()`'s KNOBS, never the word
  "monospace". 16 FLAT keys = the `EditorSettings` field names; enum spellings come
  from `QMN_ENUM_PAIR(name, enumerator)` stringifying (`Custom` refused — a read-back
  state, never a lever); no numeric range is re-invented where the VIEW clamps
  privately. **Nineteen mutation controls, nineteen with teeth, zero retired** (the
  batch ran twice: once under a drifted tree, once under the restored Release tree;
  C-T8 grew an honest replace-all after its anchor assert found FOUR identical sites,
  and C-T18 was RE-ANCHORED at the real call site after reading vacuous at the
  function-definition site — pin-repairs, not retirements). **THE FUZZY INCIDENT,
  recorded machine fact:** the same full ctest also failed the timing-sensitive
  `tst_diff` cap slot and ABORTED `tst_fuzzy` — the local build tree had DRIFTED TO
  A DEBUG CONFIGURE (cause not chased, recorded unknown). On a timing-sensitive slot
  failing, READ THE CACHE'S `CMAKE_BUILD_TYPE` BEFORE re-measuring any budget: a
  Debug-configured tree is NOT a fleet shape (CI and every run class here are
  Release; `Q_ASSERT` is compiled OUT in Release TUs by `QT_NO_DEBUG`). The abort
  found a REAL latent fixture defect that had ridden since car I2: `tst_fuzzy`'s
  brute-force reference enumerated one index PAST the end at its last step
  (`n - (m-1-i)` must be `n - m + i`) — harmless under Release (`at(n)` reads the NUL
  terminator and never fold-equals a needle char: 40 000 pairs and the SAME 513
  tie-class legs before and after), fatal under Debug. THE SHIPPED DP was never wrong
  (its loops are bounded `j < n`). The root-cause comment's FIRST draft blamed a Qt
  upgrade — an unverified theory corrected at the site (the impostor-face law, spent
  on its author). `tst_ide` grew **82 → 91 passed / 0 failed / 0 skipped**; U2-3
  moved NO version literal, added NO ctest entry (TEN stay, 133.96 s restored-
  Release), touched NO binding, NO installed header and NO public view API. **U2-4
  IS THE OPEN MACHINE** — its opening record (owner questions in the owner's
  language) BEFORE any U2-4 code.
- **CAR U2 MACHINE U2-4 CLOSED 2027-01-01 — THE SESSION, and CAR U2 CLOSED with
  it (1.22.0). LEDGER CATCH #6 RECORDED CLOSED at the car's close** (the save face
  shipped at U2-2; the flip pair pinned both ways at `u2A`; the line-ending finding
  stays catch #6's named continuation — nothing in the app knows a document's
  original line endings). `src/app/SessionFile.{hpp,cpp}` is the FOURTH QtCore-only
  app face TU (the `GitFace`/`SettingsChain` precedent): it owns the FILE and the
  seven-name `session-` vocabulary (`refusalNames()` as a door, u2AB's
  comment-stripping SET-equality scan as DATA, the four stage names +
  `session-permission` refused as PRODUCER-LESS — a name with no producer stays
  out); the window owns the POLICY and the sentences. Write is ATOMIC (`QSaveFile`,
  U2-2's shape) with ONE write name. **THE SWITCH FACE (owner 1-B + Ф1):
  `openProject` now RETURNS A BOOL and the leaving root's tabs CLOSE** — read →
  attach its report (a switch refusing while ALSO finding a broken file shows BOTH
  faults) → per-ask counter resets (the author's, NOT the applier's — C-U28's
  repaired leg: the refused-ask shape is the ONLY one that separates the sites) →
  the closing set named by ONE rule (same-root = identity round trip off the LIVE
  strip; applied read = the list; refused read = the STRUCTURAL rule, degradation
  NAMED — C-U4) → the `switch-dirty` guard WITH THE COUNT (C-U6/C-U8/C-U9 all die
  in u2T; nothing mutates on a refusal) → the leaving root's file written from its
  still-standing tabs (a write refusal NEVER blocks the switch — C-U18) → closing
  DESCENDING over SAVED indexes (the drill's own loop-vs-saved-index defect, with
  teeth) → dock block BEFORE tabs BEFORE git (the viewport is the docks' size —
  the anchor arithmetic belongs to the dock layout that already happened). THE
  RESTORE spends catch #1's `setSelection` (ZERO new view API): caret FIRST, dirty
  tabs' carets NEVER moved (C-U12), then `revealAt(stored + 1, NearTop)` — the +1
  is the measured compensation (Ф3), pinned, not reasoned; the stored active is
  focused LAST (C-U13). THE CAP (`kSessionMaxTabs = 16`, `setSessionMaxTabsForTest`)
  bites on BOTH sides, counts its excess, and is NOT a refusal (C-U14b's ghost
  `session-cap` trips u2V AND u2AB); the write side keeps ACTIVE inside its list
  (C-U14: keep the pointer over a dropped row and the app POISONS its own artifact
  — died at TWO pins). THE WRITE POLICY's pair: NO file for a never-tabbed project,
  but an EXISTING file IS rewritten from an empty strip — a stale list is a lie.
  `closeEvent` writes AFTER its dirty guard (why a session never stores a caret
  into an unsaved buffer); a write failure never blocks the close. THE EXCLUSION
  (owner 2-A) is ONE name from the reader's OWN path door: tree PAINT (`app-file`
  = an explicitly EMPTY color-table entry) + PAIRING CANDIDATE POOL (the opening's
  measured poisoning), BEFORE the status lookup so the collapsed-directory
  inheritance obeys it; the STATUS MAP keeps git's `??` truth and the gutter is
  NOT suppressed — both pinned as named absences (u2AA). **THE REAL SHIPPED DEFECT
  THIS MACHINE FOUND: the `outside-repo` IMPOSTOR for root-level DOT-PATHS** —
  car I5's leading-dot guard in `GitFace::relativeToRepo` read every `.qmn/…`,
  `.gitignore`, `.clangd` as a climb-out; it sat unseen since I5 because NO car
  had ever armed a base for a root-level dot-path, and U2-4 is the first car that
  makes the app WRITE `<root>/.qmn/session.json` — u2AA asked and got a LIE. The
  fix (Qt's spelling: an escape is `../…` or bare `..`) landed on BOTH halves;
  C-U21 restores the dot guard (dies at leg b), C-U32 half-fixes it (dies at the
  SYMLINK leg) — the pair proving the fix got NARROWER, not wider. **THE CONTROL
  RITUAL: TWENTY-EIGHT named, TWENTY-SIX with teeth** (witnesses
  `/tmp/opencode/u24-controls-run{1,2,3}.log`, driver `u24_controls.py`, anchors
  asserted-exactly-once, green baselines before AND after; the RECORD block ends
  `tst_ide.cpp`), TWO honest retirements named — C-U26 (Qt 6.12 auto-unique-names
  unnamed docks: the stream cannot see the law, the four names pinned as DATA) and
  C-U29b (the applier's reset is REDUNDANT behind the author's — belt-and-braces
  recorded as such) — and the batch's best find C-U28 SURVIVED twice until the PIN
  was REPAIRED with u2X's refused-ask leg, the one shape that reads WITHOUT
  applying; C-U14b's compile death and C-U15/C-U27's wrong-slot targets were
  harness fixes, re-ran with teeth. `ide_main` honors the refusal (CLI exits 1 —
  the `--git-report` posture). `tst_ide` grew **91 → 102 passed / 0 failed / 0
  skipped** (eleven `u2R…u2AB` slots; shake clean: repeat-until-fail + five
  standalone runs); the DEBUG-DRIFT law re-paid its rent (the cache read Debug —
  the exact U2-3 fuzzy-incident class — reconfigured to Release BEFORE any timing
  was read). U2-4 moved NO view/glue face: the codegen audit read BOTH ways is
  BYTE-IDENTICAL against the U0-close worktree (generated 67/67 files, rejected
  1825/1825, md5 `975010bc48b142a8c1716d2b178da032`, ZERO diff/app lines — the
  never-tagged v1.21.0 substitute recorded), the live clangd probe re-ran
  PROBE-OK 14 steps, ctest STAYS TEN at 10/10 (136.27 s at the 1.22.0 tree), the
  packaging smoke ran three consumer legs green with ZERO `internal_diff` hits,
  the wheel rebuilt at 1.22.0 (smoke + parity green, Qt delta empty) with pydemo's
  FOURTH literal re-pointed (`uv lock --upgrade-package qmn-native` — the hash
  trap, hit and known) and pydemo's headless smoke green, and the `--git-report`
  ritual re-ran over this repo with the rename face honest (the app's own files
  now in the exclusion list).
- **OWNER DECISION 2027-01-01 REPLACES THIS BULLET'S SCOPE (see "Current
  state"): the additive-only freeze binds ONLY the WHEEL face — the bound
  types/doors + the `qmn.Monaco` shim. The C++ API of any layer may change
  BREAKING-STYLE with a MAJOR package bump and `examples/consumer` fixed at
  the break; new mapping/geometry primitives are allowed in C++ (the wheel-
  bound half stays wrappable + additive). The rest of this bullet is HISTORY
  of how closed cars worked the old law.** The frozen surface widened **only
  additively** (Gate 1.5 precedent): no new
  view mapping/geometry primitives. **GATE 4 LEDGER catch #1 (car I1,
  2026-11-28) made the first such widening actually NEEDED:
  `CodeEditor::setSelection(anchor, caret)` moved from PRIVATE to PUBLIC**
  — the raw door the a11y bridge and the diff machinery already routed
  through, now the Find-in-Files reveal channel (contract at the
  declaration: clamped ends, reversed ends sort, second argument is the
  CARET, D1 single-caret, cursorMoved+selectionChanged fire every write;
  tripwire `tst_codeeditor::programmaticSetSelectionDoorReveals`). Plain-
  Qt-typed on an already-bound class: NO three-copies edit (m7
  precedent); the close `--codegen` audit must find the door WRAPPED and
  absent from the rejected log. **Car I2's catch #2 (`SearchSession::startList`
  + `fileListed`) widened a LIBRARY face the same additive way; car I5's catch
  #4 (`CodeEditor::baseMarksPending()`) is the THIRD `CodeEditor` widening and
  was found by a TEST's need — wait on a debounce through its OWN face, never
  through a magic 250 ms — not by a feature ask, and the same door became the
  app's revert guard.** A catch stays OPEN until a car answers it: **catch #3 CLOSED
  AT CAR I6'S CLOSE (2026-11-29) — car I6 (opened the same day on the owner's answer
  at the I5 close) was the car that answered it, because the promotion of the layer
  to a real export is a GATE decision and the gate made it. **MACHINE J1 LANDED
  2026-11-29 and the artifact changed exactly as the ledger said it would:**
  `qmn_diff` exports as `qmn::diff` (the installed `qmnTargets` has ZERO
  `internal_diff` hits — the archived 1.19.0 prefix is the BEFORE witness with 5),
  `LineDiff.hpp` + `WordDiff.hpp` INSTALL src-relative while `MyersCore.hpp` stays
  the uninstalled internal kernel with the reason written at the install site, and
  `examples/consumer` grew a THIRD smoke TU, `qmn-consumer-diff-smoke`, linking
  `qmn::diff` and NOTHING else — the C++-package analogue of catch #5's link
  question, and now a leg CI runs in BOTH jobs — with the `D = Σ(originalCount +
  modifiedCount)` derivation pinned OUTSIDE this repository. THE FACT J2's RATIO
  MATH NEEDS, PINNED FOR THE FIRST TIME AT J1: **an exhausted result does not lie
  about COST** — on the `k1 m1 m2 k2` / `k1 n1 n2 k2` fixture a budget-0 compute
  and the AUTO compute answer the SAME Σ=4 (for that pair the true D equals the
  coarse cost), so `budgetExhausted` reports the SHAPE and the search giving up,
  never a quietly rewritten cost; a consumer that divides by Σ must READ the flag
  instead of assuming minimality. **J3 REFINED THAT SENTENCE, AND THE REFINEMENT IS
  PINNED AT THE LIBRARY, NOT LEFT TO MEMORY:** the Σ agreement is a property of THAT
  fixture, not a law. Once the flag is set, **Σ IS AN UPPER BOUND AND IT CAN
  OVERSTATE** — a pair whose true script is two separate single-line edits answers
  ONE merged block with Σ=6 against the true 4 — and conversely a starved compute can
  answer the EXACT hunks AND rows with only the flag moving, so `budgetExhausted` is a
  claim about the SEARCH, never about the shape.
  `tst_diff::exhaustedFlagIsAboutTheSearchNotTheShape` pins both halves, and the IDE's
  `rename-coarse` refusal (J2) is the consumer law that keeps a coarse Σ out of the
  similarity ratio. THE CATCH RECORDED CLOSED AT THE CAR'S
  CLOSE, NOT AT THE MACHINE'S: the promotion's other half is the wheel, and the
  wheel's Python consumer (J3's eight bound types calling `compute`/`tokenize` FROM
  PYTHON) needed NO link line at all — catch #5's predicted hole has no face on the
  artifact, so the close record carries the `nm` and import witnesses instead of a
  fix. **J2 SPENT THE PROMOTION: the app IS now a real
  consumer of `qmn::diff`** (`src/app/RenameMap.cpp`, the ONLY TU that includes
  `diff/`, `qmn_ide_app` links `qmn_diff` PRIVATE — the I1 `qmn::search` precedent),
  and the ratio math spends J1's pinned Σ identity AND reads the layer's own
  `kAutoEditBudget` back instead of re-declaring it. What car I5 answered
  architecturally STANDS either way: the VIEW owns the marks and the app hands it
  TEXT.**
  The M5 decoration API already covers
  diagnostics, breakpoints and inlay hints. Two sanctioned Gate-2 deviations
  (decided 2026-11-15, both in PLAN): the `CodeEditor::buffer_` value member
  moves into `CodeDocument` (ownership surgery, not API surgery), and the
  `visible*` row doors change UNITS (lines → visual slots) without adding
  doors. M8 kept that rule literally: `applyTextEdits`, the six popup doors
  and machine 7's four doors are ALL additive, and the popup anchors reuse
  the existing `xForCol` + characterRect math.
- Both deliverables ship: a C++ static package (export set `qmn::core` /
  `qmn::view`, plus internal `qmn::internal_tree_sitter`, since M8 the
  REAL exports `qmn::protocol` / `qmn::lsp`, and since the G1 promotion
  (2026-11-21) the SECOND-shelf export `qmn::glue` — its own export set +
  `qmnGlueConfig.cmake`, see "Current state" and the layering rule below)
  and a PySide6 wheel
  `qmn-native` (cp310-abi3, manylinux_2_34). See "Python bindings" below.
- **The package version has exactly two literals** — `project(qtmonaco-native
  VERSION …)` in `CMakeLists.txt` and `version` in `pyproject.toml` — and the
  close ritual bumps BOTH in one commit (the 1.8.0 close found them drifted:
  1.6.1 vs 1.7.0). The hub's LSP `initialize` `clientInfo.version` is
  CONFIGURED from `PROJECT_VERSION`, never hand-kept. **G1 exception:** the
  glue SHELF versions itself with a third literal, `QMN_GLUE_VERSION` in
  `src/glue/CMakeLists.txt` (a plain variable, NOT a nested `project()` —
  that would reset `PROJECT_VERSION` and poison the clientInfo contract).
  The original wording "bumps ONLY when the shelf itself breaks, never in
  the package close ritual" was PRE-crossing and is RETIRED: since G3 the
  shelf is wheel-visible, so a shelf break is a MAJOR bump and additive
  Python-visible growth a MINOR one — both may ride a package close, and
  car E's close made the FIRST bump, 1.0.0 → 1.1.0 (E2's `DapHub` crossing
  + E3's answer doors; the comment at the bump site carries the rule),
  car S1's close the SECOND, 1.1.0 → 1.2.0 (the four plain-typed
  `DapHub` control doors — additive Python-visible growth riding the
  already-bound class, m7's precedent: NO three-copies edit).
  **Car I3 (1.17.0) is the COUNTER-CASE, and the codegen log — not the
  intent — decides the class:** the tenth feature door is additive glue
  surface, but the rejected-function log SHOWS it dropping by type
  absence (`std::function` handler), so it is NOT Python-visible growth
  and the shelf literal STAYS 1.2.0. A wheel-visible door (plain-typed on
  an already-bound class) is the MINOR-bump case; a C++-only door rides
  the package version alone.
  **G3 made the shelf's semver real to Python users too** — the wheel
  carries `qmn.LspHub`/`qmn.ProjectSession` and since car E `qmn.DapHub`:
  shelf breakage is now a wheel-visible story, not only a C++ one.
- **The close ritual has a WHEEL half that the 1.9.0 close forgot**: after
  bumping the two literals, REBUILD the wheel
  (`./bindings/build_in_container.sh --wheel` — the wheel's version IS
  `pyproject.toml`'s) and bump the FOURTH literal, the wheel-version
  path-dep in `pydemo/pyproject.toml` (uv takes no glob in path-sources).
  The 1.9.0 audit found the drift twice over: that dep still spelled a
  long-gone 1.7.0 wheel (so `uv run` in pydemo couldn't even RESOLVE —
  the demo was broken since the 1.8.0 close) and `dist/repaired/` still
  held only the stale 1.8.0 wheel. A green headless pydemo run
  (`QT_QPA_PLATFORM=offscreen uv run main.py --exit-after-ms …`) belongs
  to every wheel-shipping close — and the rebuild pays for itself: the
  1.9.0 rebuild caught a real GCC-<12 compile break (see the
  portability traps bullet below).
- **Keep public view API Shiboken-wrappable**: `Q_OBJECT`, plain Qt types in
  params/returns, no C++ templates or STL types crossing the API boundary
  (internals are unconstrained). The binding wraps the **view** widget AND
  (since G3) the **glue shelf's** public doors; `core`/`protocol`/`lsp`
  stay C++-only and need no Python type. The wrappability rule now binds
  the SHELF too: a new glue door that Python should reach speaks plain Qt
  types — `std::function` callbacks and `qmn::lsp`/`qmn::protocol` types
  in a signature drop the door SILENTLY (the G3 audit's "16 such drops"
  was the NAME of a set, never a line count — at 1.12.0 the rejected log
  carried 34 `LspHub` + 1 `ProjectSession` glue lines plus 9 `DapHub`
  lines, 17 public doors among them; PLAN's car E machine-E4 paragraph is
  the count record); a Python-facing answer route needs a SIGNAL, not a
  callback. **Car I5's audit is the shape a car should aim at: the
  rejected-FUNCTION set was BYTE-IDENTICAL to the archived 1.18.0 set (1825
  lines each, `comm` empty both ways) because everything the car added CROSSED
  — seven plain-typed view doors, one view-nested record and two nested enums —
  while the generated list grew by exactly one TU + its header.** **Car I3's tenth
  feature door (`requestDocumentSymbol`) is the
  TENTH honest `LspHub` C++-only absence of that same set** (its handler is
  a `std::function`): the 1.17.0 `--codegen` run's rejected log grows by
  EXACTLY that one line and NOTHING from `src/app/` (the IDE's five new
  chords + `armLspServer`/feature doors are plain-typed on a NON-bound app
  class — an app TU's includes never enter codegen at all), and the audit
  reads that log BOTH ways: a door the log does not show has crossed by
  accident.

## Hard rule: layering is contractual

Enforced only by convention + CMake link deps — nothing checks it automatically:

- `src/core/` (`TextBuffer`) — **QtCore ONLY**. Never include QtGui/QtWidgets.
  This is what keeps the model headless, benchmarkable and fuzzable.
- `src/view/` (`CodeEditor` + `CodeEditorOptions`/`Theme`/`LanguageProperties`
  child QObjects, `HighlightEngine`) — core + QtWidgets + PRIVATE vendored
  tree-sitter (it never crosses core or the public view API).
- `src/app/` — view only (`qmn-spike` bench/spike harness and `qmn-demo`
  tabbed demo app; since GATE 4 car I0 also the `qmn-ide-demo` IDE pair —
  same shape: window in the `qmn_ide_app` STATIC lib, thin `ide_main.cpp`,
  `tst_ide` drives it offscreen; the IDE links `qmn_glue` + `qmn_search` + `qmn_fuzzy`
  PRIVATE and its header keeps glue and search behind fwd-decls — and
  the fuzzy scorer never appears in the header AT ALL, its doors speak
  plain Qt only). **Since car I5 the IDE pair owns its VCS face inside the SAME
  app layer: `src/app/GitFace.{hpp,cpp}` is QtCore ONLY (QProcess + QFileInfo,
  no libgit2) and NOT a new library target — it joins the `qmn_ide_app` lib as a
  second TU that the `qmn-ide-demo` CLI reads too, and it is a client of NO qmn
  layer (it spawns `git` and speaks plain strings, knowing no
  view/core/search/glue type). THE LAYERING POINT car I5 pinned: the idea that
  `src/view/` may talk to git IS a violation — the view never spawns, the app
  hands it TEXT (`setBaseText`), and the view's derived marks carry no VCS
  concept. **CAR I6 CHANGES THAT CLIENT LIST IN ONE PLACE ONLY: the promotion is
  LANDED (J1, 2026-11-29), so `qmn_ide_app` MAY now link `qmn::diff` DIRECTLY and
  BECOMES its consumer at J2 (the app IS the consumer, the I1 `qmn::search`
  precedent) — and the view's own link STAYS PRIVATE-in-build-tree with ZERO diff
  types in its public headers, because the promotion is a PACKAGING change, not a
  licence for the view to talk to VCS. WHAT A CONTROL TAUGHT ABOUT THE PACKAGING
  MECHANISM ITSELF: the view's `$<INSTALL_INTERFACE:qmn::diff>` line is NOT
  load-bearing for the link — CMake already exports a STATIC library's PRIVATE
  dependencies as `$<LINK_ONLY:…>`, and deleting the line leaves the installed
  package unchanged (J1's control C5, retired as VACUOUS and NAMED). The line
  stays for the reason M10 named — naming the target inside the exported package,
  where the build-tree target does not exist — and the record says plainly which
  control failed to give it teeth.**
  **GATE 4 car I1 note: the app layer may link
`qmn::search` directly (the app IS its consumer) — and the demo's tab
  pair keeps its OWN `readTextFile` copy until a third home or a bug-fix
  divergence promotes it (promotion law: car boundaries only, never
  mid-car surgery).** `qmn-demo`'s window/dialog logic lives in the
  `qmn_demo_app` STATIC lib (`demo_main.cpp` is a thin main) because
  `tst_demo` links the lib and drives it offscreen. **G1 promotion
  (2026-11-21) retired the old M8 amendment:** the hub is no longer app
  code — `src/glue/` is a real layer (see the Gate-2 layers bullet), and
  the clause is now "app targets LINK the `qmn_glue` target; no glue type
  ever appears in an app-defined header beyond the forward-decls already
  there". `qmn_demo_app` links `qmn_glue` PRIVATE — qmn-demo's `--lsp`
  door** (built-in clangd spec + `.qmn/lsp.json` + popup triggers on c/cpp
  tabs). The door is OFF by default and MainWindow.hpp forward-declares
  `qmn::glue::LspHub` behind a `unique_ptr`,
  so `tst_demo` never sees an lsp type and never spawns a server (clangd is
  not a CI guarantee; the one demo slot that arms the hub only opens
  languages NO built-in spec claims).
- Gate-2 layers (decided 2026-11-15, built with the owning cars — since M10
  and M8 `src/diff/`, `src/protocol/` and `src/lsp/` are CODE, and car 4's
  machine D2 (2026-11-21) made `src/dap/` CODE too): `src/diff/` — **QtCore
  ONLY** (line-diff + alignment + the inline word pass,
  headless like core). **Since GATE 4 car I6 machine J1 (2026-11-29) it is a REAL
  export set, `qmn::diff`** — `LineDiff.hpp` + `WordDiff.hpp` install src-relative,
  `MyersCore.hpp` stays the uninstalled internal kernel with the reason at the install
  site — and since J2/J3 it has TWO consumers OUTSIDE the view: the IDE's rename
  pairing (`qmn_ide_app` links `qmn_diff` PRIVATE, the I1 precedent) and the Python
  wheel (eight bound types). `src/protocol/` — QtCore+QtNetwork, **never view**.
  `src/lsp/` and `src/dap/` — only `src/protocol/`, **never view**. The
  view/core never depend on protocol/lsp/dap; LSP/DAP *glue* (decoration
  feeding, syncer wiring) lives in `src/glue/` (G1 promotion 2026-11-21:
  the old `src/app/glue/` became a REAL layer — `src/glue/` is a CLIENT of
  core+view+protocol+lsp (D3 grows it into a `qmn_dap` client too),
  QtCore/QtWidgets, exported as `qmn::glue`; it
  knows NO app/demo type, and the DAP glue of car 4 lands ON this shelf
  (D3 2026-11-21: `DapHub` joined the shelf as its third member —
  LspHub + ProjectSession + DapHub; `qmn_glue` PUBLIC-links `qmn_dap`
  because the hub header names a `DapClient*` door)).
  **M10 amendment (decided
  2026-11-16): `qmn_view` PRIVATE-links `qmn::diff`** — the pure line-diff
  layer is QtCore-only like core, not a network layer; no diff type crosses
  any public view header (the diff doors take `CodeDocument*`/`QString` and
  view-nested types only), and the static-package link rode the
  `qmn::internal_tree_sitter` mechanism (internal export target, link-only) — **a
  shape car I6 machine J1 RETIRED for this layer only** (2026-11-29: `qmn_diff`
  exports as `qmn::diff`, its two public headers install, and a consumer that wants the
  layer links it DIRECTLY, the I1 `qmn::search` precedent; the view's own link stays
  PRIVATE in the build tree and J1's control C5 showed the view's
  `$<INSTALL_INTERFACE:qmn::diff>` line is NOT load-bearing — CMake already exports a
  STATIC library's private deps as `$<LINK_ONLY:…>` — it stays to name the target inside
  the installed package). Machine J3 then absorbed the layer into the wheel with NO link
  entry of its own, for that same propagation reason (catch #5's finding). `CodeDocument`
  (M25) joins
  `src/view/` as an editor-owned child QObject and owns the `TextBuffer`.
- `src/search/` — **QtCore ONLY** (GATE 4 car I1, 2026-11-28: the first
  new layer since the Gate-2 five; the promotion law's born-headless
  exception): the Find-in-Files engine (pure `Engine::scanText/scanFile`
  faces + the paced `SearchSession::start/cancel` walk over signals;
  since I2 the LIST face `startList`/`fileListed` — LEDGER catch #2's
  additive answer: the same walk/filters/pacing/stop faces, names only,
  contents NEVER read, `fileListed` firing only in list mode). A
  REAL export set `qmn::search` (the core-shape install, NOT link-only
  like internal_diff — the IDE app IS the consumer and links it
  directly, PRIVATE); its records/queries speak plain Qt types with
  SIGNAL result routes (wrappable from birth, but the wheel crossing is
  NOT taken until a Python consumer asks). The view/core know nothing of
  it; only `qmn_ide_app` links it today.
- `src/fuzzy/` — **QtCore ONLY** (GATE 4 car I2, 2026-11-28: the second
  born-headless promotion, same exception): the subsequence scorer
  behind the IDE's quick-open and command palette (its TWO users at the
  promotion; the plan's third, a search-boost, was not shipped and the
  deviation is recorded in PLAN). The score law (boundary/camelCase +4
  context, adjacency a PAIR bonus +2, max TOTAL over embeddings, ties
  to the LEXICALLY EARLIEST position vector, simple `toLower` folding
  only, UTF-16 code-unit positions) is FROZEN at the header and pinned
  from both mechanisms (DP vs a brute-force full-enumeration reference,
  fixed seed). A REAL export set `qmn::search`-shape (`qmn::fuzzy`, the
  IDE links it PRIVATE); wrappable records (`FuzzyMatch` plain struct +
  `QVector<int>`) but NO wheel crossing — no Python consumer asked. The
  view/core know nothing of it.
- `pydemo/` — a uv project, NOT built by CMake: the Python analog of
  `qmn-demo` running on the shipped wheel (path dep into gitignored
  `dist/`; `uv.lock` stays uncommitted). Mirrors the C++ demo door-for-door
  including the 15 settings knobs (14 via `options()`, the M24 theme preset
  via `theme()`).

Include headers relative to `src/` (CMake adds `src/` as a PUBLIC include dir):
`#include "core/TextBuffer.hpp"`, `#include "view/CodeEditor.hpp"`.

## Data-model conventions (easy to get wrong)

- All offsets/positions are **0-based UTF-16 code units**, `[start, end)` —
  matches `QString` and LSP position semantics. `col` counts UTF-16 units, not
  graphemes — but this stayed TRUE for the MODEL only: **motion, clicks, word
  motions, selection and backspace/delete step by GRAPHEME CLUSTERS since M2**
  (`QTextBoundaryFinder::Grapheme`, ICU-backed on both shipped Qt builds —
  ZWJ families / RI flags / skin tones / VS16 / combining marks are single
  stops, pinned in `tst_codeeditor::grapheme*`). A programmatic caret CAN sit
  mid-cluster; the next stop snaps out (pinned). **Since GATE 6 W1 the CELL
  axis follows CLUSTERS too: a cluster owns its cells (EAW W/F = 2, combining
  marks = 0, ambiguous = 1, wide emoji = 2 — the owner's answer), computed per
  line into `GeoSlot::cumCells`/`colAtCell` and read by xInLine/xForCol/
  positionAt/caret/selection/wrap map/paint (`CharWidth.hpp` + the generated
  `CharWidthData.inc` — regenerate ONLY via `tools/gen_charwidth_tables.cpp`,
  never by hand).** A line of only plain narrow singles keeps the engine-
  advance path (M9 ASCII identity, tab stops cell-exact in both readings);
  wide ink may leave a gap or overhang inside its cells — the gap is
  accepted, the cell is truth. (Corrected 2027-01-01 at GATE 6 W0 — this
  bullet's "Arrow keys / clicks also count UTF-16 units (full grapheme
  segmentation is a future milestone)" was a stale claim the W0 audit found.)
- Core is code-unit level and will **happily split a surrogate pair**. Keeping
  edits on grapheme/surrogate boundaries is the **view's** job (`CodeEditor`
  backspace/delete are surrogate-safe AND cluster-safe since M2). Don't add
  that safety to core.
- `lineCount()` is always `>= 1`, even for an empty document.
- `lineColAt(offset)` pointing at a `'\n'` resolves to the position *before* it.
- **CAR D: ONE document, MANY views** (replaced the v1 "one editor per
  document" rule). `CodeEditor(CodeDocument*, QWidget*)` attaches a view at
  CTOR only — `buffer_` is a REFERENCE member, there is no attach/detach
  door, and a view never switches documents. **The document must OUTLIVE
  every view of it** (the safe shapes: declare the views after the document,
  or move the document out first — `document()->setParent(other)` — before
  `delete`ing a view; the death pins ride that legal extension). The core
  keeps an observer LIST, not a slot; each `CodeDocument` installs its own
  mux slot and RE-ASSERTS it as the LAST slot whenever another observer
  lands, so the v1.11 per-mutation signal order is byte-identical for a
  single view. The document owns the ONE shared `HighlightEngine`
  (`setLanguage` is the only creator — `existingParse()` READS and never
  materializes; language is document state, LAST-WRITER-WINS, while
  LanguageProperties stay per-view) and its viewport is a per-SURFACE SET
  (`setViewport(const void* key, …)`/`dropViewport`; the parse window is
  the monotone bounding-box union of the live surfaces).
- **CAR D: the LSP glue is DOCUMENT-scoped** (`LspHub`/`ProjectSession`).
  One registration per uri carries a `views` list (owner ≡ `views.first()`);
  `openDocument` for a second view of an already-registered document is a
  **JOIN** — no second `didOpen`, no second syncer, no version-stream
  restart (the fakeserver's `documentCount` + its exit-2 guards are the
  far-side oracle). An EMPTY uri on a registered document resolves to that
  registration's key (the hub's own one-document-one-uri leg, ahead of the
  `untitled:` mint). Feature doors, `saveDocument` and
  `setPopupTriggers`/`popupTriggersEnabled` resolve through ANY view; every
  decoration paint and every hub-driven popup dismissal FANS OUT over the
  view list; the owner view's death **HANDS OVER** (syncer, version stream,
  feeds and wire all stand) while a joined view's death is a plain removal
  and the LAST view's death releases the document. `ProjectSession` keeps
  ONE entry per uri and mirrors every rule (alias join, `documentOpened`
  does NOT re-fire on a join, the squatter refusal stays, the mirror-half
  refusal is a document already registered under another uri). Recorded
  divergences: the `workspaceConfiguration` push is OWNER-only and the mouse
  no-refire pin is SAME-view-only. The DAP alias divergence CLOSED at car E
  machine E1: `ProjectSession::editorsForUri` (sibling of `editorForUri` —
  EVERY live view, owner first) is the fan-out resolver, so DAP dots, dap
  diagnostics, the stopped band and the value hints land on EVERY live view
  (the hint math runs once per stop, the same list feeds every view), while
  the DAP CARET (`setPosition`) stays OWNER-only — caret/selection is
  per-view state and a stop must not yank the caret of a view the user is
  typing in; after a handover the next view owns the caret.
- **Highlighting engine is vendored tree-sitter** (pinned v0.27.2, ABI 15,
  in `third_party/tree-sitter/`). Fed `TSInputEncodingUTF16LE` straight from
  piece-table chunks — never transcode. A tree-sitter byte offset (and
  `TSPoint.column`, byte-based too) is **exactly 2×** our UTF-16-code-unit
  offset; the `get_column()` scanner callback counts code points instead, but
  that never crosses our boundary.
- **Highlight merge convention (user decision): tree-sitter master's LATER
  pattern wins** for identical spans (sort tie-break pattern_index ascending
  in `rebuildSpans`). The pinned py/js/c queries rely on it (catch-all
  `(identifier) @variable` first); the cpp scm's LOCAL APPEND block is
  designed around it — upstream's 70 lines stay byte-identical FIRST and the
  added patterns only REFINES upstream captures; the `@function` re-asserts
  sit deliberately LAST (`VENDORED.md` records the append). The runtime does
  NOT evaluate query
  predicates — its cursor emits every syntactically matching capture — so the
  engine evaluates `#eq?`/`#match?` itself (`buildQueryPredicates`; predicate
  capture ids are GLOBAL name-table ids in v0.27.2, same namespace as cursor
  indices — no remapping; directives pass as satisfied; a QRegularExpression
  compile failure drops the PREDICATE, fail-open). Vendored json
  highlights.scm is LOCALLY REORDERED (pair-key capture moved to END) and
  cpp's is REORDERED-BY-APPEND — both recorded in `VENDORED.md`; py/js/c scm
  stay byte-upstream. A span painted over by a LATER capture fully inside it
  keeps remnants on BOTH sides (string tail after an `@escape` stays inked) —
  never let the split keep only the left one; and never compute the insert
  position as `i = spans_.insert(...) - spans_.begin()`: the operands are
  indeterminately sequenced, a realloc'ing insert plus an early-evaluated
  `begin()` yields a garbage index and heap corruption (the v1.6.0 crash —
  comment at that site records the trap). Tripwire tests:
  `jsonKeyQueryPatternWinsOverPlainString`, `queryPredicatesFilterRefinedRoles`,
  `cSpansMapToModelOffsets`, `cppSpansMapToModelOffsets`.
- **System-tree-sitter trap (build portability):** on the Arch host the
  SYSTEM libtree-sitter headers (`/usr/include/tree_sitter/`) silently absorb
  any missing-vendored-include mistake - `tst_codeeditor` compiled against
  them instead of the pinned v0.27.2 `api.h` until the clean wheel container
  exposed it (the v1.6.0 fix: an explicit vendored include dir on the test
  target; `qmn_view`'s qmn_ts link is PRIVATE and never propagates). Any
  consumer of `view/HighlightEngine.hpp` outside `qmn_view` (tests, bench
  tools) must add `third_party/tree-sitter/runtime/include` itself.
- **GCC-<12 trap (build portability, same container-catches-host class):**
  the wheel container's Rocky 9 g++ 11.5 REJECTS `inline constexpr`
  objects of POLYMORPHIC types — it miscounts any virtual destructor as
  "used before its definition" (its own bug, fixed in later GCC; clang is
  fine), and the Arch host's newer GCC waves it through. `inline const`
  value-init of a trivial type is constant-initialized identically (zero
  static-init cost) and needs no constexpr destructor — that's the v1.9.1
  fix at `kJsonRpcCodec` (the ONLY such site; found at the 1.9.0 wheel
  rebuild, which CI would have failed too).
- **`.scm` queries are embedded at CMake CONFIGURE time** (`configure_file`
  in `third_party/tree-sitter/CMakeLists.txt`); the query files are
  `CMAKE_CONFIGURE_DEPENDS` of that dir, so a query edit re-runs configure on
  the next `ninja` automatically.
- **The grammar registry is RUNTIME-extensible** (post-1.8.0 sliver): the old
  static array became a process-wide `QVector<LangEntry>` in
  `HighlightEngine.cpp` seeded from the vendored five; engines reconcile
  against a generation counter inside `refreshIfNeeded` (SAME language
  pointer = tree kept, only query/roles/folds rebuilt). The `CodeEditor`
  doors (`registerGrammar`/`loadGrammar`/`grammarAddress`/`unregisterGrammar`/
  `setCaptureRole`) type-erase the parser as a `qintptr` ADDRESS —
  tree-sitter types stay out of the public header; loaded grammar
  libraries are NEVER unloaded. **Since GATE 5 car U2 machine U2-1 the entry IS a
  FACTORY record, not a compiled language:** `LangEntry` keeps the recipe (grammar
  pointer + query TEXT + fold-node names + role overrides) plus a product pointer
  that is null until an engine asks, and `HighlightEngine::Language` — view-internal,
  never public, never bound — is the compiled IMMUTABLE half whose CONSTRUCTOR is the
  only place a `ts_query_new` happens (one call site, ZERO `ts_query_delete` sites in
  the layer). Compiled queries are INTERNED by (grammar pointer, source bytes) and
  NEVER freed, and a superseded `Language` is dropped WITHOUT being freed (an engine
  may hold what it handed out): the same never-unload stance as the grammar
  libraries, recorded as a leak SHAPE. So `setCaptureRole` costs NO recompile (the
  text is unchanged; the kind table and predicates rebuild, ~0.04 ms), a NEW query
  TEXT or grammar pays exactly ONE compile for the recipe rather than one per
  document, and a language nobody opens compiles NOTHING. The mutable half — parser,
  tree, viewport windows, folds, spans, dirty bits — stays per engine.
  `internedQueryCount()` is the test oracle (internal seam, process-wide, never
  resets: pins read DELTAS, and a registry write instantiates NOTHING, so an engine
  pass must be FORCED before the counter is read).

## Build & test (C++ host path)

Requirements: CMake ≥ 3.22, C++20, Qt6 ≥ 6.6 (Core/Gui/Widgets/Network/Test).
Ninja is what CI/README use. CI is the source of truth: `.github/workflows/ci.yml`
(archlinux container + ubuntu-24.04, both Release).

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
ninja -C build
ctest --test-dir build --output-on-failure
```

Ten ctest tests (the count is stable because a car that adds a support binary
adds no ctest entry — at the car I5 close the fakeserver, dapfake and `faketask`
are all support targets, each a build dependency of the test binary that drives
it):
`textbuffer` (core
property tests), `diff` (the pure
line-diff engine, M10; since car I6 J3 its slots also pin the six bound records'
value equality and the "the budget flag is a claim about the SEARCH, not the shape"
law), `search` (I1: the qmn::search engine — naive-
reference property pair on a fixed-seed corpus, the walk-contract/cancel/
refusal faces, and since I2 the LIST face `startList`/`fileListed` —
names-only enumeration, the both-ways contract audit that the query
walk never emits `fileListed`; GUITLESS like textbuffer/diff, the layer
is QtCore-only), `fuzzy` (I2: the qmn::fuzzy scorer — hand faces of the
frozen score law (boundary/camelCase seams, the adjacency-as-PAIR-bonus
two-sided reading, the lex-earliest tie class, the 'ß' simple-fold seam,
astral UTF-16 legs) + the 40 000-pair fixed-seed (0xC0FFEE) fuzz vs a
brute-force full-enumeration reference (the tie law pinned from BOTH
mechanisms, 513 tie-class legs, never vacuous); GUITLESS),
`lsp` (M8: JsonFraming + transports + RpcClient, then
the fakeserver/LspClient/DocumentSyncer/LspHub machines — this binary GROWS
machine by machine through M8, no further ctest entries inside the car),
`glue` (G2: `ProjectSession` over REAL editors — resolution, registry,
config fold, the attached-but-unclaimed hub path; NO server ever spawns,
the claimed-server machinery is tst_lsp's fakeserver turf), `dap` (car 4:
the EnvelopeCodec seam, then the DapCodec/DapClient machines, then the
D3 `DapHub` shelf machines over REAL editors — same
GROWS-machine-by-machine rule, `tests/dapfake/` is a support binary NOT
a ctest entry, its exit code is the far-side oracle), `codeeditor`
(widget tests), `demo` (drives the qmn-demo surface programmatically;
since D4 one slot drives the `--dap` door against `$<TARGET_FILE:dapfake>`
— spawning IS allowed here, unlike the `--lsp` door, because dapfake is
CI-built; the LIVE-adapter ritual `tools/probe_dap.sh` is manual, never
CI, but car 4 may not close without it), `ide` (I0…I5: drives the
qmn-ide-demo surface — project door, one-tab focus law, close/reopen
face, the Find-in-Files panel rows/refusals/cancel/reveal, the quick-open
pool/rank/activation/truncation/pool-switch-seam faces, the palette
registry/filter/run faces, the chord-mask tripwire (since I3 FIVE MORE
legs: F12 / Shift+F12 / F2 / Shift+Alt+F / Ctrl+. — none of those keys is
in the view's frozen table, and the view never sees them), and since I3
the LSP-depth faces — the outline dock's preorder rows + `outlineParentAt`
nesting (both wire shapes, the flat one REBUILT with the namesake
tie-break), the definition caret-at-START vs panel/outline caret-at-END
reveal laws, the references panel as the Find-in-Files panel's SECOND
producer (`resultsProducer()` names the owner), rename as ONE undo group +
its workspace-edit refusal face, the code-action row faces (applied edit /
command-only refusal), formatting through the applier, and the
bounded-wait-then-refuse face of a server that never becomes Ready — all
through the same programmatic doors the docks call, and since I4 the TASK
faces — the `.qmn/tasks.json` read + its loud refusals, the picker/palette/CLI
run doors, the one-at-a-time refusal + the terminate/stop legs, the pane's
read-only LOCK faces (typing/undo/redo refused, copy/selection/programmatic
replace free) + the paced replace's tail cap and hidden count, the two
matchers' SYMMETRIC cross-refusal + the noise-stays-text + the PHANTOM row's
reveal refusal, the three caps' skip faces, and problems-as-the-panel's-THIRD
producer with the diagnostics merge/restore pair — all through the window's own
doors; and since I5 the GIT faces — the probe/status/base-arm refusals read as
NAMES (never a sentence, never a guess), the status map as data with the
collapsed-directory inheritance, the tree color TABLE plus the delegate's wired
face (`projectTreeDelegateName()`), the base arming at the tab door with the
marks being the VIEW's arithmetic, the two git-side and two view-side caps
naming themselves in both directions, the CRLF-head-blob fold that must match
the loader's fold, the nav cycle that never oscillates, the Alt+J/Alt+K chords
with the revert carrying NO chord as DATA, the revert as ONE undo group per
shape behind its guard chain, the commit-invisible-until-asked + project-switch
retirement legs, the counted/shown re-arm cap ("typing costs no spawn"), and
the task run as the THIRD trigger with the git chrome never touching the shared
status bar — plus the `timeout`/impostor leg, whose fake `git` scripts are
BUILT IN THE TEST (a stuck one that must call `/usr/bin/sleep` ABSOLUTELY, and
an exit-0-nothing one) and pinned at BOTH ends of the wait). THE GIT SPAWN LAW
(owner, 2026-11-29): ctest spawns REAL git only over a scratch repo the slot
builds itself in a `QTemporaryDir` (`git init` + `-c user.name/-c user.email` +
a commit), NEVER at this repository and NEVER at a user tree; where git is
absent the expectation ADAPTS BY NAME (`no-repo` → `no-git`), never a fake pass,
and a `QSKIP` only where a leg genuinely cannot run. THE FIXTURE LAWS: a cap
leg's fixture must be COMMITTED before the arm ask (an unknown path answers
`no-blob` before the view ever sees the pair), and a slot that swaps PATH must
restore it before any further claim (QTEST_MAIN runs every slot in ONE process)
— the swap is also how the `no-git` and impostor faces are produced. THE IDEA
THAT THE VIEW MAY TALK TO GIT IS A LAYERING VIOLATION: `src/view/` never spawns,
the app hands it TEXT (`src/app/GitFace` is the QtCore-only face). THE I5 VIEW
DOORS AN APP MAY USE: `position()`, `lineCount()`, `document()->lineText(int)`,
`setSelection`, `revealAt`, `applyTextEdits`, `undo()`, `baseChanges()`,
`baseMarksStatus()`, `baseChangesCoarse()`, `baseMarksPending()`,
`setBaseText`/`clearBaseText`/`refreshBaseChanges()` — the test asserts through
those, never through a private door. THE SPAWN BOUNDARY
(owner grant, 2026-11-28, PLAN's I3 opening record; I4's far side joins the
same class): the I3 LSP-depth
drill slots DO spawn — the CI-built deterministic `fakeserver`,
`$<TARGET_FILE:fakeserver>`, the dapfake class tst_demo's --dap slot
already rides — armed through the window's own `armLspServer` door UNDER
THE BUILT-IN'S NAME ("clangd" replaced whole, so PATH clangd is still
NEVER spawned); I4's runner slots spawn the CI-built `tests/faketask/`
(`$<TARGET_FILE:faketask>` handed to the config file through the
`QMN_TEST_FAKE_TASK` define the test substitutes into `.qmn/tasks.json`), and
A PATH COMPILER IS NEVER SPAWNED BY CTEST — a toolchain is no more a CI
guarantee than clangd, and the real-toolchain story is the live ritual (PLAN's
I4 close record). Every OTHER slot keeps the old law whole (a hub slot
without an explicit spec path opens only UNCLAIMED languages), and the
real-user `.qmn/lsp.json` fold leg is pinned end-to-end once. The test
still names NO glue/lsp/search/QProcess type — IdeWindow.hpp keeps those behind
fwd-decls and the window's own read doors (outline*/jump/rename/format/
codeAction/resultsProducer/searchResult*/task*/problem*/outputPane) carry every
observation. Two wire facts pinned by the
car-4 live probe (2026-11-21, both adapters): on the DAP wire
`initialized` is the **ADAPTER'S** event — the client NEVER sends event
frames (a client-side one CRASHES gdb's python DAP server; dapfake exits
2 on one in every mode), and Ready rides the initialize RESPONSE alone
(opposite of LSP's client-sent `initialized`, which stays correct in
`src/lsp/`); the hub defers `configurationDone` behind the ANSWERED
`setBreakpoints` pushes but never gates it on the `launch` answer
(gdb answers `launch` only AFTER `configurationDone` — gating there
deadlocks the two sides).
`textbuffer`, `diff`, `search` and `fuzzy` are guiless; since M8 machine 4 the `lsp` binary
drives real `CodeEditor`s too (and D3 flipped `dap` to
`QTEST_MAIN`), so ctest sets
`QT_QPA_PLATFORM=offscreen` for `lsp`, `glue`, `dap`, `codeeditor`, `demo`
and `ide` (via `set_tests_properties`). Run one test:

```bash
ctest --test-dir build -R codeeditor --output-on-failure
```

Run a **single test function** by passing the slot name to the binary (must set
`QT_QPA_PLATFORM=offscreen` yourself when running outside ctest):

```bash
QT_QPA_PLATFORM=offscreen ./build/tests/tst_codeeditor cellWidthMatchesGlyphEngineAdvance
./build/tests/tst_textbuffer randomOpsVsReference          # guiless, no display needed
```

Headless smoke/bench runs of the apps (grammar comes from the file suffix;
`--language python|json|javascript` overrides on qmn-spike):

```bash
QT_QPA_PLATFORM=offscreen ./build/src/app/qmn-spike --exit-after-ms 2000 bigfile.py
QT_QPA_PLATFORM=offscreen ./build/src/app/qmn-demo  --exit-after-ms 300 bigfile.py
```

- **Never enable the Python extension on an Arch host.** The root option
  `QMN_BUILD_PYTHON` is OFF by default and CI stays Python-free; ON needs the
  container env (`bindings/Dockerfile`).
- Root CMake enables `CMAKE_POSITION_INDEPENDENT_CODE` **only** under
  `QMN_BUILD_PYTHON`, on purpose: the per-keystroke perf budgets were measured
  on non-PIC archives. Don't set PIC globally.
- C++ packaging smoke (both CI jobs run it): `cmake --install build --prefix
  <p>`, then configure `examples/consumer` with
  `-DCMAKE_PREFIX_PATH=<p>` — an external `find_package(qmn)` project.
  `qmn::internal_tree_sitter` is internal; consumers never link it themselves.
- There is **no lint, formatter, or typecheck config** in this repo (no
  clang-format / pre-commit). Match surrounding style; don't invent a formatter.

## Testing quirks

- `tst_textbuffer.cpp` is a property test: 2,000 random insert/delete ops
  checked against a naive `QString` reference with a **full treap-invariant
  check after every op**. Fixed seed (`0xC0FFEE`) — deterministic, so a failure
  is reproducible. Uses `QTEST_GUILESS_MAIN` (no display).
- Two tests are **timing-sensitive by design, and their failure mode is a
  vacuous pass, never a false fail**: `textRangeWalkStaysPrunedWithManyPieces`
  (guards the Gate-1 perf gate: 1,000 end-of-document probes on a 20k-piece
  doc, best-of-3, < 10 ms, ~100x margin) and `foldEndEscapesViewportParseClamp`
  (guards fold-vs-viewport-parse coverage). On a timing failure re-measure the
  bench before touching the budget.
- **A composed reason string needs a whole-string pin — `!isEmpty()` on one is
  vacuous.** Car E machine E2's WHEEL smoke caught a defect no ctest slot
  could: both `LspClient` and `DapClient` build their FAILED reason as
  `"<arm>: <captured transport issue>"`, and the capture slot was connected
  BELOW the `new RpcClient(...)` line — while RpcClient's own ctor slot (its
  `onTransportError` → `markGone` → `transportGone` → the client's `onGone`)
  runs NESTED INSIDE that same `transportError` emission. So the capture was
  the SECOND slot and the reason arrived as `transport never opened: ` with an
  EMPTY tail; the existing pins (`QVERIFY(!reason.isEmpty())`) passed on the
  bare prefix. **Connect order is the mechanism**: the capture must be the
  FIRST slot, i.e. connected before the RpcClient exists. Pin the stable half
  (our own `errorKindName` prefix) plus the PRESENCE of the Qt half
  (`reason.size() > prefix.size()`), and pin one whole string where the
  vocabulary is ours (`transport closed: ServerDied: process exited with code
  7`). PLAN's car E machine-E2 paragraph carries the full record.
- `tst_codeeditor.cpp` drives keyboard/mouse via `QTest`, asserts on model
  state (not pixels). It builds with `QTEST_MAIN` and needs offscreen.
- **No vision here.** Image/screenshot input is unavailable to the agent in
  this repo in principle — never try to verify rendering by reading
  PNG/screenshot files or "looking" at anything. This is a QPainter renderer,
  so pixel bugs (caret drift, cell metrics) are caught only by state/numeric
  assertions like `cellWidthMatchesGlyphEngineAdvance`. `examples/demo.{py,
  json,js}` double as fixtures for the exact-span role tables asserted there.
- **Pixel probes own their environment** (GATE 8 tail, 2027-01-02):
  `tst_codeeditor`'s main pins the QApplication palette (the theme
  Default is the LIVE palette, `ink()` reads `palette()` per call, and
  the offscreen palette is an image lottery — this host dark
  #323232/#ffffff, both distro twins light Fusion #ffffff/#000000) and
  points `FONTCONFIG_FILE` at `tests/portable_fonts.conf` (grayscale
  AA — ubuntu's LCD rgba=rgb forges red/green glyph-edge pixels,
  measured 71 false red-dominant pixels on plain text). A new color pin
  may never ride the image's palette or AA face; geometry fixtures
  derive from `lineHeight()`/`cellWidth()`, not from the host's
  ~19px/8.39 numbers (the popup fixture height is `pad + 21*lh − 4`;
  the diff-wrap band point rides the fragment's LAST EDGE). Witnessed:
  host + the arch twin + the ubuntu twin all at 10/10.
- When synthesizing a mouse drag, build press/move/release `QMouseEvent`s
  manually (`QTest::mouseMove` won't carry button state) and **never wrap the
  `sendEvent` calls in `Q_ASSERT`** — in release builds the macro strips the
  whole expression, events included.

## Python bindings (Shiboken6 wheel) — container-only pipeline

`./bindings/build_in_container.sh` (docker, mounts the repo):

- (no flag) — configure `-DQMN_BUILD_PYTHON=ON` + build + build-tree smoke and
  qtmonaco parity test; `--wheel` — **the shipping pipeline** (also the CI
  `wheel` job): `pip wheel` → `auditwheel repair --plat manylinux_2_34_x86_64`
  → smoke + parity against the *repaired* wheel with the repo off `sys.path`;
  `--codegen` — run the generator alone and print the generated files plus
  `mjb_rejected_functions.log`. **After adding public view/GLUE API, run
  `--codegen` and check the rejected log** — silently dropped functions never
  reach Python. Set `REBUILD_IMAGE=1` to rebuild the (slow) image.
- **Bound-type lists live in THREE copies and must stay in sync:** the
  typesystem's type entries, `bindings/CMakeLists.txt` (`HEADERS` + the
  `_generated` TU names), and the hand-reproduced codegen CLI in
  `build_in_container.sh --codegen`. The 1.6.1 run caught the drift for
  real: adding `CodeEditorTheme` to typesystem+CMake but not to the
  script's header list produced "type ... specified in typesystem, but not
  defined" and NO theme wrapper TU; the 1.7.0 machine-6 run caught the
  OPPOSITE drift (typesystem yes, `_generated` TU list no) — that configures
  CLEANLY and ninja silently compiles nothing for the type: it surfaces at
  container smoke import as `undefined symbol: init_qmn_view_...`. **The 1.19.0
  (car I5) run caught the THIRD shape, and it is the reassuring one:
  `BaseChange` + its two enums went into the typesystem and the `_generated` TU
  list, and the THIRD copy needed NO EDIT at all — a nested record inside an
  ALREADY-LISTED header (`CodeEditor.hpp`) is already in the generator's input
  set. The law to read off this: a type whose header is NOT listed errors at
  generation, a type INSIDE a listed header needs no listing, and the rejected
  log read BOTH ways is what proves which case you are in.** **THE FOURTH SHAPE,
  car I6 machine J3 (2026-11-29): a type in a NEW NAMESPACE makes all THREE copies
  grow** — the typesystem gained a `<namespace-type name="diff">` with the two owner
  classes as value-types and their six nested records, `bindings/CMakeLists.txt`
  gained the two `HEADERS` entries and NINE `_generated` TU names, and the
  `--codegen` CLI gained the same two headers; the nine pairs were PREDICTED from the
  pattern and CONFIRMED against the generator's file list BEFORE compiling (the set
  moved 44 → 62 by exactly those 18 files, ZERO lost). Both drift shapes are now
  PINNED, not remembered: **C17** deletes the typesystem's `<value-type name="Row"/>`
  and the generated list drops EXACTLY `qmn_diff_linediff_row_wrapper.cpp` + `.h`
  while CMake still lists the TU (the 1.7.0 shape, which configures CLEANLY and
  silently compiles nothing); **C18** injects an UNWRAPPABLE door
  (`std::function<void(int)>` parameter) and the rejected log grows by EXACTLY one
  line naming it while the file list is UNCHANGED — the control that proves an empty
  rejected log is not a BLIND log. What the
  binding wraps today: the four
  QObjects (`CodeEditor`/`CodeEditorOptions`/`CodeEditorTheme`/
  `CodeDocument`, ctors removed — editor-owned; the M10 standalone
  `CodeDocument()` stays C++-only, the diff view's detached original is fed
  through the string door instead; CAR D added one more REMOVE rule, not a
  new type — the attach ctor `CodeEditor(qmn::view::CodeDocument*,QWidget*)`
  is `remove="all"`, an honest absence: Python has no document to attach
  (the consumer-owned `CodeDocument()` stays removed too, and a
  garbage-collected owner decides car D's lifetime contract badly), so
  opening that door to Python is a lifetime-pin question for a later car,
  recorded in PLAN), `TextPosition`, **the `qmn::diff` layer since car I6 machine J3
  (`LineDiff` + `WordDiff` as value-types with STATIC-only doors and their six nested
  records — `Hunk`/`Row`/`Result` and `Token`/`Span`/`Result`; `QVector<record>` ↔
  `list`, and since the records got `operator==` they arrive as comparable Python
  objects)**, the NINE view-nested record structs (the five decoration records + M8 m5's
  `TextEdit` write record +
  M8 m6's `CompletionItem`/`HoverRange` popup payloads + **car I5's
  `BaseChange`** — the first record born on the READ side of a derived feature,
  and the wheel crossing was TAKEN because a plain-Qt view-nested record on an
  ALREADY-BOUND class is exactly the case that crosses) and every nested enum
  (including I5's `BaseChangeKind` + `BaseMarksStatus`, which need their own
  `<enum-type>` entries but NO TU of their own: since Shiboken 6.8 smart enums
  are emitted INSIDE the owning class's TU — the CodeEditor TU carries the
  `qRegisterMetaType` trio for each enum, the `BaseChangeKind:IntEnum` /
  `BaseMarksStatus:IntEnum` smart-enum entries and BOTH value tables
  (`Insert`/`Delete`/`Modify`, `NoBase`/`Live`/`Stale`/`TooLarge`/`DiffMode`) —
  while the module TU declares `init_qmn_view_CodeEditor_BaseChange(PyObject
  *enclosing)` and lists `{nullptr, "_qmn.qmn.view.CodeEditor.BaseChangeKind"}` +
  the status sibling in its type table: the record is a NESTED type, so the module
  root still carries `TextPosition` and nothing else of the kind; the I5
  `_generated` TU list grew by EXACTLY ONE name,
  `qmn_view_codeeditor_basechange_wrapper.cpp`, PREDICTED from the pattern and
  CONFIRMED against the codegen file list before compiling — the ritual that
  killed the 1.6.1 and 1.7.0 drifts — while **THE THIRD COPY (the header list in
  `build_in_container.sh --codegen`) NEEDED NO EDIT AT ALL**, because the record
  lives in `CodeEditor.hpp`, already listed there. THAT is the 1.6.1 drift shape
  IN REVERSE and it now belongs on the law: a type whose header is NOT listed
  errors at generation, a type INSIDE an already-listed header needs no listing,
  and the rejected-function log read BOTH ways is what proves which case you are
  in — at 1.19.0 the set is BYTE-IDENTICAL to 1.18.0 (1825 lines, `comm` empty
  both ways) with the new surface ABSENT because it CROSSED, and the generated
  list moves 47 → 49 = exactly that TU + its header. THE I5 CROSSING IS PINNED
  FROM PYTHON, never assumed: `_smoke_checks.py` reads `baseChanges()` as a list
  of records with four int fields and a nested-enum `kind`, pins the exact
  pure-delete record `[(2, 0, 2, 1, Delete)]`, both enum member sets, the
  record's DEFAULT (`BaseChange().kind == Modify` — a defaulted record is not a
  zeroed one) and `operator==` as `__eq__`, `refreshBaseChanges()` FALSE with NO
  base armed and TRUE as the manual escape, `baseMarksPending()` TRUE after an
  edit with the marks still the PREVIOUS table, and the whole diff-mode
  suppression-and-return block; `parity_monaco.py` pins the honest-absence PAIR
  BOTH ways —
  `qmn.Monaco` has NO `set_base_text`/`clear_base_text`/`base_changes`/
  `next_change`/`previous_change`/`revert_change` (qtmonaco's audited face has no
  change-gutter API at all, so an invented snake_case name would be a fake parity
  hook) while raw `qmn.CodeEditor` DOES carry the record, both enums and all
  seven doors. THREE wheel-side controls prove the legs have teeth (all three run
  against the INSTALLED repaired wheel, on COPIES, archived in
  `wheel-smoke-parity-i5-1.19.0.log`): flipping the expected `kind`
  `Delete`→`Modify` dies at that assert and PRINTS the real table
  `[(2, 0, 2, 1, <BaseChangeKind.Delete: 1>)]`; INJECTING a `set_base_text`
  attribute on the shim makes the honest-absence loop shout `set_base_text`; a
  typo'd door name in the raw-presence loop shouts — and the UNMUTATED parity copy
  goes green again right after, so the failures are the mutations, not the
  environment). THE RUNNER LAW that log records: `_smoke_checks.py` has NO
  `__main__` guard, it only DEFINES `run_checks()`, so invoking the FILE as a script
  runs NOTHING and exits 0 — a green that means nothing; `smoke_wheel.py` is the
  runner, and a control failing INSIDE `run_checks` is the proof the legs
  execute).
  **THE CAR I6 MACHINE J3 CROSSING (1.20.0), the biggest yet and the first in a NEW
  NAMESPACE: `qmn::diff`'s TWO owner classes (`LineDiff`, `WordDiff`) + their SIX
  nested records = EIGHT bound types,** plain-Qt, no QObjects, STATIC-only doors
  (`compute`, `tokenize`) and NO user-declared constructor — so the implicit default
  ctor SURFACES in Python and is NOT removed (the wheel does not hide what C++ hands
  out; the instance carries NOTHING and the smoke pins the trivial isinstance instead
  of inventing a refusal). The crossing is pinned FROM PYTHON against the INSTALLED
  repaired wheel (`/tmp/opencode/wheel-smoke-parity-i6-1.20.0.log`): byte-pinned hunk
  tables, the alignment rows with their `-1` blank cells, **`D =
  Σ(originalCount + modifiedCount)` RECOMPUTED IN PYTHON** (the third independent
  witness of the identity J1 pinned from the installed headers and the app's ratio
  math spends), the budget legs at EXPLICIT budgets (`starved.hunks == two.hunks` —
  the flag is about the search, not the answer; `[(1,3,1,3)]` with Σ=6 against a true 4
  — Σ OVERSTATES once the flag is set), `WordDiff` spans + `changedTokens`, `tokenize`
  as a returned list, and **the ABSENCE of `kAutoEditBudget`** pinned by name on both
  classes (`dir()` shows only the doors and the nested types) because a limit is a cost
  policy, not a number a consumer chases. **THE SIX RECORDS CAME TO CARRYING
  `operator==` BECAUSE THE WHEEL CAUGHT THAT THEY DID NOT**: every other bound record
  has one (Shiboken → `__eq__`), and without it a Python comparison of NON-EMPTY record
  lists falls back to identity — the first wheel run FAILED on exactly such a pin, which
  is how the layer's gap got found; after the operators landed the same pin passes, and
  `starved.hunks == two.hunks` is the standing wheel-side witness of `__eq__` working.
  The operators are additive (consumer-asked, no arithmetic touched) and pinned at the
  library face by
  `tst_diff::boundRecordFacesCarryValueEquality` + control C19 (remove one: the test
  stops compiling). THREE WHEEL CONTROLS, all with teeth, on COPIES: W1 flips an
  expected hunk boundary (the AssertionError PRINTED the real table), W2 injects
  `Monaco.diff_lines` on the SHIM (the honest-absence loop shouted), W3 typos a raw door
  (`tokenizeX`); each followed by the unmuted copy going green. And
  `parity_monaco.py`'s honest-absence PAIR: EIGHT invented snake_case names absent from
  the shim's editor AND class, SEVEN absent from the module root, NINE raw names present
  — the shim mirrors the TWO owner classes only (`__all__` now TEN names; the records
  ride INSIDE the classes, the I5 shape; `_qmn.qmn.diff.LineDiff is qmn.LineDiff` pinned
  BOTH ways). `pydemo` is the live consumer face (`--diff-hunks A B`, exit 0 = the walk
  RAN / exit 1 = the ask was impossible), NEVER a ctest entry.
  (M8 m7 added NO new type — its doors are plain
  `QString`/`QStringList` on the already-bound `CodeEditor`, so the three
  copies were untouched). **Since G3 the shelf crosses too** (all THREE
  copies grew glue entries): `qmn::glue::LspHub` +
  `qmn::glue::ProjectSession` — PUBLIC ctors, unlike the editor-owned view
  QObjects, the app builds and owns them — and the nested
  `LspHub::ServerSpec` record; **since car E machine E2 the third shelf
  member `qmn::glue::DapHub` crosses too**, and it needed NO new record type:
  one `object-type` entry, one `HEADERS` entry, one `_generated` TU
  (`qmn_glue_daphub_wrapper.cpp`, predicted from the pattern and CONFIRMED
  against the codegen file list before compiling). Its new container crossings
  are smoke-pinned, not assumed: `QVector<int>`↔`list` (the M5 precedent,
  re-pinned on the breakpoint read-back), `QMap<int,int>`↔an empty `dict`
  (`breakpointMap`, the genuinely new shape), `QJsonObject`↔`dict`
  (`adapterCapabilities`) and `QList<CodeEditor*>` OUT
  (`ProjectSession::editorsForUri`, car E1's fan-out door — always ONE element
  in Python, because the attach ctor stays `remove="all"`). The shelf half
  Shiboken can't translate
  drops BY TYPE ABSENCE (no remove rules): the eight `request*`/
  `resolveCompletionItem` feature doors (`FeatureHandler` = std::function)
  + `setTransportFactory`, the `syncerFor`/`clientFor*` returners
  (`qmn::lsp`/`protocol` types stay unbound — wrapping them would drag the
  whole protocol closure in), the four `apply*` doors (the defaulted
  `LspClient*` tail), and on DapHub its own two — `setTransportFactory`
  (std::function) and `client()` (the unbound `qmn::dap::DapClient*`).
  COUNT the shelf's drop set FROM the rejected log, never from this file — the
  E2 run's DapHub block was 9 lines: six private-seam bookkeeping lines
  (`handleScopes`, `handleStackTrace`, `handleVariables`, `liveViews`,
  `boundForUri`, `findBound`) + the usual `tr` noise + exactly those two public
  doors — and the post-codegen audit checks it BOTH ways: a drop the log does
  not show has crossed by accident.
  `RpcClient::Reply` stays unbound (its only carriers were the callbacks);
  `QJsonObject`/`QJsonValue` cross as DIRECT params/members for the first
  time — smoke-pinned, never assumed. Otherwise only `PerfStats` and the
  SlotEdit/UndoMark/std::function machinery stay unbound by design.
- **Pins are load-bearing:** `PySide6-Essentials==6.12.0` /
  `shiboken6_generator==6.12.0` at build time, `~=6.12.0` at runtime — the
  generated wrappers reference Qt_6.12 versioned symbols and versioned
  libpyside/libshiboken SONAMEs. Don't loosen.
- Codegen cannot run on the Arch host (the pip generator binary needs
  `libxml2.so.2`; Arch ships `libxml2.so.16` — do not symlink). The PySide6
  wheel ships **no Qt headers and no `Qt6Config.cmake`**, so `Dockerfile`
  unpacks a real Qt **6.12.0** — fetched from `mirror.yandex.ru/mirrors/qt.io`
  (`download.qt.io` connect-times out from this network, and aqt 3.3.0 can't
  parse the Qt≥6.9 one-package layout — don't try it).
- **The image's `dejavu-sans-mono-fonts` package is load-bearing:** the
  editor's default is `systemFont(FixedFont)`, and a font-package-less
  Rocky 9 base resolves "monospace" to a PROPORTIONAL fallback (space 4.4px
  vs `w` 11.4px measured), silently skewing the monospace cell arithmetic —
  the M10 parity ORIGINAL-column clicks landed ~2 cols off their word
  (2026-11-17). The gesture pins assume a real monospace, like any real
  user base has.
- **One Qt at runtime:** a `DT_NEEDED libQt6Core.so.6` resolves to the
  already-loaded PySide6-bundled Qt, but `dlopen()` *by path* would load a
  second copy. Never load Qt by absolute path, never ship Qt libs beside the
  extension; the wheel smoke asserts one `libQt6Core` (and since G3 one
  `libQt6Network` — the shelf drags protocol's `TcpTransport`) in
  `/proc/self/maps`, and since car E2 it also DIFFS the whole `/libQt6*` set
  across the DAP leg — the delta must be EMPTY (and never pump events inside
  that window with `PySide6.QtTest`: importing it loads `libQt6Test` and the
  delta then reports the test's own import). **Car I6 machine J3 added the same
  reading around the DIFF legs — calling `LineDiff.compute`/`WordDiff.compute`/
  `tokenize` FROM PYTHON loads NOTHING new**, which is the smoke-side witness of the
  catch-#5 finding: the layer was already absorbed into the one `.so` before any
  wrapper existed.)
- **Auditwheel exclude lists live in two places and must stay in sync:**
  `build_in_container.sh --wheel` and `[tool.cibuildwheel.linux]
  repair_command` in `pyproject.toml`. The cibuildwheel config is the *future*
  PyPI flow (its before-all Qt bootstrap is missing); the container pipeline
  is what ships.
- Wheel layout: `_qmn.abi3.so` at site-packages root + pure-Python `qmn/`
  shim (`bindings/python/qmn/__init__.py`) which **imports
  `PySide6.QtWidgets` and `PySide6.QtNetwork` before `_qmn`** (the wrapper
  resolves its `QWidget` base through shiboken's converter registry at
  import; the QtNetwork DT_NEEDED the G3 shelf adds must resolve against
  the ALREADY-LOADED bundled Qt — QtWidgets does not load it on its own).
- The qtmonaco drop-in class `qmn.Monaco` lives **in the Python shim only**:
  qtmonaco is **1-based** (`set_cursor`, `delete_line`, `set_highlighted_lines`,
  `insert_text`) while C++ `TextPosition` is 0-based — the conversion is done
  in Python, never in C++. Read-only edit doors raise `ValueError` Python-side
  (the C++ doors stay silent).
- Deliberate divergences: `set_vim_mode_enabled` exists and only **warns**
  (vim mode is out of scope forever — never implement it);
  `set_minimap_enabled` maps to the overview ruler, never a Chromium-style
  minimap; `open_diffs` SHIPPED with M10 (the plain-QString door + the
  shim; uri/options params accepted-and-ignored); the M8 m7 pair
  (`add_action`, `update_workspace_configuration`) SHIPPED in 1.8.0 on the
  view doors `addContextAction`/`setStoredWorkspaceConfiguration` (m7's
  precedent: plain-Qt-typed doors on an ALREADY-bound class need NO
  three-copies edit — only new record types do);
  `set_lsp_header`/`get_lsp_header` stay absent ON PURPOSE even after M8 —
  an honest `AttributeError` beats a silent no-op (the reason is recorded in
  PLAN's M8 machine-7 paragraph: a wire-only prepended header is a ±H offset
  tax on all six LSP paths).

## Model micro-benchmark (`tools/bench_model.cpp`)

Standalone g++, not part of CMake. Needs `libqmn_core.a` already built, and the
Qt6 include/lib paths below are **Arch Linux paths** (adjust for other distros):

```bash
g++ -O3 -std=c++20 tools/bench_model.cpp -Isrc/core/.. \
    build/src/core/libqmn_core.a \
    -isystem /usr/include/qt6/QtCore -isystem /usr/include/qt6 \
    -lQt6Core -o bench_model && ./bench_model <big-file>
```

**A perf claim here means an interleaved pair from ONE build.** Two traps
car D's close ran into (1.12.0): (1) hand-invoked core archives are a
different build — `g++ -fPIC -c` without `-DQT_NO_DEBUG` /
`-mno-direct-extern-access` runs the same bench ~5x slower, and pointing
`-Isrc` at a FOREIGN `TextBuffer.cpp` pairs one tree's header with another
tree's TU and segfaults the bench; (2) an absolute µs/op figure is not a
baseline — the same v1.11.0 source read 7.2 µs/op and 11.0 µs/op in two
runs of one session. To A/B a core change, build BOTH sides the release
way, in a throwaway worktree for the baseline:

```bash
git worktree add /tmp/wt-base HEAD~1 && cmake -S /tmp/wt-base -B /tmp/wt-base/build \
    -G Ninja -DCMAKE_BUILD_TYPE=Release && ninja -C /tmp/wt-base/build qmn_core
# then link bench_model against each archive with -I<that tree>/src, and
# interleave the runs (4+ each), never "measure now vs a number in a file"
```

The perf-table document (61 MiB / 1,000,001 lines) is regenerable
deterministically — recipe in `README.md` "Model micro-benchmark".
`tools/` also has `bench_highlight.cpp` and `bench_ts_split.cpp` — and
since I1 `bench_search.cpp` (the qmn::search walk + pure-scanText faces;
its link needs `-fPIC` on the Arch host: the TU destructs inline
QByteArray temporaries and a direct PC32 reference to Qt's PROTECTED
`QByteArray::_empty` becomes a REJECTED copy relocation in a PIE link —
the bare bench_model recipe does not ride on that luck; the measured
numbers ride PLAN's I1 close record, ctest pins the CAPS, never
wall-clock).

## Reference points

- Layering + roadmap + perf targets: `README.md`. Phased plan with DoD and
  risks (gate definitions, parity mapping, decided divergences): `PLAN.md`
  (the working record — GATE 4 and every gate opened after it) and
  `PLAN-archive.md` (GATE 1/1.5/2/3 records, moved WHOLE — nothing edited —
  at the 2026-11-30 compaction split; the md5 table of the moved segments is
  in that file's header and its split commit).
- What shipped per milestone (through v1.5.0): `CHANGELOG.md`.
- Vendored tree-sitter pins + query provenance + the json scm deviation:
  `third_party/tree-sitter/VENDORED.md`.
- Consumer + parity target: `qtmonaco` (GitHub `bec-project/qtmonaco`; local
  sibling `/home/kai/kaigit/PYQTP/packages/qtmonaco`) — the PySide6/`QWebEngineView` editor
  this widget replaces. Its Python API is mirrored by `qmn.Monaco`; parity is
  checked by `bindings/tests/parity_monaco.py`.
- Highlight demo documents and measured span tallies: `examples/README.md`.
