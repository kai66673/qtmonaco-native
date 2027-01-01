#!/usr/bin/env python3
"""qmn-pydemo - the Python analog of the C++ qmn-demo (src/app), on wheels.

A door-for-door mirror of the C++ tabbed demo: the same Russian window/menu/
status-bar UX, the same settings-template semantics (the dialog seeds from
what the user is looking at, and accepting pushes the template into every
open editor AND into future tabs), the same CLI contract (`--exit-after-ms`
for headless smoke runs, failures land in the status bar, never a blocking
dialog), and the SAME widget underneath: the C++ CodeEditor through the
shiboken wrappers of the shipped qmn_native wheel.

The settings surface is the FULL sixteen knobs of the C++ demo: the 15
option knobs ride `options()` (M19/M20/M21/M25, and car U0's inlay display
mode — the 15th options knob) and the 16th, the M24 theme preset, rides
`theme()` — `CodeEditorTheme` crosses the wheel bindings from
wheel 1.6.1 on, so the theme combo is the real thing here too. The 14th
option knob, the M25 soft-wrap toggle, needs a wheel that carries M25
(>= 1.7.0; the path dep into dist/ is always current); the 15th needs the
U0 enum on the wheel (>= 1.21.0).
"""

from __future__ import annotations

import argparse
import os
import re
import shutil
import sys
import tempfile
from dataclasses import dataclass, field
from importlib.metadata import PackageNotFoundError, version
from pathlib import Path

from PySide6.QtCore import QTimer
from PySide6.QtGui import QAction, QFont, QFontDatabase, QKeySequence
from PySide6.QtWidgets import (
    QApplication,
    QCheckBox,
    QComboBox,
    QDialog,
    QDialogButtonBox,
    QDoubleSpinBox,
    QFileDialog,
    QFontComboBox,
    QFormLayout,
    QGroupBox,
    QLabel,
    QMainWindow,
    QSpinBox,
    QTabWidget,
    QVBoxLayout,
)

# The wheel's Python shim (bindings/python/qmn/__init__.py): it imports
# PySide6.QtWidgets BEFORE the _qmn extension (the wrapper resolves its
# QWidget base through shiboken's converter registry) and flattens
# _qmn.qmn.view.* to qmn.CodeEditor / qmn.CodeEditorTheme.
from qmn import (CodeEditor, CodeEditorTheme, DapHub, LineDiff, LspHub,
                 ProjectSession, WordDiff)

APP_TITLE = "qtmonaco-native \u2014 \u0434\u0435\u043c\u043e\u043d\u0441\u0442\u0440\u0430\u0446\u0438\u044f (Python)"

# GATE 7 car M (M-1): the suffix->grammar map is the SESSION's seeded table
# (qmn.ProjectSession, the same object the C++ demo consults — its seed is
# byte-equal to the old local copy this mirror deleted). Reading it through
# the session is the door-for-door law: a `.qmn/lsp.json` "languages" fold
# or a `--grammar-suffix` override mutates ONE table, never two.


def read_text_file(path: str) -> tuple[str, str]:
    """(text, error), error "" on success. UTF-8 only, CRLF/CR normalized to
    LF - the same stance as the C++ demo loader (encoding detection stays a
    future milestone there too)."""
    candidate = Path(path)
    if not candidate.is_file():
        return "", "\u044d\u0442\u043e \u043d\u0435 \u0444\u0430\u0439\u043b"
    try:
        raw = candidate.read_bytes()
    except OSError as exc:
        return "", str(exc)
    # errors="replace" mirrors QString::fromUtf8's U+FFFD substitution.
    text = raw.decode("utf-8", "replace")
    return text.replace("\r\n", "\n").replace("\r", "\n"), ""


def walk_hunks(a_path: str, b_path: str) -> int:
    """THE CAR I6 J3 FACE: the layer's hunks walked IN PYTHON, no widget in sight.

    This door exists because the opening named the consumer-ask (PLAN's owner
    decision (b)): raw `qmn.LineDiff`/`qmn.WordDiff` for code that wants hunks
    WITHOUT a view — `Monaco.open_diffs` is the two-column VIEW mode and was never
    an answer to that question. So this is the crossing's LIVE foot: a real Python
    consumer of the eight bound types, running against the shipped wheel.

    WHAT IT PINS AS IT PRINTS (the numbers are spelled here, not read back from the
    library): `D = Σ(originalCount + modifiedCount)` recomputed IN PYTHON — the
    THIRD independent witness of the identity machine J1 pinned from the INSTALLED
    C++ headers and the one the IDE's rename ratio math spends (a C++ derivation
    outside this repository, the app's use, and here a Python re-derivation from the
    returned records). A pair with NO hunk prints "изменений нет" and is NOT a
    failure: zero hunks is the truth about identical files, the same posture as
    `--git-report`'s reported refusals.

    EXIT CODES (the I4 task-runner law, not a new invention): 0 = the walk RAN (a
    reported zero-hunk pair is the truth); 1 = the ASK was impossible (a file could
    not be read). The caps below are named constants, and their excess is COUNTED
    AND SHOWN — the I4/I5 skip law riding its third face.
    """
    kReportHunksMax = 20   # hunk rows printed before the "ещё N" line

    text_a, err_a = read_text_file(a_path)
    text_b, err_b = read_text_file(b_path)
    if err_a:
        print(f"дифф: не удалось прочитать «{a_path}»: {err_a}")
        return 1
    if err_b:
        print(f"дифф: не удалось прочитать «{b_path}»: {err_b}")
        return 1

    # The loader above already folded CRLF to LF, so these are the SAME line
    # sequences the C++ diff would see for these bytes — no second folding rule.
    lines_a = text_a.split("\n")
    lines_b = text_b.split("\n")
    if lines_a and lines_a[-1] == "":
        lines_a.pop()  # a trailing newline is not an extra empty line
    if lines_b and lines_b[-1] == "":
        lines_b.pop()

    result = LineDiff.compute(lines_a, lines_b)
    total_edits = sum(h.originalCount + h.modifiedCount for h in result.hunks)
    print(f"дифф: «{a_path}» ({len(lines_a)} строк) против «{b_path}» "
          f"({len(lines_b)} строк)")
    print(f"  hunks: {len(result.hunks)} · D = Σ(originalCount+modifiedCount) = "
          f"{total_edits} · budgetExhausted: {result.budgetExhausted}")
    if not result.hunks:
        print("  изменений нет (истина, а не отказ)")
        return 0

    printed = 0
    for index, hunk in enumerate(result.hunks):
        if printed >= kReportHunksMax:
            print(f"  (капка: не показаны {len(result.hunks) - printed} hunks)")
            break
        printed += 1
        kind = "replace"
        if hunk.originalCount == 0:
            kind = "insert"
        elif hunk.modifiedCount == 0:
            kind = "delete"
        print(f"  #{index} {kind} "
              f"оригинал:{hunk.originalLine}+{hunk.originalCount} "
              f"изменённый:{hunk.modifiedLine}+{hunk.modifiedCount}")

    # THE ALIGNMENT ROWS, counted rather than dumped: they are the diff view's one
    # slot per row, and a consumer can walk them without ever building a widget.
    blanks_a = sum(1 for r in result.rows if r.originalLine < 0)
    blanks_b = sum(1 for r in result.rows if r.modifiedLine < 0)
    print(f"  строк выравнивания: {len(result.rows)} "
          f"(пустых ячеек: оригинал {blanks_a}, изменённый {blanks_b})")

    # WORD-LEVEL SPANS for ONE pair of modified lines — the deterministic choice is
    # the FIRST hunk with a count on BOTH sides, because that is the only shape
    # where the word engine has a question to answer. No such hunk prints the honest
    # absence instead of inventing a pair.
    modify = next((h for h in result.hunks
                   if h.originalCount > 0 and h.modifiedCount > 0), None)
    if modify is None:
        print("  слова: нет пары изменённых строк (нет modify-hunk)")
    else:
        spans = WordDiff.compute(lines_a[modify.originalLine],
                                 lines_b[modify.modifiedLine])
        print(f"  слова (строка {modify.originalLine} против "
              f"{modify.modifiedLine}): changedTokens={spans.changedTokens} "
              f"budgetExhausted={spans.budgetExhausted}")
        for s in spans.originalSpans:
            print(f"    удалено [{s.start};{s.end})")
        for s in spans.modifiedSpans:
            print(f"    вставлено [{s.start};{s.end})")

    # THE TOKENIZER, one line, as the seam the layer exposes: token edges tile the
    # line, and a consumer can re-derive them from the text (the header's contract).
    tokens = WordDiff.tokenize(lines_a[0]) if lines_a else []
    print(f"  tokenize(первая строка): {len(tokens)} токенов, "
          f"покрытие = {sum(t.end - t.start for t in tokens)} из "
          f"{len(lines_a[0]) if lines_a else 0} единиц")
    return 0


def demo_default_code_font() -> QFont:
    """The C++ demoDefaultCodeFont() recipe: the CodeEditor ctor's shipped
    font, pixel-sized (the demo contract throughout is pixel sizes)."""
    font = QFontDatabase.systemFont(QFontDatabase.SystemFont.FixedFont)
    font.setPixelSize(14)
    font.setHintingPreference(QFont.HintingPreference.PreferNoHinting)
    return font


LineNumbersMode = CodeEditor.LineNumbersMode
CurrentLineMode = CodeEditor.CurrentLineMode

# The dialog's closed enum rows, same order/labels as the C++ dialog (the
# label table is what a human reads; the order must match the enums).
LINE_MODES = [
    LineNumbersMode.Off,
    LineNumbersMode.On,
    LineNumbersMode.Relative,
    LineNumbersMode.Interval,
]
LINE_MODE_LABELS = [
    "\u0412\u044b\u043a\u043b\u044e\u0447\u0435\u043d\u044b",  # Выключены
    "\u041e\u0431\u044b\u0447\u043d\u044b\u0435",  # Обычные
    "\u041e\u0442\u043d\u043e\u0441\u0438\u0442\u0435\u043b\u044c\u043d\u044b\u0435",  # Относительные
    "\u0418\u043d\u0442\u0435\u0440\u0432\u0430\u043b\u044c\u043d\u044b\u0435",  # Интервальные
]
CURRENT_LINE_MODES = [
    CurrentLineMode.Off,
    CurrentLineMode.Background,
    CurrentLineMode.BackgroundFrame,
]
CURRENT_LINE_LABELS = [
    "\u041d\u0435\u0442",  # Нет
    "\u0424\u043e\u043d",  # Фон
    "\u0424\u043e\u043d \u0438 \u0440\u0430\u043c\u043a\u0430",  # Фон и рамка
]

InlayHintsMode = CodeEditor.InlayHintsMode  # GATE 5 car U0: the smart enum on
# the OWNING class (the I5 nesting shape; U0-1's site correction — the enum is
# CodeEditor-nested, the public door stays options-only, the M19 rule).

# GATE 5 car U0 (15th options knob): the inlay DISPLAY mode rows, the C++
# dialog's exact table — row order = enum order (Off, Always, WhileCtrl), and
# the meanings are the per-mode lines beside the combo (the C++ kInlayMode*).
INLAY_MODES = [
    InlayHintsMode.Off,
    InlayHintsMode.Always,
    InlayHintsMode.WhileCtrl,
]
INLAY_MODE_LABELS = [
    "\u0421\u043a\u0440\u044b\u0442\u044b",  # Скрыты
    "\u0412\u0441\u0435\u0433\u0434\u0430",  # Всегда
    "\u041f\u043e\u043a\u0430 \u0443\u0434\u0435\u0440\u0436\u0438\u0432\u0430\u0435\u0442\u0441\u044f Ctrl",  # Пока удерживается Ctrl
]
INLAY_MODE_MEANINGS = [
    "\u0441\u043b\u043e\u0439 \u043f\u043e\u0434\u043f\u0438\u0441\u0435\u0439 \u043d\u0435 \u0440\u0438\u0441\u0443\u0435\u0442\u0441\u044f \u0432\u043e\u0432\u0441\u0435",  # слой подписей не рисуется вовсе
    "\u043f\u043e\u0434\u043f\u0438\u0441\u0438 \u0440\u0438\u0441\u0443\u044e\u0442\u0441\u044f \u0442\u043e\u043b\u044c\u043a\u043e \u0442\u0430\u043c, \u0433\u0434\u0435 \u043f\u043e\u0434 \u043d\u0438\u0445 \u0435\u0441\u0442\u044c \u043f\u0443\u0441\u0442\u043e\u0435 \u043c\u0435\u0441\u0442\u043e",  # подписи рисуются только там, где под них есть пустое место
    "\u0442\u043e\u0442 \u0436\u0435 \u043d\u0430\u0431\u043e\u0440, \u043d\u043e \u0441\u043b\u043e\u0439 \u0432\u043a\u043b\u044e\u0447\u0451\u043d, \u043f\u043e\u043a\u0430 \u0443\u0434\u0435\u0440\u0436\u0438\u0432\u0430\u0435\u0442\u0441\u044f Ctrl",  # тот же набор, но слой включён, пока удерживается Ctrl
]

ThemePreset = CodeEditorTheme.Preset

# M24 theme rows, the C++ dialog's table: Custom is deliberately NOT a row
# (a live editor only reaches it through manual role edits this demo never
# offers), and _index_of clamps such a seed to the Default row.
THEME_PRESETS = [ThemePreset.Default, ThemePreset.Light, ThemePreset.Dark]
THEME_LABELS = [
    "\u041f\u0430\u043b\u0438\u0442\u0440\u0430 (\u043f\u043e \u0443\u043c\u043e\u043b\u0447\u0430\u043d\u0438\u044e)",  # Палитра (по умолчанию)
    "\u0421\u0432\u0435\u0442\u043b\u0430\u044f",  # Светлая
    "\u0422\u0451\u043c\u043d\u0430\u044f",  # Тёмная
]


@dataclass
class EditorSettings:
    """Mirror of the C++ EditorSettings template, all fifteen knobs.
    Defaults = CodeEditor's shipped defaults, like the C++ tripwire test
    demands."""

    line_numbers_mode: LineNumbersMode = LineNumbersMode.On
    current_line_mode: CurrentLineMode = CurrentLineMode.Background
    long_line_ruler_column: int = 0  # 0 = off
    tab_stop_width: int = 4
    auto_indent_enabled: bool = True
    tab_changes_focus: bool = False
    overview_ruler_enabled: bool = True
    scroll_beyond_last_line_enabled: bool = False
    auto_close_enabled: bool = True
    read_only: bool = False
    indent_guides_enabled: bool = True
    soft_wrap_enabled: bool = False  # M25 word wrap (14th options knob)
    inlay_hints_mode: InlayHintsMode = InlayHintsMode.Always  # U0 (15th
    # options knob; the DEFAULT is Always — the shipped behavior minus the
    # overlap the paint policy now removes, the owner's answer at U0's opening)
    code_font: QFont = field(default_factory=demo_default_code_font)
    zoom_factor: float = 1.0
    theme_preset: ThemePreset = ThemePreset.Default


def apply_settings(editor: CodeEditor, settings: EditorSettings) -> None:
    """The options() object is the demo's one door in (as in C++): every
    setter delegates to the editor and the editor emits the *Changed
    signal. The M24 theme preset rides theme() next, mirroring the C++
    applySettings rule exactly."""
    options = editor.options()
    options.setLineNumbersMode(settings.line_numbers_mode)
    options.setCurrentLineMode(settings.current_line_mode)
    options.setLongLineRulerColumn(settings.long_line_ruler_column)
    options.setTabStopWidth(settings.tab_stop_width)
    options.setAutoIndentEnabled(settings.auto_indent_enabled)
    options.setTabChangesFocus(settings.tab_changes_focus)
    options.setOverviewRulerEnabled(settings.overview_ruler_enabled)
    options.setScrollBeyondLastLineEnabled(settings.scroll_beyond_last_line_enabled)
    options.setAutoCloseEnabled(settings.auto_close_enabled)
    options.setReadOnly(settings.read_only)
    options.setIndentGuidesEnabled(settings.indent_guides_enabled)
    options.setSoftWrapEnabled(settings.soft_wrap_enabled)  # M25 (14th options knob)
    options.setInlayHintsMode(settings.inlay_hints_mode)  # U0 (15th options knob)
    options.setCodeFont(settings.code_font)
    options.setZoomFactor(settings.zoom_factor)

    # M24 (14th knob): same-kind seeds skip applyPreset WHOLE - otherwise
    # every dialog accept would wipe the map and repaint. Any other kind
    # (a Custom left by manual edits included) applies the preset as-is.
    theme = editor.theme()
    if theme.kind() != settings.theme_preset:
        theme.applyPreset(settings.theme_preset)


def settings_from(editor: CodeEditor) -> EditorSettings:
    """Seeds the dialog from LIVE editor state (options never goes stale by
    the M19 contract; its getters are the template doors, M23-safe)."""
    options = editor.options()
    return EditorSettings(
        line_numbers_mode=options.lineNumbersMode(),
        current_line_mode=options.currentLineMode(),
        long_line_ruler_column=options.longLineRulerColumn(),
        tab_stop_width=options.tabStopWidth(),
        auto_indent_enabled=options.autoIndentEnabled(),
        tab_changes_focus=options.tabChangesFocus(),
        overview_ruler_enabled=options.overviewRulerEnabled(),
        scroll_beyond_last_line_enabled=options.scrollBeyondLastLineEnabled(),
        auto_close_enabled=options.autoCloseEnabled(),
        read_only=options.isReadOnly(),
        indent_guides_enabled=options.indentGuidesEnabled(),
        soft_wrap_enabled=options.softWrapEnabled(),  # M25
        inlay_hints_mode=options.inlayHintsMode(),  # U0 (the collect mirror's
        # mirrored half — the C++ C-A7 control's twin rides through this line)
        code_font=options.codeFont(),
        zoom_factor=options.zoomFactor(),
        theme_preset=editor.theme().kind(),  # M24: live kind, Custom included
    )


def _index_of(table: list, value) -> int:
    """Defensive row lookup (the C++ indexOfMode): an unknown value clamps
    to the first row - the bound enums are closed, so this only guards a
    library that renumbers rows on us."""
    try:
        return table.index(value)
    except ValueError:
        return 0


class SettingsDialog(QDialog):
    """Настройки->Параметры редактора… - the C++ EditorSettingsDialog's
    rows, the M24 theme combo included (wheel >= 1.6.1)."""

    def __init__(self, parent, initial: EditorSettings):
        super().__init__(parent)
        self.setWindowTitle("\u041f\u0430\u0440\u0430\u043c\u0435\u0442\u0440\u044b \u0440\u0435\u0434\u0430\u043a\u0442\u043e\u0440\u0430")
        self._seed = initial

        line_numbers = QComboBox(self)
        line_numbers.addItems(LINE_MODE_LABELS)
        line_numbers.setCurrentIndex(_index_of(LINE_MODES, initial.line_numbers_mode))
        current_line = QComboBox(self)
        current_line.addItems(CURRENT_LINE_LABELS)
        current_line.setCurrentIndex(_index_of(CURRENT_LINE_MODES, initial.current_line_mode))
        ruler = QSpinBox(self)
        ruler.setRange(0, 999)
        ruler.setValue(initial.long_line_ruler_column)
        theme = QComboBox(self)
        theme.addItems(THEME_LABELS)
        theme.setCurrentIndex(_index_of(THEME_PRESETS, initial.theme_preset))

        appearance = QGroupBox("\u0412\u043d\u0435\u0448\u043d\u0438\u0439 \u0432\u0438\u0434", self)
        appearance_form = QFormLayout(appearance)
        appearance_form.addRow("\u041d\u043e\u043c\u0435\u0440\u0430 \u0441\u0442\u0440\u043e\u043a:", line_numbers)
        appearance_form.addRow("\u041f\u043e\u0434\u0441\u0432\u0435\u0442\u043a\u0430 \u0442\u0435\u043a\u0443\u0449\u0435\u0439 \u0441\u0442\u0440\u043e\u043a\u0438:", current_line)
        appearance_form.addRow("\u041b\u0438\u043d\u0438\u044f-\u043e\u0433\u0440\u0430\u043d\u0438\u0447\u0438\u0442\u0435\u043b\u044c (\u0441\u0442\u043e\u043b\u0431\u0435\u0446):", ruler)
        appearance_form.addRow("\u0422\u0435\u043c\u0430:", theme)  # M24 (14th knob)

        font = QFontComboBox(self)
        family = initial.code_font.family()
        row = font.findText(family)
        if row < 0:  # aliases like "monospace" are rows of their own text
            font.addItem(family)
            row = font.count() - 1
        font.setCurrentIndex(row)
        font_px = QSpinBox(self)
        font_px.setRange(1, 128)  # the demo contract is pixel-sized fonts
        font_px.setValue(initial.code_font.pixelSize())
        zoom = QDoubleSpinBox(self)
        # The C++ dialog uses CodeEditor::kZoomFactorMin/Max; those static
        # constants do not cross the wheel, so the values are mirrored here
        # (the editor's own clamp stays the real authority).
        zoom.setRange(0.25, 4.0)
        zoom.setSingleStep(0.05)
        zoom.setValue(initial.zoom_factor)

        font_box = QGroupBox("\u0428\u0440\u0438\u0444\u0442", self)
        font_form = QFormLayout(font_box)
        font_form.addRow("\u0428\u0440\u0438\u0444\u0442:", font)
        font_form.addRow("\u0420\u0430\u0437\u043c\u0435\u0440:", font_px)
        font_form.addRow("\u041c\u0430\u0441\u0448\u0442\u0430\u0431:", zoom)

        tab_stop = QSpinBox(self)
        tab_stop.setRange(1, 32)  # the editor clamps >= 1; 32 is demo sanity
        tab_stop.setValue(initial.tab_stop_width)
        auto_indent = QCheckBox("\u0410\u0432\u0442\u043e\u043e\u0442\u0441\u0442\u0443\u043f \u043f\u0440\u0438 Enter", self)
        auto_indent.setChecked(initial.auto_indent_enabled)
        auto_close = QCheckBox("\u0410\u0432\u0442\u043e\u0437\u0430\u043a\u0440\u044b\u0442\u0438\u0435 \u0441\u043a\u043e\u0431\u043e\u043a \u0438 \u043a\u0430\u0432\u044b\u0447\u0435\u043a", self)
        auto_close.setChecked(initial.auto_close_enabled)
        indent_guides = QCheckBox("\u0412\u0435\u0440\u0442\u0438\u043a\u0430\u043b\u044c\u043d\u044b\u0435 \u043b\u0438\u043d\u0438\u0438 \u043e\u0442\u0441\u0442\u0443\u043f\u043e\u0432", self)
        indent_guides.setChecked(initial.indent_guides_enabled)
        soft_wrap = QCheckBox("\u041f\u0435\u0440\u0435\u043d\u043e\u0441 \u0434\u043b\u0438\u043d\u043d\u044b\u0445 \u0441\u0442\u0440\u043e\u043a \u043f\u043e \u0441\u043b\u043e\u0432\u0430\u043c", self)
        soft_wrap.setChecked(initial.soft_wrap_enabled)  # M25 (14th options knob)
        # GATE 5 car U0 (15th options knob): the mode combo (row order = enum
        # order) + the LIVE LINE — the C++ EditorSettingsDialog's pair. The
        # attributes are kept BEFORE the connect/setIndex because the seeded
        # index change FIRES the handler (the C++ seed-after-connect order).
        inlay_mode = QComboBox(self)
        for inlay_label in INLAY_MODE_LABELS:
            inlay_mode.addItem(inlay_label)
        inlay_face = QLabel(self)
        inlay_face.setWordWrap(True)
        self._inlay_combo = inlay_mode
        self._inlay_face = inlay_face
        self._inlay_seed = ""  # the app-composed counts sentence, kept for the
        # re-compose with each meaning (the C++ inlayFaceSeed_)
        inlay_mode.currentIndexChanged.connect(self._update_inlay_face)
        inlay_mode.setCurrentIndex(_index_of(INLAY_MODES, initial.inlay_hints_mode))
        tab_focus = QCheckBox("Tab \u043f\u0435\u0440\u0435\u0432\u043e\u0434\u0438\u0442 \u0444\u043e\u043a\u0443\u0441 (\u043d\u0435 \u043e\u0442\u0441\u0442\u0443\u043f)", self)
        tab_focus.setChecked(initial.tab_changes_focus)
        overview_ruler = QCheckBox("\u041b\u0438\u043d\u0435\u0439\u043a\u0430 \u043e\u0431\u0437\u043e\u0440\u0430 \u0441\u043f\u0440\u0430\u0432\u0430", self)
        overview_ruler.setChecked(initial.overview_ruler_enabled)
        scroll_past_end = QCheckBox("\u041f\u0440\u043e\u043a\u0440\u0443\u0442\u043a\u0430 \u0437\u0430 \u043f\u043e\u0441\u043b\u0435\u0434\u043d\u0435\u0439 \u0441\u0442\u0440\u043e\u043a\u043e\u0439", self)
        scroll_past_end.setChecked(initial.scroll_beyond_last_line_enabled)
        read_only = QCheckBox("\u0422\u043e\u043b\u044c\u043a\u043e \u0447\u0442\u0435\u043d\u0438\u0435", self)
        read_only.setChecked(initial.read_only)

        text = QGroupBox("\u0422\u0435\u043a\u0441\u0442 \u0438 \u043f\u043e\u0432\u0435\u0434\u0435\u043d\u0438\u0435", self)
        text_form = QFormLayout(text)
        text_form.addRow("\u0428\u0438\u0440\u0438\u043d\u0430 \u0442\u0430\u0431\u0443\u043b\u044f\u0446\u0438\u0438:", tab_stop)
        text_form.addRow(auto_indent)
        text_form.addRow(auto_close)
        text_form.addRow(indent_guides)
        text_form.addRow(soft_wrap)  # M25 (14th options knob)
        text_form.addRow("\u041f\u043e\u0434\u043f\u0438\u0441\u0438 (inlay):", inlay_mode)  # U0
        text_form.addRow(inlay_face)  # the live line (app-seeded face)
        text_form.addRow(tab_focus)
        text_form.addRow(overview_ruler)
        text_form.addRow(scroll_past_end)
        text_form.addRow(read_only)

        buttons = QDialogButtonBox(
            QDialogButtonBox.StandardButton.Ok | QDialogButtonBox.StandardButton.Cancel,
            self,
        )
        buttons.accepted.connect(self.accept)
        buttons.rejected.connect(self.reject)

        layout = QVBoxLayout(self)
        layout.addWidget(appearance)
        layout.addWidget(font_box)
        layout.addWidget(text)
        layout.addWidget(buttons)

        # Named through attributes so settings() can read the rows back.
        self._line_numbers, self._current_line, self._ruler = line_numbers, current_line, ruler
        self._theme_combo = theme
        self._font, self._font_px, self._zoom = font, font_px, zoom
        self._tab_stop = tab_stop
        self._checks = {
            "auto_indent_enabled": auto_indent,
            "auto_close_enabled": auto_close,
            "indent_guides_enabled": indent_guides,
            "soft_wrap_enabled": soft_wrap,  # M25
            "tab_changes_focus": tab_focus,
            "overview_ruler_enabled": overview_ruler,
            "scroll_beyond_last_line_enabled": scroll_past_end,
            "read_only": read_only,
        }

    def set_inlay_hints_face(self, face: str) -> None:
        """The C++ seed door: the NUMBERS are the app's (the view's own count
        doors), the dialog counts nothing and re-composes the meaning line."""
        self._inlay_seed = face
        self._update_inlay_face()

    def _update_inlay_face(self) -> None:
        text = "\u0440\u0435\u0436\u0438\u043c: " + INLAY_MODE_MEANINGS[
            self._inlay_combo.currentIndex()]  # режим: <meaning>
        if self._inlay_seed:
            text = self._inlay_seed + " \u00b7 " + text
        self._inlay_face.setText(text)

    def settings(self) -> EditorSettings:
        result = EditorSettings(
            line_numbers_mode=LINE_MODES[self._line_numbers.currentIndex()],
            current_line_mode=CURRENT_LINE_MODES[self._current_line.currentIndex()],
            long_line_ruler_column=self._ruler.value(),
            tab_stop_width=self._tab_stop.value(),
            code_font=self._seed_font_result(),
            zoom_factor=self._zoom.value(),
            theme_preset=THEME_PRESETS[self._theme_combo.currentIndex()],  # M24
            inlay_hints_mode=INLAY_MODES[self._inlay_combo.currentIndex()],  # U0
        )
        for name, check in self._checks.items():
            setattr(result, name, check.isChecked())
        return result

    def _seed_font_result(self) -> QFont:
        """The C++ rule: the seed font is PATCHED, never rebuilt - only the
        two edited fields move, family switching only on a real row change
        (aliases like "monospace" must not get rewritten on the way out)."""
        font = QFont(self._seed.code_font)
        row_text = self._font.currentText()
        if row_text and row_text != self._seed.code_font.family():
            chosen = self._font.currentFont().family()
            if chosen:
                font.setFamily(chosen)
        font.setPixelSize(self._font_px.value())
        return font


class MainWindow(QMainWindow):
    """The C++ MainWindow: tabs of CodeEditors + Файл/Настройки menus + a
    caret/selection status readout."""

    def __init__(self) -> None:
        super().__init__()
        self.setWindowTitle(APP_TITLE)
        self.resize(1100, 700)
        self._settings = EditorSettings()  # the template for new tabs
        self._last_dir = ""
        # GATE 7 car M (M-1): ONE ProjectSession owns the open route, exactly
        # as the C++ demo's session_ (G2's law): the workspace root, the
        # .qmn/lsp.json fold, the suffix->language table and the document
        # registry. No hub is attached at this machine — the attached-but-
        # unclaimed shape (the glue ctest's), which is also the C++ demo's
        # shape without --lsp.
        self._session = ProjectSession()
        # GATE 7 car M (M-2): the two hubs ride exactly as the C++ demo's —
        # built only behind their doors, kept alive BY NAME (the U0 lifetime
        # law), the session attached to the LSP hub and the DAP hub
        # attached to the session. The ride queue is the S1-3 CLI face.
        self._hub = None
        self._dap_hub = None
        self._dap_started = False
        self._dap_adapter = ""
        self._dap_adapter_args: list[str] = []
        self._dap_program = ""
        self._debug_ride: list[str] = []

        self._tabs = QTabWidget(self)
        self._tabs.setTabsClosable(True)
        self._tabs.setDocumentMode(True)
        self.setCentralWidget(self._tabs)
        self._tabs.tabCloseRequested.connect(self._close_tab_at)
        self._tabs.currentChanged.connect(self._on_tab_changed)

        file_menu = self.menuBar().addMenu("&\u0424\u0430\u0439\u043b")
        open_action = QAction("&\u041e\u0442\u043a\u0440\u0442\u044c\u2026", self)
        open_action.setShortcut(QKeySequence.StandardKey.Open)
        open_action.triggered.connect(self._choose_files)
        file_menu.addAction(open_action)
        grammar_action = QAction(
            "&\u0417\u0430\u0433\u0440\u0443\u0437\u0438\u0442\u044c \u0433\u0440\u0430\u043c\u043c\u0430\u0442\u0438\u043a\u0443\u2026", self)
        grammar_action.triggered.connect(self._choose_grammar_library)
        file_menu.addAction(grammar_action)  # S1-2's mouse route, mirrored
        file_menu.addSeparator()
        close_action = QAction("&\u0417\u0430\u043a\u0440\u044b\u0442\u044c \u0432\u043a\u043b\u0430\u0434\u043a\u0443", self)
        close_action.setShortcut(QKeySequence.StandardKey.Close)
        close_action.triggered.connect(lambda: self._close_tab_at(self._tabs.currentIndex()))
        file_menu.addAction(close_action)

        settings_menu = self.menuBar().addMenu("&\u041d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438")
        settings_action = QAction("\u041f\u0430\u0440\u0430\u043c\u0435\u0442\u0440\u044b &\u0440\u0435\u0434\u0430\u043a\u0442\u043e\u0440\u0430\u2026", self)
        # Portable shortcut text instead of Qt.Modifier|Qt.Key bit math:
        # PySide6 6.12 exposes those as Python enums of different types.
        settings_action.setShortcut(QKeySequence("Ctrl+,"))
        settings_action.triggered.connect(self._edit_settings)
        settings_menu.addAction(settings_action)

        self._status_label = QLabel(self)
        self.statusBar().addPermanentWidget(self._status_label)
        self._update_status_label()

    # --- the --lsp door (setLspEnabled mirror) -------------------------------

    def lsp_enabled(self) -> bool:
        return self._hub is not None

    def dap_enabled(self) -> bool:
        return self._dap_hub is not None

    def set_lsp_enabled(self, enabled: bool) -> None:
        if enabled == (self._hub is not None):
            return
        if not enabled:
            # ~LspHub is the honest teardown (didClose for every document,
            # then shutdown/exit per server); the popups are VIEW-side, so
            # sweep them by hand — nobody is left to hide them.
            for i in range(self._tabs.count()):
                editor = self._tabs.widget(i)
                if isinstance(editor, CodeEditor):
                    editor.hideCompletionList()
                    editor.hideHover()
            self._session.attachHub(None)  # detach BEFORE the hub dies
            self._hub = None
            self.statusBar().showMessage(
                "LSP: \u0441\u0435\u0440\u0432\u0435\u0440\u044b \u043e\u0441\u0442\u0430\u043d\u043e\u0432\u043b\u0435\u043d\u044b")
            return
        # Built-in specs only (the hub ships clangd under its own name);
        # the session forwards its workspace root and REPLAYS a config it
        # already read. The per-tab openDocument calls wire the claim and
        # the M8 popup triggers session-side (the G2 law).
        self._hub = LspHub()
        self._session.attachHub(self._hub)
        self.statusBar().showMessage(
            "LSP: \u0432\u043a\u043b\u044e\u0447\u0451\u043d (\u0441\u043f\u0435\u043a\u0438 \u0438\u0437 \u043a\u043e\u0440\u043e\u0431\u043a\u0438)")

    # --- the --dap door (setDapAdapter mirror) --------------------------------

    def set_dap_adapter(self, adapter_program: str,
                        adapter_args: list[str] | None = None,
                        launch_program: str = "") -> None:
        adapter_args = adapter_args or []
        if not adapter_program:
            if self._dap_hub is None:
                return
            # The orderly stop FIRST (barrier + sessionEnded while the
            # status bar is still alive to say so); then the hub's death is
            # the honest teardown. No decoration sweep by hand: unlike the
            # LSP popups, these are editor-side feeds the hub CLEARS on the
            # way out.
            self._dap_hub.stopDebugging()
            self._dap_hub = None
            self._dap_started = False
            self._dap_program = ""
            self._dap_adapter = ""
            self._dap_adapter_args = []
            self._debug_ride = []
            self.statusBar().showMessage(
                "DAP: \u0430\u0434\u0430\u043f\u0442\u0435\u0440 \u043e\u0441\u0442\u0430\u043d\u043e\u0432\u043b\u0435\u043d")
            return
        if self._dap_hub is not None:  # re-arm: the simple honest shape
            self._dap_hub.stopDebugging()
            self._dap_hub = None
            self._dap_started = False
            self._debug_ride = []
        self._dap_adapter = adapter_program
        self._dap_adapter_args = list(adapter_args)
        self._dap_program = launch_program
        self._dap_hub = DapHub()
        self._dap_hub.attachProject(self._session)  # the G2 uri map resolves
        # EVERY answer route on the shelf is a SIGNAL — the demo tells the
        # status bar what the session says (byte-copied faces):
        self._dap_hub.sessionStarted.connect(self._on_dap_session_started)
        self._dap_hub.launchRejected.connect(
            lambda message: self.statusBar().showMessage(
                "DAP: \u043f\u0443\u0441\u043a \u043e\u0442\u043a\u043b\u043e\u043d\u0451\u043d: {}".format(message)))
        def on_session_ended(reason: str) -> None:
            self.statusBar().showMessage(
                "DAP: \u0441\u0435\u0441\u0441\u0438\u044f \u0437\u0430\u0432\u0435\u0440\u0448\u0435\u043d\u0430 ({})".format(reason))
            self._debug_ride = []  # an undrained ride dies with its session
        self._dap_hub.sessionEnded.connect(on_session_ended)
        self._dap_hub.debugStopped.connect(
            lambda thread_id, reason: (
                self.statusBar().showMessage(
                    "DAP: \u043f\u0430\u0443\u0437\u0430 \u0432 \u043f\u043e\u0442\u043e\u043a\u0435 {} ({})".format(thread_id, reason)),
                self._maybe_fire_debug_ride("stopped"))[0])
        self._dap_hub.debugContinued.connect(
            lambda: (self.statusBar().showMessage(
                "DAP: \u043f\u0440\u043e\u0434\u043e\u043b\u0436\u0435\u043d\u043e"),
                self._maybe_fire_debug_ride("continued"))[0])
        self._dap_hub.sourceUnresolved.connect(
            lambda source, response: self.statusBar().showMessage(
                "DAP: \u043a\u0430\u0434\u0440 \u0432\u043d\u0435 \u043e\u0442\u043a\u0440\u044b\u0442\u044b\u0445 \u0444\u0430\u0439\u043b\u043e\u0432: {}".format(
                    source.get("path", ""))))
        self.statusBar().showMessage(
            "DAP: \u0430\u0434\u0430\u043f\u0442\u0435\u0440 {} \u2014 \u0441\u0435\u0441\u0441\u0438\u044f \u043d\u0430\u0447\u043d\u0451\u0442\u0441\u044f \u0441 \u043f\u0435\u0440\u0432\u043e\u0439 \u0432\u043a\u043b\u0430\u0434\u043a\u043e\u0439".format(adapter_program))
        first = self._tabs.widget(0)
        if isinstance(first, CodeEditor):  # armed LATE too: the CLI arms
            self._maybe_start_dap_session(  # before, but the door is a door
                first, str(Path(self._tabs.tabBar().tabData(0)).resolve()))

    def _on_dap_session_started(self) -> None:
        self.statusBar().showMessage(
            "DAP: \u0441\u0435\u0441\u0441\u0438\u044f \u0437\u0430\u043f\u0443\u0449\u0435\u043d\u0430")
        self._dap_hub.configurationDone()  # the app says: setup ended (the
        # hub skips it when the caps say false and defers it behind the
        # setup answers — the live-gdb rule)

    def _maybe_start_dap_session(self, editor, absolute_path: str) -> None:
        # The --dap door's auto-start leg (mirrored): a debug session needs
        # a REGISTERED document, so the session begins at the first tab,
        # not at the door. Storing breakpoints BEFORE startDebugging is the
        # hub's documented legal order — the ready() re-push speaks them
        # the moment the wire exists. The PAIR (lines 3 and 7, 1-based) is
        # the demo truth: a pull-back `breakpoint` event hits the first, an
        # unverified answer earns the second row the dap Warning.
        if self._dap_hub is None or self._dap_started:
            return
        self._dap_started = True  # ONE attempt per armed hub
        self._dap_hub.setBreakpoints(editor, [2, 6])
        program = self._dap_program or absolute_path
        self._dap_hub.startDebugging(self._dap_adapter, self._dap_adapter_args,
                                     {"program": program})

    # --- the S1-3 control doors (debugContinue/debugStep/debugStop mirrors) ---

    def debug_continue(self) -> bool:
        if self._dap_hub is None:
            self.statusBar().showMessage(
                "DAP: \u043f\u0440\u043e\u0434\u043e\u043b\u0436\u0435\u043d\u0438\u0435 \u043e\u0442\u043a\u043b\u043e\u043d\u0435\u043d\u043e: \u0430\u0434\u0430\u043f\u0442\u0435\u0440 \u043d\u0435 \u0432\u043e\u043e\u0440\u0443\u0436\u0451\u043d")
            return False
        if not self._dap_hub.continueDebugging():
            self.statusBar().showMessage(
                "DAP: \u043f\u0440\u043e\u0434\u043e\u043b\u0436\u0435\u043d\u0438\u0435 \u043e\u0442\u043a\u043b\u043e\u043d\u0435\u043d\u043e: \u043d\u0435\u0442 \u043f\u0430\u0443\u0437\u044b \u0432 \u0433\u043e\u0442\u043e\u0432\u043e\u0439 \u0441\u0435\u0441\u0441\u0438\u0438")
            return False
        return True  # the true face lands on debugContinued

    def debug_step(self) -> bool:
        if self._dap_hub is None:
            self.statusBar().showMessage(
                "DAP: \u0448\u0430\u0433 \u043e\u0442\u043a\u043b\u043e\u043d\u0451\u043d: \u0430\u0434\u0430\u043f\u0442\u0435\u0440 \u043d\u0435 \u0432\u043e\u043e\u0440\u0443\u0436\u0451\u043d")
            return False
        if not self._dap_hub.stepOver():
            self.statusBar().showMessage(
                "DAP: \u0448\u0430\u0433 \u043e\u0442\u043a\u043b\u043e\u043d\u0451\u043d: \u043d\u0435\u0442 \u043f\u0430\u0443\u0437\u044b \u0432 \u0433\u043e\u0442\u043e\u0432\u043e\u0439 \u0441\u0435\u0441\u0441\u0438\u0438")
            return False
        return True  # the true face lands on the NEXT debugStopped (reason step)

    def debug_stop(self) -> bool:
        if self._dap_hub is None or not self._dap_hub.isDebugging():
            self.statusBar().showMessage(
                "DAP: \u043e\u0441\u0442\u0430\u043d\u043e\u0432\u043a\u0430 \u043e\u0442\u043a\u043b\u043e\u043d\u0435\u043d\u0430: \u043d\u0435\u0442 \u0430\u043a\u0442\u0438\u0432\u043d\u043e\u0439 \u0441\u0435\u0441\u0441\u0438\u0438")
            return False
        # terminate FIRST where the caps allow (the terminate-before-
        # disconnect demand, pinned on dapfake and both live adapters); the
        # session ENDS either way, and sessionEnded is the real report —
        # so the false here would lie about a refusal that never happened.
        self._dap_hub.terminateDebugging()
        return True

    def queue_debug_ride(self, actions: list[str]) -> None:
        # The CLI face (mirrored): a door CALLED AT STARTUP always refuses
        # (no session yet), so the flags QUEUE presses into the session's
        # own event stream — the tour's exact walk over the hub's signals.
        self._debug_ride = list(actions)

    def _maybe_fire_debug_ride(self, event_name: str) -> None:
        if not self._debug_ride:
            return
        action = self._debug_ride[0]
        accepted = (event_name == "stopped"
                    if action in ("step", "continue")
                    else event_name in ("stopped", "continued"))  # "stop"
        if not accepted:
            return
        self._debug_ride.pop(0)
        # The press rides a 300 ms BEAT, not the signal itself (the S1-3
        # record: firing inside the emission flickers every status string
        # for one round trip — unreadable, unobservable). A session that
        # dies mid-beat meets an honest refusal when the timer lands.
        QTimer.singleShot(300, {
            "step": self.debug_step,
            "continue": self.debug_continue,
        }.get(action, self.debug_stop))

    # --- opening and tabs (openPath/addEditorTab/closeTabAt mirrors) ---------

    def open_path(self, path: str) -> bool:
        text, error = read_text_file(path)
        if error:
            # Non-modal on purpose: a status-bar failure keeps the app (and
            # the offscreen smoke run) free of blocking dialogs.
            self.statusBar().showMessage(
                "\u041d\u0435 \u0443\u0434\u0430\u043b\u043e\u0441\u044c \u043e\u0442\u043a\u0440\u044b\u0442\u044c \u00ab{}\u00bb: {}".format(path, error)
            )
            return False
        self._last_dir = str(Path(path).resolve().parent)
        self._add_editor_tab(path, text)
        return True

    def _choose_files(self) -> None:
        paths, _ = QFileDialog.getOpenFileNames(
            self, "\u041e\u0442\u043a\u0440\u044b\u0442\u044c \u0444\u0430\u0439\u043b", self._last_dir,
            "\u0412\u0441\u0435 \u0444\u0430\u0439\u043b\u044b (*)",
        )
        for path in paths:
            self.open_path(path)

    def _add_editor_tab(self, path: str, text: str) -> None:
        editor = CodeEditor()
        editor.setPlainText(text)
        apply_settings(editor, self._settings)  # the tab inherits the template

        index = self._tabs.addTab(editor, Path(path).name)
        self._tabs.tabBar().setTabData(index, path)  # QTabWidget has no tabData
        editor.cursorMoved.connect(self._update_status_label)
        editor.selectionChanged.connect(self._update_status_label)

        # G2's law, mirrored (the C++ addEditorTab): ONE session call owns
        # the whole open — workspace root at the FIRST opened file's
        # directory, the silent .qmn/lsp.json fold, the suffix->language
        # resolution inside openDocument, and the one-uri honesty on a
        # duplicate tab (its grammar is re-asserted by the app's own call).
        if not self._session.workspaceRoot():
            self._session.setWorkspaceRoot(str(Path(path).parent))
            self._session.loadConfig()  # no file: silent, the tables stand
        if not self._session.openDocument(editor, str(Path(path).resolve())):
            language = self._session.languageForSuffix(Path(path).suffix.lstrip("."))
            if language:
                editor.setLanguage(language)
        self._maybe_start_dap_session(editor, str(Path(path).resolve()))
        self._tabs.setCurrentIndex(index)

    # --- the --diff trio (openDiffPair mirror) ------------------------------

    def open_diff_pair(self, path_a: str, path_b: str) -> bool:
        """The S1-1 trio, door-for-door: read BOTH sides first (a failed
        read is the same non-modal status-bar message and NOTHING opens —
        no half-pair), open A and B as ordinary tabs, then a THIRD tab on
        B's REAL path (the uri map stays clean — no synthetic title-path)
        whose title reads like a diff and whose editor enters diff VIEW
        state through the STRING door (setDiffDocuments): the third tab is
        a plain editor in diff mode, NOT an attached second view (the
        pointer door is illegal here — every tab's document is attached)."""
        text_a, error_a = read_text_file(path_a)
        if error_a:
            self.statusBar().showMessage(
                "\u041d\u0435 \u0443\u0434\u0430\u043b\u043e\u0441\u044c \u043e\u0442\u043a\u0440\u044b\u0442\u044c \u00ab{}\u00bb: {}".format(path_a, error_a))
            return False
        text_b, error_b = read_text_file(path_b)
        if error_b:
            self.statusBar().showMessage(
                "\u041d\u0435 \u0443\u0434\u0430\u043b\u043e\u0441\u044c \u043e\u0442\u043a\u0440\u044b\u0442\u044c \u00ab{}\u00bb: {}".format(path_b, error_b))
            return False

        if not self.open_path(path_a) or not self.open_path(path_b):
            return False  # the reads just succeeded; keep the doors honest
        self._last_dir = str(Path(path_b).resolve().parent)
        self._add_editor_tab(path_b, text_b)
        self._tabs.setTabText(
            self._tabs.count() - 1,
            "{} \u21c4 {}".format(Path(path_b).name, Path(path_a).name))
        diff_tab = self._current_editor()
        language = self._session.languageForSuffix(Path(path_b).suffix.lstrip("."))
        diff_tab.setDiffDocuments(text_a, text_b, language)
        assert diff_tab.isDiffMode()
        self._tabs.setCurrentIndex(self._tabs.count() - 1)  # FOCUS ON THE DIFF TAB
        return True

    # --- the --grammar door (loadGrammarLibrary mirror) ----------------------

    def load_grammar_library(self, path: str, grammar_id: str = "",
                             language: str = "", symbol_name: str = "",
                             query_path: str = "") -> bool:
        """S1-2, mirrored: THREE failure faces (the LIBRARY face — address
        0; the QUERY face — a named .scm that won't read; the VALIDATION
        face — registerGrammar's scratch-parser check), each false + an
        exact status-bar message, each changing NOTHING. The id/symbol
        derivation mirrors the view loader's own (it trims "lib", maps non-
        alphanumerics to '_' and resolves tree_sitter_<base>), so the id
        always names the symbol the loader actually resolved."""
        address = CodeEditor.loadGrammar(path, symbol_name)
        if address == 0:
            self.statusBar().showMessage(
                "\u041d\u0435 \u0443\u0434\u0430\u043b\u043e\u0441\u044c \u0437\u0430\u0433\u0440\u0443\u0437\u0438\u0442\u044c \u0431\u0438\u0431\u043b\u0438\u043e\u0442\u0435\u043a\u0443 \u0433\u0440\u0430\u043c\u043c\u0430\u0442\u0438\u043a\u0438 \u00ab{}\u00bb".format(path))
            return False
        if grammar_id.strip():
            grammar = grammar_id.strip().lower()
        else:
            stem = Path(path).name
            for suffix in (".so", ".dylib", ".dll"):  # completeBaseName
                if stem.endswith(suffix):
                    stem = stem[: -len(suffix)]
                    break
            if stem.startswith("lib"):
                stem = stem[3:]
            grammar = re.sub(r"[^A-Za-z0-9]", "_", stem).lower()
        target = language.strip().lower() if language.strip() else grammar
        if not grammar or not target:
            # The library loaded but no id is derivable (a bare ".so"):
            # the caller must name one. Honest refusal, registry untouched.
            self.statusBar().showMessage(
                "\u0411\u0438\u0431\u043b\u0438\u043e\u0442\u0435\u043a\u0430 \u00ab{}\u00bb \u0437\u0430\u0433\u0440\u0443\u0436\u0435\u043d\u0430, \u043d\u043e id \u0433\u0440\u0430\u043c\u043c\u0430\u0442\u0438\u043a\u0438 \u043d\u0435 \u0437\u0430\u0434\u0430\u043d".format(path))
            return False

        query = ""  # EMPTY = parse-only, by the view's contract
        if query_path:
            query, error = read_text_file(query_path)
            if error:
                self.statusBar().showMessage(
                    "\u041d\u0435 \u0443\u0434\u0430\u043b\u043e\u0441\u044c \u043e\u0442\u043a\u0440\u044b\u0442\u044c \u00ab{}\u00bb: {}".format(query_path, error))
                return False

        # NO foldNodeNames through the door (the S1-2 record: a custom
        # grammar stays bracket-fold-only; the M13 indent fallback rides).
        if not CodeEditor.registerGrammar(grammar, address, query, []):
            self.statusBar().showMessage(
                "\u0411\u0438\u0431\u043b\u0438\u043e\u0442\u0435\u043a\u0430 \u00ab{}\u00bb \u043e\u0442\u043a\u043b\u043e\u043d\u0435\u043d\u0430: \u043d\u0435 \u043f\u043e\u0434\u0445\u043e\u0434\u044f\u0449\u0430\u044f \u0433\u0440\u0430\u043c\u043c\u0430\u0442\u0438\u043a\u0430".format(path))
            return False

        # The re-assert is a REPAINT NUDGE, not the rebind step: engines
        # reconcile against the registry generation on their next pass
        # (live-UPSERT). Tabs that TRIED an unknown id before this load
        # stay plain — the engine drops unknown ids at its own door.
        rebound = 0
        for i in range(self._tabs.count()):
            ed = self._tabs.widget(i)
            if isinstance(ed, CodeEditor) and ed.language() == target:
                ed.setLanguage(target)
                rebound += 1
        self.statusBar().showMessage(
            "\u0413\u0440\u0430\u043c\u043c\u0430\u0442\u0438\u043a\u0430 \u00ab{}\u00bb \u0437\u0430\u0433\u0440\u0443\u0436\u0435\u043d\u0430 (\u044f\u0437\u044b\u043a \u00ab{}\u00bb, \u0432\u043a\u043b\u0430\u0434\u043e\u043a: {})".format(grammar, target, rebound))
        return True

    def set_language_for_suffix(self, suffix: str, language_id: str) -> None:
        # The one forwarding door onto the session's table (G2). The
        # session normalizes dots/case; an EMPTY id removes the mapping.
        self._session.setLanguageOverride(suffix, language_id)

    def _choose_grammar_library(self) -> None:
        # S1-2 mouse route: ONE library, door DEFAULTS (stem id, derived
        # symbol, parse-only query). The full door is the CLI/test path.
        path, _ = QFileDialog.getOpenFileName(
            self, "\u0417\u0430\u0433\u0440\u0443\u0437\u0438\u0442\u044c \u0433\u0440\u0430\u043c\u043c\u0430\u0442\u0438\u043a\u0443", self._last_dir,
            "\u0411\u0438\u0431\u043b\u0438\u043e\u0442\u0435\u043a\u0438 \u0433\u0440\u0430\u043c\u043c\u0430\u0442\u0438\u043a (*.so *.dylib *.dll);;\u0412\u0441\u0435 \u0444\u0430\u0439\u043b\u044b (*)",
        )
        if path:
            self.load_grammar_library(path)
            self._last_dir = str(Path(path).resolve().parent)

    def _close_tab_at(self, index: int) -> None:
        page = self._tabs.widget(index)
        if page is None:
            return
        self._tabs.removeTab(index)  # does NOT delete: deleteLater does
        # The session drop + (hub attached) the orderly didClose while the
        # server is still alive — the mirror of the C++ closeTabAt.
        if isinstance(page, CodeEditor):
            self._session.closeDocument(page)
        page.deleteLater()
        self._on_tab_changed()


    def _current_editor(self):
        widget = self._tabs.currentWidget()
        return widget if isinstance(widget, CodeEditor) else None

    # --- titles and status (setCurrentTabTitle/updateStatusLabel mirrors) ---

    def _on_tab_changed(self, _index: int = -1) -> None:
        self._set_current_tab_title()
        self._update_status_label()

    def _set_current_tab_title(self) -> None:
        title = APP_TITLE
        index = self._tabs.currentIndex()
        if index >= 0:
            title = "{} \u2014 {}".format(self._tabs.tabText(index), APP_TITLE)
        self.setWindowTitle(title)

    def _update_status_label(self, _pos=None) -> None:
        editor = self._current_editor()
        if editor is None:
            self._status_label.clear()
            return
        # 1-based display (user-facing), mirroring qtmonaco's convention;
        # selectedLength() is O(log P) with no text copy, so per-keystroke
        # updates are cheap (the same reasoning as the C++ demo).
        position = editor.position()
        text = "\u0421\u0442\u0440. {}, \u043a\u043e\u043b. {}".format(position.line + 1, position.col + 1)
        if editor.hasSelection():
            text += " \u00b7 \u0432\u044b\u0434\u0435\u043b\u0435\u043d\u043e {}".format(editor.selectedLength())
        self._status_label.setText(text)

    # --- teardown (the C++ dtor path, mirrored) ------------------------------

    def closeEvent(self, event) -> None:
        # The C++ MainWindow dies hub-first through member order; Python has
        # no member order for these, so the window says it explicitly: the
        # DAP barrier WHILE the status bar is alive to report, the session
        # detached BEFORE the LSP hub dies (its registrations point at the
        # tab editors).
        if self._dap_hub is not None:
            self._dap_hub.stopDebugging()
            self._dap_hub = None
        if self._hub is not None:
            self._session.attachHub(None)
            self._hub = None
        super().closeEvent(event)

    # --- settings dialog (editSettings/applyEditorSettings mirrors) ----------

    def _edit_settings(self) -> None:
        # Seed from what the user is looking at; fall back to the stored
        # template when no editor is open.
        editor = self._current_editor()
        initial = settings_from(editor) if editor is not None else self._settings
        dialog = SettingsDialog(self, initial)
        # GATE 5 car U0: the live line beside the mode combo, seeded from the
        # FOCUSED editor's own count doors (the numbers are the view's; the
        # demo never counts hints any more than the IDE does — C-A5's law).
        if editor is not None:
            dialog.set_inlay_hints_face(
                "\u0432 \u0440\u0435\u0434\u0430\u043a\u0442\u043e\u0440\u0435: \u043f\u043e\u043a\u0430\u0437\u0430\u043d\u043e %d, \u0441\u043a\u0440\u044b\u0442\u043e %d"
                % (editor.paintedInlayHintCount(), editor.hiddenInlayHintCount())
            )
        if dialog.exec() == QDialog.DialogCode.Accepted:
            self._apply_template(dialog.settings())

    def _apply_template(self, settings: EditorSettings) -> None:
        self._settings = settings  # template for future tabs...
        for i in range(self._tabs.count()):
            widget = self._tabs.widget(i)
            if isinstance(widget, CodeEditor):
                apply_settings(widget, settings)  # ...and every open editor now
        self._update_status_label()


def main() -> int:
    parser = argparse.ArgumentParser(
        prog="qmn-pydemo",
        description="qtmonaco-native demo (Python): \u0432\u043a\u043b\u0430\u0434\u043a\u0438-\u0440\u0435\u0434\u0430\u043a\u0442\u043e\u0440\u044b "
        "+ \u0434\u0438\u0430\u043b\u043e\u0433 \u043d\u0430\u0441\u0442\u0440\u043e\u0435\u043a "
        "(\u0424\u0430\u0439\u043b->\u041e\u0442\u043a\u0440\u044b\u0442\u044c\u2026, "
        "\u041d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438->\u041f\u0430\u0440\u0430\u043c\u0435\u0442\u0440\u044b "
        "\u0440\u0435\u0434\u0430\u043a\u0442\u043e\u0440\u0430\u2026) "
        "--diff <original> <modified> opens a DIFF trio: both sides as plain "
        "tabs PLUS a focused third diff tab (F7 / Shift+F7 walk the hunks "
        "there). The trio rides its OWN pre-scan of the command line "
        "(shown in usage only via this text — the C++ face).",
    )
    parser.add_argument("files", nargs="*", help="text files to open as tabs")
    parser.add_argument(
        "--exit-after-ms", type=int, default=None, metavar="MS",
        help="quit automatically after the given delay (headless smoke runs)",
    )
    parser.add_argument(
        "--diff-hunks", nargs=2, metavar=("A", "B"), default=None,
        help="print the diff layer's hunks for two text files and exit "
             "(car I6 J3: the layer's doors WITHOUT a widget; exit 0 = the walk "
             "ran, a zero-hunk pair is the truth, exit 1 = a file was unreadable)",
    )
    # GATE 7 car M (M-1): the S1-2 --grammar family, mirrored. ONE value per
    # occurrence, companions ZIP by index (occurrence N of --grammar pairs
    # with occurrence N of each companion; a shorter companion list is the
    # door's default). --grammar-suffix is repeatable "<suffix>:<id>".
    parser.add_argument(
        "--grammar", action="append", default=[], metavar="FILE",
        help="load a grammar library (.so) and register it (repeatable); "
             "the id defaults to the library stem, the symbol to "
             "tree_sitter_<stem>; --grammar-id/-symbol/-lang/-query refine "
             "occurrence N",
    )
    parser.add_argument("--grammar-id", action="append", default=[], metavar="ID",
                        help="registry id for the N-th --grammar")
    parser.add_argument("--grammar-symbol", action="append", default=[], metavar="SYMBOL",
                        help="exported symbol for the N-th --grammar "
                             "(default: tree_sitter_<stem>)")
    parser.add_argument("--grammar-lang", action="append", default=[], metavar="ID",
                        help="which tabs to re-assert after the N-th load "
                             "(default: the id)")
    parser.add_argument("--grammar-query", action="append", default=[], metavar="SCM",
                        help=".scm highlights source for the N-th --grammar "
                             "(default: parse-only)")
    parser.add_argument("--grammar-suffix", action="append", default=[], metavar="SFX:ID",
                        help="bind a file suffix to a loaded grammar id for "
                             "FUTURE tabs (repeatable, '<suffix>:<id>'; the "
                             "session's table, G2)")
    # GATE 7 car M (M-2): the S1 --lsp / --dap doors and the S1-3 ride
    # flags, mirrored door-for-door.
    parser.add_argument("--lsp", action="store_true",
                        help="arm the LSP hub (built-in clangd spec + the "
                             ".qmn/lsp.json fold at the workspace root)")
    parser.add_argument("--dap", default="", metavar="PROGRAM",
                        help="arm the DAP hub with this adapter program "
                             "(repeatable --dap-arg follows as the adapter's "
                             "arguments; the session begins with the first tab)")
    parser.add_argument("--dap-arg", action="append", default=[], metavar="ARG",
                        help="argument for the --dap adapter program (repeatable)")
    parser.add_argument("--dap-program", default="", metavar="PROGRAM",
                        help="launch program for the DAP session (default: "
                             "the first opened file)")
    parser.add_argument("--debug-step", action="store_true",
                        help="queue one Step press on the next pause "
                             "(needs --dap; S1-3)")
    parser.add_argument("--debug-continue", action="store_true",
                        help="queue one Continue press on the next pause "
                             "(needs --dap; S1-3)")
    parser.add_argument("--debug-stop", action="store_true",
                        help="queue one Stop press after the pause before it "
                             "(needs --dap; S1-3)")
    # GATE 7 car M (M-3): the S1-4 tour flag + its optional tail, mirrored
    # including the SHARED face: the positional files are BOTH the tabs to
    # open AND the tour tail (`--tour [fixture-dir [dapfake [bogus]]]`),
    # exactly as the C++ CLI reads them.
    parser.add_argument("--tour", action="store_true",
                        help="run the scripted pin table over the frozen "
                             "corpus and exit with its result (the LIVE "
                             "ritual, NEVER a ctest entry; the QMN_TOUR_* "
                             "env names win over the tail)")

    # THE --DIFF PRE-SCAN, mirrored from S1-1 verbatim (the Qt parser face
    # the C++ demo records: a value option never collects two tokens, so
    # the trio rides as its OWN scan and the parser never sees the three
    # tokens). The same refusal wording and exit 1, and the same
    # exactly-two-non-flag rule.
    raw = sys.argv[1:]
    diff_pair: list[str] = []
    if "--diff" in raw:
        at = raw.index("--diff")
        if at + 2 >= len(raw) or raw[at + 1].startswith("-") or raw[at + 2].startswith("-"):
            print("qmn-pydemo: --diff needs EXACTLY two files "
                  "(original modified) \u2014 run --help", file=sys.stderr)
            return 1
        diff_pair = [raw[at + 1], raw[at + 2]]
        raw = raw[:at] + raw[at + 3:]
    args = parser.parse_args(raw)

    # THE HEADLESS DOOR FIRST, before any QApplication: this face touches no widget
    # by design — that is the whole consumer-ask the crossing exists for — and it
    # doubles as the wheel's live proof that the eight diff types import, LINK and
    # ANSWER from Python. Running it before the GUI also keeps a refusal cheap.
    if args.diff_hunks is not None:
        return walk_hunks(args.diff_hunks[0], args.diff_hunks[1])

    app = QApplication(sys.argv)
    QApplication.setApplicationName("qmn-pydemo")
    try:
        QApplication.setApplicationVersion(version("qmn-native"))
    except PackageNotFoundError:  # e.g. run from a source tree without the wheel
        QApplication.setApplicationVersion("unknown")

    window = MainWindow()
    # The doors ride BEFORE the tabs (the C++ order): openPath wires the
    # claim and the DAP auto-start through the session.
    if args.lsp:
        window.set_lsp_enabled(True)
    if args.dap:
        window.set_dap_adapter(args.dap, args.dap_arg, args.dap_program)
    debug_ride: list[str] = []
    if args.debug_step:
        debug_ride.append("step")
    if args.debug_continue:
        debug_ride.append("continue")
    if args.debug_stop:
        debug_ride.append("stop")
    if debug_ride:
        # LOUD on flags without --dap: they could only ever refuse (the
        # S1-1/S1-2 loud face — a door asked to do something that never
        # happens must not ride on silently).
        if not window.dap_enabled():
            print("qmn-pydemo: --debug-step/-continue/-stop need "
                  "--dap <adapter-program> \u2014 no adapter armed", file=sys.stderr)
            return 1
        window.queue_debug_ride(debug_ride)
    for path in args.files:
        window.open_path(path)  # CLI failures land in the status bar, like menu opens
    if diff_pair:
        window.open_diff_pair(diff_pair[0], diff_pair[1])

    # The grammar loads ride AFTER the tabs (the C++ order): a load UPSERTs
    # the registry and the open tabs speaking the target language re-assert
    # live. LOUD + exit 1 on a failed load — a demo that was told to load a
    # grammar and didn't must never ride on silently (the S1-1 face).
    def companion_at(values: list[str], index: int) -> str:
        return values[index] if index < len(values) else ""

    for index, path in enumerate(args.grammar):
        if not window.load_grammar_library(
                path,
                companion_at(args.grammar_id, index),
                companion_at(args.grammar_lang, index),
                companion_at(args.grammar_symbol, index),
                companion_at(args.grammar_query, index)):
            print("qmn-pydemo: --grammar failed on \u2018{}\u2019 "
                  "\u2014 see the status-bar message".format(path), file=sys.stderr)
            return 1
    for pair in args.grammar_suffix:
        sep = pair.find(":")
        if sep <= 0 or sep == len(pair) - 1:
            print("qmn-pydemo: --grammar-suffix wants '<suffix>:<id>', "
                  "got \u2018{}\u2019".format(pair), file=sys.stderr)
            return 1
        window.set_language_for_suffix(pair[:sep], pair[sep + 1:])

    window.show()

    # GATE 7 car M (M-3): the tour runs OVER the tabs the CLI just opened
    # (one window, the app itself) and its result IS the process exit —
    # the LIVE ritual's face (never a ctest entry; the C++ sibling pins
    # the TABLE in tst_demo). Fixtures: the QMN_TOUR_* env names win, the
    # --tour positional tail rides, the last fallback is the build tree
    # next to the repo (pydemo lives at <repo>/pydemo, the fixtures at
    # <repo>/build/tests — the executable-relative face of the C++ CLI).
    if args.tour:
        import tour as showcase_tour

        if len(args.files) > 3:
            print("qmn-pydemo: --tour takes AT MOST three tail paths "
                  "(fixture-dir [dapfake [bogus-grammar]]) — run --help",
                  file=sys.stderr)
            return 1
        build_tests = Path(__file__).resolve().parent.parent / "build" / "tests"

        def env_or_path(name: str, candidates: list[str]) -> str:
            value = os.environ.get(name, "")
            if value:
                return value
            for candidate in candidates:
                if Path(candidate).exists():
                    return str(candidate)
            return ""

        tail = [str(Path(p).resolve()) if Path(p).is_absolute() else p
                for p in args.files[:3]]
        config = {
            "py_grammar_lib": env_or_path(
                "QMN_TOUR_PYGRAMMAR", [str(build_tests / "libqmn_pygrammar.so")]),
            "py_query_scm": env_or_path(
                "QMN_TOUR_PYQUERY",
                [str(Path(__file__).resolve().parent.parent
                     / "third_party/tree-sitter/grammars/python/queries/highlights.scm")]),
            "fake_grammar_lib": (tail[2] if len(tail) >= 3 else env_or_path(
                "QMN_TOUR_FAKEGRAMMAR", [str(build_tests / "libbogus.so")])),
            "dapfake_path": (tail[1] if len(tail) >= 2 else env_or_path(
                "QMN_TOUR_DAPFAKE", [str(build_tests / "dapfake")])),
        }
        # The live-DAP scoping (the owner's 2026-11-26 record, mirrored):
        # an explicitly NAMED adapter path rides as-is and a MISSING named
        # path fails LOUD; otherwise PATH discovery, with the NO_LIVE_DAP
        # kill switch printing those legs as skips.
        named_lldb = os.environ.get("QMN_TOUR_LLDBDAP", "")
        named_gdb = os.environ.get("QMN_TOUR_GDB", "")
        no_live = os.environ.get("QMN_TOUR_NO_LIVE_DAP", "") == "1"
        config["lldb_dap_path"] = ""
        config["gdb_path"] = ""
        if named_lldb:
            if not Path(named_lldb).exists():
                print("qmn-pydemo: QMN_TOUR_LLDBDAP names a program "
                      "that does not exist: {}".format(named_lldb), file=sys.stderr)
                return 1
            config["lldb_dap_path"] = named_lldb
        if named_gdb:
            if not Path(named_gdb).exists():
                print("qmn-pydemo: QMN_TOUR_GDB names a program "
                      "that does not exist: {}".format(named_gdb), file=sys.stderr)
                return 1
            config["gdb_path"] = named_gdb
        if not named_lldb and not no_live:
            config["lldb_dap_path"] = shutil.which("lldb-dap") or ""
        if not named_gdb and not no_live:
            config["gdb_path"] = shutil.which("gdb") or ""
        if no_live:
            config["live_dap_skip_reason"] = (
                "%1: scoped off by the operator (QMN_TOUR_NO_LIVE_DAP=1) "
                "— the binary may well be installed, the leg just did not run")
        else:
            config["live_dap_skip_reason"] = "%1 not found on PATH"
        # The clangd leg rides when clangd is on PATH (the ctest face
        # never resolves it — the --lsp no-guarantee law in force).
        config["clangd_enabled"] = bool(not no_live and shutil.which("clangd"))

        # The corpus home: the tail's fixture dir, QMN_TOUR_OUT, or a
        # temporary dir that dies with the process.
        temp_dir = None
        corpus_dir = tail[0] if tail else os.environ.get("QMN_TOUR_OUT", "")
        corpus_temporary = False
        if not corpus_dir:
            temp_dir = tempfile.TemporaryDirectory(prefix="qmn-pydemo-tour-")
            corpus_dir = temp_dir.name
            corpus_temporary = True
        config["corpus_dir"] = str(Path(corpus_dir).resolve())

        green = showcase_tour.run_tour(window, config)
        if corpus_temporary:
            print("qmn-pydemo: the tour's corpus lived in a temporary "
                  "directory (QMN_TOUR_OUT=<dir> keeps it, --tour <dir> "
                  "names one)", file=sys.stderr)
        else:
            print("qmn-pydemo: the tour's corpus is at {}".format(config["corpus_dir"]),
                  file=sys.stderr)
        temp_dir.cleanup() if temp_dir else None
        return 0 if green else 1

    if args.exit_after_ms is not None:
        QTimer.singleShot(args.exit_after_ms, app.quit)
    return app.exec()


if __name__ == "__main__":
    sys.exit(main())
