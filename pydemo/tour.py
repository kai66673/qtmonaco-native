"""GATE 7 car M (M-3): pydemo's mirror of ShowcaseTour's pin table.

S2's pre-booked contract, lifted by the owner's GATE 7 pick: the Python
demo walks the SAME 14-row scripted pin table over the SAME frozen corpus,
printed leg-for-leg in the SAME shape (`PASS n: leg — detail`), exit
NONZERO at the first failed pin, honest SKIPs. It is a LIVE ritual
(never a ctest entry — the S1 law rides: clangd and debuggers are not CI
guarantees), and its value is the two drivers' tables DIFFING row-for-row
across the C++/python boundary: the same C++ machinery, driven from two
hosts.

The waiting machinery mirrors the C++ spin law (processEvents + 20 ms
tick + deadline); no pytest, no QtTest — the keystrokes ride RAW
QKeyEvents through sendEvent, exactly as the C++ tour's do.
"""

from __future__ import annotations

import copy
import sys
import time
from pathlib import Path

from PySide6.QtCore import QCoreApplication, QEvent, Qt
from PySide6.QtGui import QKeyEvent
from PySide6.QtWidgets import QApplication

import qmn

_STDERR = sys.stderr

# ------------------------------------------------------------- the frozen corpus
# Byte-copied from ShowcaseTour.cpp — the shape is load-bearing (the tour.py
# block has FIVE lines and deliberately NO trailing newline; line 2 is
# `x = sum (values)` so the {2,4} caret + four Shift+Right selects `sum `).
# This is the frozen truth S2 copies byte-for-byte (the C++ record's words).
K_TOUR_PY = (
    "import sys\n"
    "values = [1, 2]\n"
    "x = sum (values)\n"
    "def greet():\n"
    "    return x  # greet"
)

K_DIFF_ORIG = "alpha\none\nbeta\ntwo\ngamma\n"
K_DIFF_MOD = "alpha\nONE\nbeta\nTWO\ngamma\n"
K_DEMO_C = "int main(void) { return 0; }\n"


# --------------------------------------------------------- the print/pin state

class TourPrint:
    """The probe-style table on stderr (the C++ CLI installs its own stderr
    printer for the same reason: a piped ritual must own its table)."""

    def __init__(self) -> None:
        self.counter = 0

    def _line(self, verdict: str, leg: str, detail: str) -> None:
        self.counter += 1
        print("{} {}: {} — {}".format(verdict, self.counter, leg, detail),
              file=_STDERR, flush=True)

    def pass_leg(self, leg: str, detail: str) -> None:
        self._line("PASS", leg, detail)

    def skip_leg(self, leg: str, reason: str) -> None:
        self._line("SKIP", leg, reason)

    def fail_leg(self, leg: str, detail: str) -> bool:
        self._line("FAIL", leg, detail)
        return False  # so the caller can return it


# --------------------------------------------------------------- the spin law

def spin_until(predicate, timeout_ms: int) -> bool:
    """processEvents + 20 ms tick + deadline — the ONLY waiting machinery,
    mirroring the C++ spin helper (the C++ law: no QtTest anywhere)."""
    deadline = time.monotonic() + timeout_ms / 1000.0
    while time.monotonic() < deadline:
        if predicate():
            return True
        QCoreApplication.processEvents()
        time.sleep(0.02)
    return predicate()


def spin_for_message(window, awaited: list[str], timeout_ms: int) -> str:
    observed = ""
    def check() -> bool:
        nonlocal observed
        observed = window.statusBar().currentMessage()
        return observed in awaited
    spin_until(check, timeout_ms)
    return observed


def send_key(widget, key: Qt.Key, mods: Qt.KeyboardModifier = Qt.KeyboardModifier.NoModifier) -> None:
    press = QKeyEvent(QEvent.Type.KeyPress, key, mods)
    release = QKeyEvent(QEvent.Type.KeyRelease, key, mods)
    QApplication.sendEvent(widget, press)
    QApplication.sendEvent(widget, release)


def span_rows(spans) -> str:
    # One line per span so the two drivers' tables diff row-for-row (the
    # C++ `start-end:Kind` shape, byte-same).
    return " ".join("{}-{}:{}".format(s.start, s.end, s.kind.name)
                    for s in spans).strip()


def text_position(line: int, col: int):
    position = qmn.TextPosition()
    position.line = line
    position.col = col
    return position


def write_corpus_file(path: Path, content: str) -> bool:
    try:
        path.write_bytes(content.encode("utf-8"))
        return True
    except OSError:
        return False


# ------------------------------------------------------------------ the tour

def run_tour(window, config: dict) -> bool:
    """Mirrors runShowcaseTour leg-for-leg. `config` carries: corpus_dir,
    dapfake_path, fake_grammar_lib, py_grammar_lib, py_query_scm,
    lldb_dap_path, gdb_path, live_dap_skip_reason, clangd_enabled."""
    t = TourPrint()

    corpus_dir = Path(config["corpus_dir"])
    if not config["corpus_dir"]:
        return t.fail_leg("corpus", "no corpus_dir in the config")
    corpus_dir.mkdir(parents=True, exist_ok=True)
    tour_py = corpus_dir / "tour.py"
    diff_orig = corpus_dir / "diff_orig.txt"
    diff_mod = corpus_dir / "diff_mod.txt"
    demo_c = corpus_dir / "demo.c"
    wrote = all([
        write_corpus_file(tour_py, K_TOUR_PY),
        write_corpus_file(diff_orig, K_DIFF_ORIG),
        write_corpus_file(diff_mod, K_DIFF_MOD),
        write_corpus_file(demo_c, K_DEMO_C),
    ])
    if not wrote:
        return t.fail_leg("corpus",
                          "a corpus file could not be written under {}".format(corpus_dir))
    t.pass_leg("corpus", "4 frozen files under {}".format(corpus_dir))

    # ------------------------------------------------------------ leg 1: boot
    if not window.open_path(str(tour_py)):
        return t.fail_leg("boot", "open_path(tour.py) returned false")
    py_tab = window._current_editor()
    if py_tab is None or window._tabs.count() != 1:
        return t.fail_leg("boot", "editor count {}".format(window._tabs.count()))
    if py_tab.lineCount() != 5:
        return t.fail_leg("boot", "lineCount={}, expected 5".format(py_tab.lineCount()))
    position = py_tab.position()
    if (position.line, position.col) != (0, 0):
        return t.fail_leg("boot", "position after open is not {0,0}")
    t.pass_leg("boot", "1 tab, lineCount 5, caret {0,0}")

    # ------------------------------------------------------------ leg 2: model
    py_tab.setPosition(text_position(2, 4))
    position = py_tab.position()
    if (position.line, position.col) != (2, 4):
        return t.fail_leg("model", "setPosition({2,4}) did not stick")
    pre_edit = py_tab.toPlainText()
    for _ in range(4):
        send_key(py_tab, Qt.Key.Key_Right, Qt.KeyboardModifier.ShiftModifier)
    if py_tab.selectedText() != "sum ":
        return t.fail_leg("model", "selectedText()='{}', expected 'sum '".format(py_tab.selectedText()))
    insert_s = qmn.CodeEditor.TextEdit()
    insert_s.startLine = 2
    insert_s.startCol = 7
    insert_s.endLine = 2
    insert_s.endCol = 7
    insert_s.newText = "s"
    if py_tab.applyTextEdits([insert_s]) != 1:
        return t.fail_leg("model", "applyTextEdits did not apply exactly one edit")
    post_edit = (
        "import sys\n"
        "values = [1, 2]\n"
        "x = sums (values)\n"
        "def greet():\n"
        "    return x  # greet"
    )
    if py_tab.toPlainText() != post_edit:
        return t.fail_leg("model", "post-edit text is not the frozen string: '{}'".format(py_tab.toPlainText()))
    py_tab.undo()
    if py_tab.toPlainText() != pre_edit:
        return t.fail_leg("model", "undo did not restore the pre-edit bytes")
    t.pass_leg("model", "setPosition {2,4}, selection 'sum ', insertTextEdits 's'->`sums `, undo byte-identical")

    # -------------------------------------------------------- leg 3: highlight
    text_len = len(py_tab.toPlainText())
    golden = py_tab.highlightSpans(0, text_len)
    if not golden:
        return t.fail_leg("highlight", "zero spans on the python tab (grammar not alive?)")
    t.pass_leg("highlight", "{} spans: {}".format(len(golden), span_rows(golden)))

    # -------------------------------------------------------------- leg 4: diff
    if not window.open_diff_pair(str(diff_orig), str(diff_mod)):
        return t.fail_leg("diff", "open_diff_pair returned false")
    # 4 tabs (the DIFF leg's trio + the tour.py witness), the diff tab focused.
    if window._tabs.count() != 4 or window._tabs.currentIndex() != 3:
        return t.fail_leg("diff", "tabs={} current={}, expected 4 and the diff tab focused".format(
            window._tabs.count(), window._tabs.currentIndex()))
    diff_tab = window._current_editor()
    if not diff_tab.isDiffMode():
        return t.fail_leg("diff", "the focused tab is not a diff tab")
    diff_tab.setFocus()
    diff_tab.setPosition(text_position(0, 0))
    # Two separated replace-hunks at MODIFIED lines 1 and 3: F7 lands on each
    # in order, the third press is the strict-edge no-op (no wrap), Shift+F7
    # mirrors, its second press no-ops at the other edge.
    hops = [(Qt.KeyboardModifier.NoModifier, 1),
            (Qt.KeyboardModifier.NoModifier, 3),
            (Qt.KeyboardModifier.NoModifier, 3),
            (Qt.KeyboardModifier.ShiftModifier, 1),
            (Qt.KeyboardModifier.ShiftModifier, 1)]
    for mods, expected_line in hops:
        send_key(diff_tab, Qt.Key.Key_F7, mods)
        if diff_tab.position().line != expected_line:
            return t.fail_leg("diff", "F7 walk landed at line {}, expected {}".format(
                diff_tab.position().line, expected_line))
    if diff_tab.toPlainText() != K_DIFF_MOD:
        return t.fail_leg("diff", "the diff tab's text is not the modified corpus")
    t.pass_leg("diff", "the door's 3 tabs (tour-side count 4, the witnesses still open), "
                       "diff focused, F7 walk 1->3->3->1->1, text == modified corpus")

    # ---------------------------------------------------------- leg 5: grammar
    probe_path = corpus_dir / "probe.pyext"
    future_path = corpus_dir / "future.pyext"
    if not write_corpus_file(probe_path, K_TOUR_PY):
        return t.fail_leg("grammar", "probe.pyext could not be written")
    if "pyext" in CodeEditor_languages():
        return t.fail_leg("grammar", "the BEFORE face: 'pyext' is ALREADY registered (a dirty registry)")
    if not window.open_path(str(probe_path)):
        return t.fail_leg("grammar", "open_path(probe.pyext) returned false")
    probe_tab = window._current_editor()
    probe_tab.setLanguage("pyext")
    if probe_tab.language() or probe_tab.highlightSpans(0, len(probe_tab.toPlainText())):
        return t.fail_leg("grammar", "the BEFORE face: an unknown id left language()='{}' or spans non-empty".format(
            probe_tab.language()))
    t.pass_leg("grammar", "before-face: pyext absent, a pre-set tab stays plain (language() empty, zero spans)")
    if not config["py_grammar_lib"] or not config["py_query_scm"]:
        t.skip_leg("grammar-load", "no --grammar fixture configured (set the pygrammar .so + the vendored python .scm)")
    else:
        if not window.load_grammar_library(config["py_grammar_lib"], "pyext", "pyext",
                                           "tree_sitter_python", config["py_query_scm"]):
            return t.fail_leg("grammar-load", "load_grammar_library returned false")
        if window.statusBar().currentMessage() != "Грамматика «pyext» загружена (язык «pyext», вкладок: 0)":
            return t.fail_leg("grammar-load", "status='{}'".format(window.statusBar().currentMessage()))
        # The registration never resurrects the plain probe (the engine's
        # documented drop), so the tour RE-CALLS setLanguage, exactly like
        # the wheel face will.
        if probe_tab.language():
            return t.fail_leg("grammar-load", "the plain probe tab was resurrected without a setLanguage call")
        probe_tab.setLanguage("pyext")
        mine = probe_tab.highlightSpans(0, len(probe_tab.toPlainText()))
        if len(mine) != len(golden) or span_rows(mine) != span_rows(golden):
            return t.fail_leg("grammar-load", "pyext spans != the golden python table ({} vs {}): {}".format(
                len(mine), len(golden), span_rows(mine)))
        window.set_language_for_suffix("pyext", "pyext")
        if not write_corpus_file(future_path, K_TOUR_PY):
            return t.fail_leg("grammar-load", "future.pyext could not be written")
        if not window.open_path(str(future_path)):
            return t.fail_leg("grammar-load", "open_path(future.pyext) returned false")
        future_tab = window._current_editor()
        if future_tab.language() != "pyext" or span_rows(
                future_tab.highlightSpans(0, len(future_tab.toPlainText()))) != span_rows(golden):
            return t.fail_leg("grammar-load", "the future .pyext tab did not equal the golden table (language='{}')".format(
                future_tab.language()))
        t.pass_leg("grammar-load", "load==вкладок: 0, probe stays plain until setLanguage, spans EQUAL "
                                   "the golden table, future .pyext tab too: {}".format(span_rows(mine)))
        if config["fake_grammar_lib"]:
            before = len(CodeEditor_languages())
            if window.load_grammar_library(config["fake_grammar_lib"], "bogus"):
                return t.fail_leg("grammar-refusal", "the zeroed fixture was ACCEPTED")
            if window.statusBar().currentMessage() != "Библиотека «{}» отклонена: не подходящая грамматика".format(
                    config["fake_grammar_lib"]):
                return t.fail_leg("grammar-refusal", "status='{}'".format(window.statusBar().currentMessage()))
            if len(CodeEditor_languages()) != before:
                return t.fail_leg("grammar-refusal", "the registry moved on a refused library")
            t.pass_leg("grammar-refusal", "bogus library false + exact status, registry unmoved")
        else:
            t.skip_leg("grammar-refusal", "no bogus fixture configured")
        # Teardown of THIS leg: the registry is process-wide, so the tour
        # leaves exactly what it found.
        qmn.CodeEditor.unregisterGrammar("pyext")
        window.set_language_for_suffix("pyext", "")

    # -------------------------------------------------------- leg 6: settings
    # The pydemo mirror's own collect door, reached through the live module
    # (no second import of main.py — the classes must be the SAME objects).
    main_module = sys.modules.get("main") or sys.modules["__main__"]
    settings_from = main_module.settings_from
    baseline = window._settings
    changed = copy.copy(baseline)
    changed.tab_stop_width = 7
    changed.long_line_ruler_column = 80
    changed.soft_wrap_enabled = True
    changed.theme_preset = qmn.CodeEditorTheme.Preset.Dark
    window._apply_template(changed)
    knobs_rode = True
    for i in range(window._tabs.count()):
        editor = window._tabs.widget(i)
        opt = editor.options()
        if opt.tabStopWidth() != 7 or opt.longLineRulerColumn() != 80 or not opt.softWrapEnabled():
            knobs_rode = False
    if not knobs_rode:
        return t.fail_leg("settings", "tabStopWidth/longLineRuler/softWrap did not read back through options() on every tab")
    if window._settings.theme_preset != qmn.CodeEditorTheme.Preset.Dark or \
            window._current_editor().theme().kind() != qmn.CodeEditorTheme.Preset.Dark:
        return t.fail_leg("settings", "the M24 preset did not land (theme kind())")
    collected = settings_from(window._current_editor())
    if collected.tab_stop_width != 7 or collected.long_line_ruler_column != 80 \
            or not collected.soft_wrap_enabled \
            or collected.theme_preset != qmn.CodeEditorTheme.Preset.Dark:
        return t.fail_leg("settings", "collectSettings read back tabStop={} ruler={} softWrap={} preset={}".format(
            collected.tab_stop_width, collected.long_line_ruler_column,
            collected.soft_wrap_enabled, collected.theme_preset))
    window._apply_template(baseline)  # the 15-knob surface rides UNCHANGED
    t.pass_leg("settings", "4-knob subset (tabStop 7, ruler 80, softWrap on, Dark preset) rode "
                           "options()+theme() and collected back, baseline restored")

    # ----------------------------------------------------- leg 7: lsp-clangd
    if not config["clangd_enabled"]:
        t.skip_leg("lsp-clangd", "clangd leg not enabled (the ctest face forces it off; "
                                 "the live face resolves clangd from PATH)")
    else:
        window.set_lsp_enabled(True)  # BEFORE the open (the --lsp-after-open
        # path never didOpen's the old tabs — the C++ record rides)
        if not window.open_path(str(demo_c)):
            return t.fail_leg("lsp-clangd", "open_path(demo.c) returned false")
        c_tab = window._tabs.widget(window._tabs.count() - 1)
        if c_tab.language() != "c":
            return t.fail_leg("lsp-clangd", "demo.c did not resolve to the built-in 'c' language (language='{}')".format(
                c_tab.language()))
        c_tab.insertTextAt(text_position(0, 0), "bad(")
        diagnosed = spin_until(lambda: len(c_tab.diagnostics()) > 0, 20000)
        lsp_status = window.statusBar().currentMessage()
        diag_count = len(c_tab.diagnostics())  # read BEFORE the disarm
        window.set_lsp_enabled(False)  # disarm may clear the decorations
        if not diagnosed:
            return t.fail_leg("lsp-clangd", "no diagnostic decoration within 20 s of injecting 'bad(' (status='{}')".format(lsp_status))
        if not lsp_status:
            return t.fail_leg("lsp-clangd", "the status bar never spoke a server truth")
        t.pass_leg("lsp-clangd", "clangd claimed the tab, 'bad(' produced {} diagnostic decoration(s)".format(diag_count))

    # ------------------------------------------------------------- leg 8: DAP
    # The session's document is tour.py ITSELF (the S1-4 decision): the
    # identity pin is the witness that the auto-start arms the right tab.
    if window._tabs.widget(0) is not py_tab:
        return t.fail_leg("dap", "tab 0 is not the tour.py witness the session must register (tab 0 != the leg-1 editor)")
    dap_tab = py_tab

    if not config["dapfake_path"]:
        t.skip_leg("dap-dapfake", "no dapfake configured (the CI/tour stand-in; "
                                  "the live probe ritual owns real adapters)")
    else:
        faces: list[str] = []
        def collect(message: str) -> None:
            if message:
                faces.append(message)
        window.statusBar().messageChanged.connect(collect)
        window.set_dap_adapter(
            config["dapfake_path"],
            ["steps2", str(tour_py.resolve()), "3", "6", "4"])
        if not window.dap_enabled():
            return t.fail_leg("dap-dapfake", "arming returned an OFF door")
        msg = spin_for_message(window, ["DAP: пауза в потоке 7 (breakpoint)"], 30000)
        if msg != "DAP: пауза в потоке 7 (breakpoint)":
            return t.fail_leg("dap-dapfake", "status='{}'".format(msg))
        if not spin_until(lambda: list(dap_tab.breakpointLines()) == [2, 6], 5000):
            return t.fail_leg("dap-dapfake", "breakpointLines()='{}', expected the stored pair {{2,6}}".format(
                list(dap_tab.breakpointLines())))
        if not spin_until(lambda: dap_tab.highlightedLinesStart() == 2, 5000):
            return t.fail_leg("dap-dapfake", "the stopped band sits at {}, expected the frame line (2)".format(
                dap_tab.highlightedLinesStart()))
        position = dap_tab.position()
        if (position.line, position.col) != (2, 5):
            return t.fail_leg("dap-dapfake", "caret at {}:{} after the breakpoint stop, expected the frame (2,5)".format(
                position.line, position.col))
        if not spin_until(lambda: len(dap_tab.inlayHints()) == 1, 5000):
            return t.fail_leg("dap-dapfake", "{} value hints on the frame line, expected exactly one".format(
                len(dap_tab.inlayHints())))
        hint = dap_tab.inlayHints()[0]
        if (hint.line, hint.col, hint.text) != (2, 1, " = 42"):
            return t.fail_leg("dap-dapfake", "hint at {{{},{}}}='{}', expected {{2,1}}=' = 42'".format(
                hint.line, hint.col, hint.text))
        if not window.debug_step():
            return t.fail_leg("dap-dapfake", "debug_step() refused at a stopped pause")
        msg = spin_for_message(window, ["DAP: пауза в потоке 7 (step)"], 15000)
        if msg != "DAP: пауза в потоке 7 (step)":
            return t.fail_leg("dap-dapfake", "after step status='{}'".format(msg))
        if not spin_until(lambda: dap_tab.highlightedLinesStart() == 3, 5000):
            return t.fail_leg("dap-dapfake", "the stopped band sits at {} after the step, expected the step-frame line (3)".format(
                dap_tab.highlightedLinesStart()))
        position = dap_tab.position()
        if (position.line, position.col) != (3, 5):
            return t.fail_leg("dap-dapfake", "caret at {}:{} after the step, expected the step frame (3,5)".format(
                position.line, position.col))
        if not spin_until(lambda: len(dap_tab.inlayHints()) == 0, 5000):
            return t.fail_leg("dap-dapfake", "{} hints survived onto the step frame (def/greet carry no variable)".format(
                len(dap_tab.inlayHints())))
        if not window.debug_continue():
            return t.fail_leg("dap-dapfake", "debug_continue() refused at a stopped pause")
        msg = spin_for_message(window, ["DAP: продолжено"], 15000)
        if msg != "DAP: продолжено":
            return t.fail_leg("dap-dapfake", "after continue status='{}'".format(msg))
        if dap_tab.highlightedLinesStart() != -1:
            return t.fail_leg("dap-dapfake", "the band survived the continue ({})".format(
                dap_tab.highlightedLinesStart()))
        if not window.debug_stop():
            return t.fail_leg("dap-dapfake", "debug_stop() refused on a live session")
        msg = spin_for_message(window, ["DAP: сессия завершена (stopped)"], 15000)
        if msg != "DAP: сессия завершена (stopped)":
            return t.fail_leg("dap-dapfake", "session end status='{}'".format(msg))
        expected = [
            "DAP: адаптер {} — сессия начнётся с первой вкладкой".format(config["dapfake_path"]),
            "DAP: сессия запущена",
            "DAP: пауза в потоке 7 (breakpoint)",
            "DAP: пауза в потоке 7 (step)",
            "DAP: продолжено",
            "DAP: сессия завершена (stopped)",
        ]
        if faces != expected:
            return t.fail_leg("dap-dapfake", "the spoken status sequence is not the frozen one: got [{}]".format(
                " | ".join(faces)))
        # The refusal faces AFTER the end, through the same doors (the hub
        # stands, the session does not).
        if window.debug_step():
            return t.fail_leg("dap-dapfake", "debug_step() answered true on an ended session")
        if window.statusBar().currentMessage() != "DAP: шаг отклонён: нет паузы в готовой сессии":
            return t.fail_leg("dap-dapfake", "step-refusal status='{}'".format(window.statusBar().currentMessage()))
        if window.debug_continue():
            return t.fail_leg("dap-dapfake", "debug_continue() answered true on an ended session")
        if window.statusBar().currentMessage() != "DAP: продолжение отклонено: нет паузы в готовой сессии":
            return t.fail_leg("dap-dapfake", "continue-refusal status='{}'".format(window.statusBar().currentMessage()))
        if window.debug_stop():
            return t.fail_leg("dap-dapfake", "debug_stop() answered true on an ended session")
        if window.statusBar().currentMessage() != "DAP: остановка отклонена: нет активной сессии":
            return t.fail_leg("dap-dapfake", "stop-refusal status='{}'".format(window.statusBar().currentMessage()))
        window.set_dap_adapter("")
        if window.dap_enabled():
            return t.fail_leg("dap-dapfake", "the disarm left the door armed")
        if window.statusBar().currentMessage() != "DAP: адаптер остановлен":
            return t.fail_leg("dap-dapfake", "disarm status='{}'".format(window.statusBar().currentMessage()))
        t.pass_leg("dap-dapfake", "exact status walk: запущена -> пауза 7 (breakpoint) [band 2, caret "
                                  "{2,5}, dots {2,6} verbatim past EOF, hint {2,1}=' = 42' first-wins] -> "
                                  "step [пауза 7 (step), band 3, caret {3,5}, hints 0 on def greet()] -> "
                                  "продолжено [band cleared] -> завершена (stopped) -> three exact refusals "
                                  "-> адаптер остановлен; sequence exact")

    def run_live_leg(name: str, program: str, args: list[str]) -> bool:
        # PLAN's presence pins, the FULL door walk (S1-4): a REAL stop must
        # arrive, the caret must follow, the typed doors must ride that
        # stop. The launch face is the honest weak point (tour.py has no
        # shebang/exec bit); the exact live pins stay tools/probe_dap.sh's.
        window.set_dap_adapter(program, args)
        if not window.dap_enabled():
            return t.fail_leg(name, "arming an existing binary ({}) returned an OFF door".format(program))
        def settle() -> bool:
            m = window.statusBar().currentMessage()
            return (m.startswith("DAP: пауза")
                    or m.startswith("DAP: пуск отклонён")
                    or m.startswith("DAP: сессия завершена"))
        spin_until(settle, 45000)
        face = window.statusBar().currentMessage()
        if not face.startswith("DAP: пауза"):
            window.debug_stop()
            end_face = window.statusBar().currentMessage()
            window.set_dap_adapter("")
            return t.fail_leg(
                name, "no real stop within 45 s; the adapter's face was '{}' (session ended '{}') — the "
                      "tour launches tour.py itself (no shebang, no exec bit), unlaunchable by a real "
                      "adapter; the exact live pins are tools/probe_dap.sh's, and QMN_TOUR_NO_LIVE_DAP=1 "
                      "prints this leg as a skip".format(face, end_face))
        caret_line = dap_tab.position().line
        band_line = dap_tab.highlightedLinesStart()
        if band_line < 0:
            window.debug_stop()
            window.set_dap_adapter("")
            return t.fail_leg(name, "a stop arrived but the stopped band never painted (band={})".format(band_line))
        if not window.debug_step():
            window.debug_stop()
            window.set_dap_adapter("")
            return t.fail_leg(name, "debug_step() refused at a real stop")
        def settle2() -> bool:
            m = window.statusBar().currentMessage()
            return m.startswith("DAP: пауза") or m.startswith("DAP: сессия завершена")
        spin_until(settle2, 20000)
        stepped_line = dap_tab.position().line
        if not window.debug_continue():
            window.debug_stop()
            window.set_dap_adapter("")
            return t.fail_leg(name, "debug_continue() refused at a real stop")
        if not window.debug_stop():
            window.set_dap_adapter("")
            return t.fail_leg(name, "debug_stop() refused on a live session")
        end_face = window.statusBar().currentMessage()
        window.set_dap_adapter("")
        if not end_face.startswith("DAP: сессия завершена"):
            return t.fail_leg(name, "the session never reported its end (status='{}')".format(end_face))
        t.pass_leg(name, "real stop: '{}' caret at line {} (band {}); step -> caret line {}; end '{}'".format(
            face, caret_line, band_line, stepped_line, end_face))
        return True

    live_skip = config["live_dap_skip_reason"]
    if not config["lldb_dap_path"]:
        t.skip_leg("dap-lldb-dap", live_skip.replace("%1", "lldb-dap"))
    elif not run_live_leg("dap-lldb-dap", config["lldb_dap_path"], []):
        return False

    if not config["gdb_path"]:
        t.skip_leg("dap-gdb", live_skip.replace("%1", "gdb"))
    elif not run_live_leg("dap-gdb", config["gdb_path"], ["-i=dap"]):
        return False

    # ------------------------------------------------------- leg 9: teardown
    while window._tabs.count() > 0:
        window._close_tab_at(0)
    if window._tabs.count() != 0:
        return t.fail_leg("teardown", "tab count {} after closing every leg tab, expected 0".format(
            window._tabs.count()))
    if window.dap_enabled() or window.lsp_enabled():
        return t.fail_leg("teardown", "a hub still stands at the end of the tour (dap={} lsp={})".format(
            window.dap_enabled(), window.lsp_enabled()))
    t.pass_leg("teardown", "every leg tab closed, every hub disarmed, tab count 0 (a dapfake that "
                           "survived its terminate arm would leave the leg-8 '(stopped)' pin unearned)")
    return True


def CodeEditor_languages():
    return qmn.CodeEditor.availableLanguages()
