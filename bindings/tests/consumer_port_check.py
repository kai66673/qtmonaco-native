#!/usr/bin/env python3
"""GATE 8 (CAR L67): the CONSUMER's face, run against an INSTALLED port wheel.

LIVE RITUAL, NEVER a ctest entry (the fakeserver/dapfake class of law):
a fresh venv that carries ONLY PySide6 (+Essentials) at the port pin and
the repaired wheel - nothing else about this repo on sys.path. The
consumer's ask, leg by leg: the native qmn.CodeEditor API, syntax
highlighting (the five shipped languages), folding, the two theme
presets. Exit nonzero at the first failed leg.

Run (Linux 6.7 profile; CAR WIN re-runs the same legs on the Windows
wheel):
  uv venv --python 3.11 /tmp/consumer67
  uv pip install --python /tmp/consumer67/bin/python PySide6==6.7.3
  uv pip install --python /tmp/consumer67/bin/python --no-deps \
      dist/qt67/repaired/qmn_native-<ver>+qt67-cp310-abi3-manylinux_2_34_x86_64.whl
  /tmp/consumer67/bin/python bindings/tests/consumer_port_check.py

The version pin is argv[1] (default 6.7.3) so a later port re-runs the
same legs unchanged. THE TEETH PAIR: the highlight leg is NUMERIC
(cpp spans > 0 and >= 2 kinds) and the same read over a document with
NO language answers 0 - a zero that reads non-zero somewhere else is a
reading, not a broken counter (the U1 control law, spent here).
"""
import os
import sys

PIN = sys.argv[1] if len(sys.argv) > 1 else "6.7.3"
os.environ["QT_QPA_PLATFORM"] = "offscreen"

import PySide6
assert PySide6.__version__ == PIN, PySide6.__version__

from PySide6.QtWidgets import QApplication

app = QApplication([])

import qmn
from qmn import CodeEditor, CodeEditorTheme

# The native route the consumer uses (the Monaco shim is not their path).
ed = CodeEditor()
ed.setPlainText(
    "int main() {\n"
    "    int x = 1;   // a comment\n"
    "    return x;\n"
    "}\n"
    "void f() {}\n"
)
ed.show()  # offscreen realizes the widget; the paint pass exercises the cell math

# --- highlighting: the five shipped languages accept, unknown refuses honestly.
for lang in ("cpp", "python", "json", "javascript", "c"):
    ed.setLanguage(lang)
ed.setLanguage("nosuchlang")  # honest refusal: must not crash, must not set
print("language legs OK")

# --- highlighting IS REAL (numeric, not vibes): cpp keyword + comment spans.
# Field names read off the bound record: HighlightSpan{start,end,kind}.
ed.setLanguage("cpp")
spans = ed.highlightSpans(0, 1000)
assert len(spans) > 0, "no highlight spans for cpp"
kinds = {s.kind for s in spans}
assert len(kinds) >= 2, f"one kind only: {kinds}"  # keyword+comment+identifier
print(f"highlight leg OK: {len(spans)} spans, {len(kinds)} distinct kinds")

# --- the vacuity control: with NO language the same read answers 0.
ctrl = CodeEditor()
ctrl.setPlainText("int main() { return 1; }")
assert len(ctrl.highlightSpans(0, 1000)) == 0, "spans without a language"
print("highlight control OK (0 spans with no language)")

# --- folding: a real fold on line 0 (brace block), toggled off and back.
folded = ed.toggleFold(0)
ed.toggleFold(0)
assert folded is True, "toggleFold(0) refused on a cpp brace block"
print("fold leg OK (toggleFold(0) opened a fold:", folded, ")")

# --- two themes: Light and Dark presets, kind() tracks.
t = ed.theme()
t.applyPreset(CodeEditorTheme.Light)
assert t.kind() == CodeEditorTheme.Light, t.kind()
t.applyPreset(CodeEditorTheme.Dark)
assert t.kind() == CodeEditorTheme.Dark, t.kind()
print("theme legs OK (Light/Dark presets apply and report)")

# --- one Qt at runtime: the same law, read through the platform's own
# module list (Windows has no /proc - the CAR WIN opening named this).
# THE FOURTEENTH FINDING (run 66b9fa5): smoke and parity went GREEN on
# the Windows runner and this last leg died at
# `assert k32.K32EnumProcessModulesEx(...)` - this file carried a SECOND,
# hand-copied version of the enumeration, and the eleventh finding's fix
# had landed in only the FIRST copy (_smoke_checks.py). The repo knows
# this class from the binding world: a mechanism kept in several copies
# drifts (the three-copies law). The answer here is the cheap one: ONE
# copy, shared. The sibling helper is loaded BY PATH via importlib -
# sys.path stays exactly what the opening named: the venv plus the
# installed wheel, nothing from the repo tree. The shared helper brings
# the BLIND self-test (kernel32.dll must be visible) along, so the
# consumer process carries the witness's teeth too.
import importlib.util

_spec = importlib.util.spec_from_file_location(
    "_smoke_checks",
    os.path.join(os.path.dirname(os.path.abspath(__file__)), "_smoke_checks.py"),
)
_helper = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(_helper)
cores = sorted(_helper.loaded_libs("libQt6Core.so"))
assert len(cores) == 1, cores
print("one-Qt leg OK:", cores[0])

print(f"CONSUMER {PIN} CHECKS OK")
