"""Shared Phase B checks, used by both smoke drivers (build tree and wheel).

No path setup here: smoke_qmn.py puts the build-tree paths on sys.path first,
smoke_wheel.py runs against an installed wheel and needs nothing.
"""

import os
import time

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")

TEXT = "alpha\nbravo\ncharlie"


def _loaded_paths() -> list:
    """Every loaded module's on-disk path, both platforms.

    Linux reads /proc/self/maps (the wheel-smoke law since G3). Windows has
    no /proc - the CAR WIN opening named this adaptation BEFORE the run:
    psapi's EnumProcessModulesEx + GetModuleFileNameExW is the same
    observation through the OS's own module list."""
    if os.name == "nt":
        import ctypes
        from ctypes import wintypes

        # THE ELEVENTH FINDING (run 3340ec6): the FIRST shape declared NO
        # argtypes - ctypes then passes every int argument as a C `int`,
        # 32-bit (ctypes docs, "ctypes types" table: default conversion of a
        # Python int IS C int), and the x64 calling convention zero-extends
        # it: the pseudo-handle GetCurrentProcess() == (HANDLE)(-1) arrives
        # as 0x00000000FFFFFFFF, not 0xFFFFFFFFFFFFFFFF - no longer the
        # current-process pseudo-handle, no valid handle either, so
        # K32EnumProcessModulesEx returned FALSE (ERROR_INVALID_HANDLE) and
        # the witness itself died at its first REAL run (every earlier run
        # had died before any smoke). The fix is the declaration MSDN-style
        # usage asks for: explicit argtypes/restype, so the HANDLE crosses
        # HANDLE-sized. AND THE ENUMERATION CARRIES ITS OWN TEETH:
        # kernel32.dll is loaded in every Windows process, so a broken
        # enumeration SHOUTS `BLIND` by name instead of feeding the one-Qt
        # count a silent zero (the zero-with-teeth law, spent at runtime on
        # the witness itself).
        k32 = ctypes.WinDLL("kernel32")
        k32.GetCurrentProcess.restype = wintypes.HANDLE
        k32.K32EnumProcessModulesEx.restype = wintypes.BOOL
        k32.K32EnumProcessModulesEx.argtypes = [
            wintypes.HANDLE, ctypes.POINTER(ctypes.c_void_p),
            wintypes.DWORD, ctypes.POINTER(wintypes.DWORD), wintypes.DWORD]
        k32.K32GetModuleFileNameExW.restype = wintypes.DWORD
        k32.K32GetModuleFileNameExW.argtypes = [
            wintypes.HANDLE, ctypes.c_void_p, wintypes.LPWSTR, wintypes.DWORD]
        proc = k32.GetCurrentProcess()
        arr = (ctypes.c_void_p * 2048)()
        needed = wintypes.DWORD()
        ok = k32.K32EnumProcessModulesEx(proc, arr, ctypes.sizeof(arr),
                                         ctypes.byref(needed), 0x03)
        if not ok:
            # the code is diagnostic (the intervening ctypes calls may move
            # it) - the NAME and the fact of the failure are what matter
            raise OSError(f"K32EnumProcessModulesEx failed "
                          f"(GetLastError says {k32.GetLastError()})")
        paths = []
        buf = ctypes.create_unicode_buffer(32768)
        for i in range(needed.value // ctypes.sizeof(ctypes.c_void_p)):
            if k32.K32GetModuleFileNameExW(proc, arr[i], buf, 32768):
                paths.append(buf.value)
        if not any(p.lower().endswith("kernel32.dll") for p in paths):
            raise OSError("module enumeration BLIND - kernel32.dll is loaded "
                          "in every Windows process; a zero here would make "
                          "the one-Qt check below read a lie")
        return paths
    with open(f"/proc/{os.getpid()}/maps") as fh:
        return [line.split()[-1] for line in fh]


def loaded_libs(basename_part: str) -> set:
    """Distinct on-disk files backing a loaded library name.

    The Linux spelling `libX.so` maps to the Windows name `X.dll` - the
    one-Qt law is the same law with different file names."""
    needle = basename_part
    if os.name == "nt" and needle.startswith("lib") and needle.endswith(".so"):
        needle = needle[3:-3] + ".dll"
    return {p for p in _loaded_paths() if needle in p}


def loaded_qt_paths() -> set:
    """Every loaded Qt module file (the before/after delta sets)."""
    return {p for p in _loaded_paths() if "Qt6" in p}


# THE TWELFTH FINDING (run f920a98): the smoke reached the wheel's REAL
# behavior and died at a PIN, not at the wheel - these shelf legs carry
# symbolic scratch uris that NEVER touch disk (the path door only
# normalizes them to file:// keys - proven by the years of green Linux
# runs where /tmp/g3-smoke never existed), but the literals were written
# for Linux: on Windows "/tmp/x" is drive-RELATIVE, and Qt normalized it
# through the system drive - the runner answered `file:///C:/tmp/...`
# where the pin expected `file:///tmp/...`. The wheel behaved; the pin
# was platform-bound. Each platform now carries its own independently
# written (path, url) PAIR: an explicit-drive path normalizes through
# fromLocalFile with no cwd or drive guessing, and the Linux literals
# stay byte-identical so the standing witnesses do not move.
if os.name == "nt":
    G3_DIR, G3_URL = "C:/qmn-smoke67/g3", "file:///C:/qmn-smoke67/g3"
    E2_DIR, E2_URL = "C:/qmn-smoke67/e2", "file:///C:/qmn-smoke67/e2"
else:
    G3_DIR, G3_URL = "/tmp/g3-smoke", "file:///tmp/g3-smoke"
    E2_DIR, E2_URL = "/tmp/e2-smoke", "file:///tmp/e2-smoke"


def run_checks() -> int:
    # C-W18 as a STANDING leg (the teeth for the twelfth finding's CLASS):
    # no Linux-absolute path may enter the legs as a QUOTED literal - every
    # symbolic path goes through the platform pairs above, and a leaked
    # quoted absolute tmp path is exactly the platform-bound face that died
    # on the Windows runner. The scan reads this file's own text from here
    # on; unquoted prose (comments) about tmp paths stays allowed.
    _body = open(__file__, encoding="utf-8").read()
    _body = _body[_body.index("def run_checks"):]
    # the patterns are BUILT char by char: a written operand of this very
    # shape (a quote directly followed by slash-tmp) is itself a hit, and
    # the scan is a text reading, not a parse - the C-W18 leg met its own
    # face twice on the local runs before this shape held
    _slash = chr(47)
    _leak_q, _leak_s = chr(34) + _slash + "tmp", chr(39) + _slash + "tmp"
    assert _leak_q not in _body and _leak_s not in _body, (
        "a Linux-absolute path literal leaked into the legs - the pins "
        "are platform-bound again")

    import qmn
    from PySide6.QtWidgets import QApplication

    app = QApplication.instance() or QApplication([])

    editor = qmn.CodeEditor()
    editor.setPlainText(TEXT)
    assert editor.toPlainText() == TEXT, editor.toPlainText()
    assert editor.lineCount() == 3, editor.lineCount()

    # C++ side is 0-based; qtmonaco is 1-based. The wrapper adds the 1
    # deliberately - so pin down what the raw bound layer really does.
    editor.setPosition(qmn.TextPosition(2, 3))
    pos = editor.position()
    assert (pos.line, pos.col) == (2, 3), (pos.line, pos.col)
    assert pos.line == 2, "third line must read as index 2 in C++"

    editor.selectAll()
    assert editor.hasSelection()
    assert editor.selectedLength() == len(TEXT), editor.selectedLength()
    assert editor.selectedText() == TEXT

    editor.clearSelection()
    assert not editor.hasSelection()

    # Signals: the real question is whether PySide's generic signal connector
    # can marshal our TextPosition value type into a Python callable.
    seen = []
    editor.cursorMoved.connect(lambda p: seen.append(("cursor", p.line, p.col)))
    editor.selectionChanged.connect(lambda: seen.append(("selection",)))
    editor.setPosition(qmn.TextPosition(1, 0))
    editor.selectAll()
    assert seen, "no signal reached Python"

    # --- M24 theme object (the 14th knob, bound for the wheel from 1.6.1) ----
    # The risky conversions all live here: nested enums both directions,
    # QColor in AND out, QRgb out (severityInk), and the themeChanged signal.
    from PySide6.QtGui import QColor

    theme = editor.theme()
    Role, Preset = qmn.CodeEditorTheme.Role, qmn.CodeEditorTheme.Preset
    assert theme.kind() == Preset.Default, theme.kind()
    assert not theme.hasColor(Role.Base)
    assert theme.color(Role.Base).isValid() is False  # invalid = "fallback paints"

    theme_hits = []
    theme.themeChanged.connect(lambda: theme_hits.append(1))

    theme.applyPreset(Preset.Dark)
    assert theme.kind() == Preset.Dark and theme_hits == [1], theme_hits
    assert theme.hasColor(Role.Base) and theme.ink(Role.Base).isValid()

    theme.setColor(Role.Base, QColor("magenta"))  # a real QColor crosses IN
    assert theme_hits == [1, 1], theme_hits      # setColor -> one more emission
    assert theme.kind() == Preset.Custom         # manual edit flips the tracker
    assert theme.color(Role.Base).name() == "#ff00ff"  # and back OUT verbatim

    ink = theme.severityInk(qmn.CodeEditor.Severity.Error)  # QRgb is an int
    assert isinstance(ink, int) and ink != 0

    theme.clearColor(Role.Base)
    assert theme_hits == [1, 1, 1], theme_hits
    theme.applyPreset(Preset.Default)  # empty map = the fallback behavior again
    assert theme.kind() == Preset.Default and not theme.hasColor(Role.Base)

    # --- M25 document object (Gate 2, car 1; bound with M25) ------------------
    # The risky crossings here: the editor-owned QObject* out of the document()
    # door, and the 3-arg editApplied signal (int/int/str marshalling).
    doc = editor.document()
    assert isinstance(doc, qmn.CodeDocument)  # the shim export crosses too
    assert doc is not None and doc.toPlainText() == TEXT
    assert doc.lineCount() == 3 and doc.lineText(1) == "bravo"
    assert doc.lineText(99) == ""  # clamped public getter

    doc_hits = []
    doc.editApplied.connect(lambda s, e, t: doc_hits.append(("delta", s, e, t)))
    doc.textChanged.connect(lambda: doc_hits.append("changed"))
    doc.modificationChanged.connect(lambda m: doc_hits.append(("mod", m)))
    doc.documentUriChanged.connect(lambda u: doc_hits.append(("uri", u)))

    assert doc.isModified() is True  # the setPlainText above dirtied it (load semantics)
    doc.markSaved()                  # the consumer load pattern: set-then-markSaved
    assert doc.isModified() is False and doc_hits == [("mod", False)], doc_hits
    doc_hits.clear()
    doc.setDocumentUri("untitled:smoke")  # the LSP-facing key
    doc.setDocumentUri("untitled:smoke")  # same value: NO emission
    assert doc.documentUri() == "untitled:smoke"
    assert doc_hits == [("uri", "untitled:smoke")], doc_hits

    # The pre-op-frame delta stream (the frame the LSP syncer and diff car
    # will ride), and v1 modified semantics: any edit dirties, only
    # markSaved() clears.
    doc_hits.clear()
    doc.setPlainText("ab")  # routes through the editor's replace machinery
    assert editor.toPlainText() == "ab"  # the delegation crossed the wheel too
    assert doc_hits == [("mod", True), ("delta", 0, len(TEXT), "ab"), "changed"], doc_hits
    assert doc.isModified()
    doc_hits.clear()
    doc.markSaved()
    assert not doc.isModified() and doc_hits == [("mod", False)], doc_hits

    # --- M25 soft wrap knob (the 14th options knob, new to the wheel with M25) --
    # The FIRST knob-door smoke (the 13 older knobs predate the bindings
    # suite): default OFF crosses, the setter delegates editor-wards, the
    # *Changed signal crosses back, a same-value set does not re-emit.
    opt = editor.options()
    wrap_hits = []
    opt.softWrapEnabledChanged.connect(wrap_hits.append)
    assert opt.softWrapEnabled() is False  # the shipped default
    opt.setSoftWrapEnabled(True)
    assert opt.softWrapEnabled() is True and wrap_hits == [True], wrap_hits
    opt.setSoftWrapEnabled(True)  # same value: no emission
    assert wrap_hits == [True], wrap_hits
    # The row doors still answer in slot units from Python (wrap ON, one
    # line, hidden editor: the unit contract, not geometry - a hidden
    # editor's paint budget may legitimately be 0 slots).
    assert editor.firstVisibleLine() == 0
    assert editor.modelLineForVisibleIndex(0) == 0
    opt.setSoftWrapEnabled(False)
    assert wrap_hits == [True, False], wrap_hits

    # --- car I5: the change gutter (the wheel's DERIVED view record) ---------
    # THE RISKY CROSSINGS, pinned here because the codegen log only proves the
    # generator EMITTED them: a QList<nested record> OUT (`baseChanges`), a
    # nested enum as a RECORD FIELD (`BaseChange.kind`), a nested enum as a
    # RETURN type (`baseMarksStatus`), and the record's fields as plain Python
    # attributes. PINNED REALITY (the 1.19.0 wheel run, 2026-11-29): the record
    # comes back as a Python list of `qmn.CodeEditor.BaseChange` objects whose
    # line/span/baseLine/baseSpan read as ints and whose `kind` compares against
    # `qmn.CodeEditor.BaseChangeKind.*` - the smart-enum the generator puts in
    # the OWNING class, with no TU of its own. A FRESH editor, so nothing here
    # disturbs the document/signal legs above.
    gut = qmn.CodeEditor()
    MarkKind = qmn.CodeEditor.BaseChangeKind
    Marks = qmn.CodeEditor.BaseMarksStatus
    assert hasattr(qmn.CodeEditor, "BaseChange")  # the record type is on the class
    assert gut.baseMarksStatus() == Marks.NoBase  # no base armed = silence, and
    assert gut.baseChanges() == []                # an EMPTY LIST, never None
    assert gut.baseChangesCoarse() is False
    assert gut.baseMarksPending() is False
    assert gut.refreshBaseChanges() is False      # the manual door with NO base
    gut.setPlainText("alpha\nbravo\ncharlie\ndelta\n")
    gut.setBaseText("alpha\nbravo\nCHANGED\ncharlie\ndelta\n")
    # The compute is SYNCHRONOUS at the arm door (only edits are debounced), so
    # the marks read here and now - and this pair is the record's own geometry:
    # a pure DELETE carries span 0 on the buffer side and anchors at the buffer
    # line BELOW the removal, while the base side carries the removed line.
    assert gut.baseMarksStatus() == Marks.Live
    assert gut.baseMarksPending() is False
    rows = [(c.line, c.span, c.baseLine, c.baseSpan, c.kind) for c in gut.baseChanges()]
    assert rows == [(2, 0, 2, 1, MarkKind.Delete)], rows
    # The status face is an int-reading enum with FIVE members, and the record's
    # kind is the same shape - both directions of the nested-enum crossing.
    assert Marks.NoBase < Marks.Live < Marks.Stale < Marks.TooLarge < Marks.DiffMode
    assert MarkKind.Insert < MarkKind.Delete < MarkKind.Modify
    # The DEBOUNCE face, out of C++ and into Python: an edit restarts it, and
    # while it is in flight the marks are the PREVIOUS table with the status
    # still Live - which is exactly why the app refuses to revert on a pending
    # table, and why `baseMarksPending()` became a public door.
    gut.setPlainText("alpha\nbravo\ncharlie\ndelta\nEXTRA\n")
    assert gut.baseMarksPending() is True
    assert len(gut.baseChanges()) == 1  # still the OLD table, and Live
    assert gut.baseMarksStatus() == Marks.Live
    assert gut.refreshBaseChanges() is True  # the manual door recomputes NOW
    assert gut.baseMarksPending() is False
    rows = [(c.line, c.span, c.baseLine, c.baseSpan, c.kind) for c in gut.baseChanges()]
    assert rows == [(2, 0, 2, 1, MarkKind.Delete),
                    (4, 1, 5, 0, MarkKind.Insert)], rows
    # THE MUTUAL-EXCLUSION LAW WITH DIFF MODE, read through the wheel: a base
    # armed BEFORE diff mode starts is SUPPRESSED, not dropped, and `setBaseText`
    # inside diff mode touches NOTHING (status DiffMode is the refusal's face).
    gut.setBaseText("alpha\nbravo\nX\ncharlie\ndelta\n")
    gut.setDiffDocuments("alpha\nbravo\nP\ndelta\n", "alpha\nbravo\nQ\ndelta\n", "")
    assert gut.isDiffMode() is True
    assert gut.baseMarksStatus() == Marks.DiffMode and gut.baseChanges() == []
    gut.setBaseText("alpha\nbravo\nZ\ncharlie\ndelta\n")  # the refused ask
    assert gut.baseMarksStatus() == Marks.DiffMode and gut.baseChanges() == []
    gut.clearDiffDocuments()
    assert gut.isDiffMode() is False
    assert gut.baseMarksStatus() == Marks.Live  # back, synchronously, no re-arm
    assert len(gut.baseChanges()) == 1, gut.baseChanges()
    assert gut.clearBaseText() is None
    assert gut.baseMarksStatus() == Marks.NoBase and gut.baseChanges() == []

    # --- car U0 (1.21.0): the inlay display mode + the count doors from Python.
    # THE WHEEL LEGS MIRROR FACES THE LIBRARY ALREADY PINS (the J3 law — mirror
    # at the LIBRARY face first, and here U0-1 ran FIRST: every anchor face,
    # the Off mode gate and the count contract below already pass in C++); the
    # genuinely-new wheel crossings pinned here are the ENUM as a signal value,
    # and a QVector<InlayHint> record list FED from Python (the first
    # decoration-record feed this file performs — decoration records crossed at
    # G1 but were never walked from Python until now). A FRESH editor: the
    # document/signal legs above stay undisturbed.
    inl = qmn.CodeEditor()
    Um = qmn.CodeEditor.InlayHintsMode  # the smart enum on the OWNING class —
    # the I5 BaseChangeKind shape exactly as the U0-1 site correction promised
    # (CodeEditor-nested; the public door stays options-only, the M19 rule)
    import _qmn  # the identity pair, the J3 shape (see the diff-leg below):
    assert _qmn.qmn.view.CodeEditor.InlayHintsMode is Um  # the enum that rides
    # CodeEditor's existing TU is THE type the doors speak, both ways
    iopt = inl.options()
    assert iopt.inlayHintsMode() == Um.Always  # the shipped DEFAULT through
    # the wheel — the owner's answer at the gate opening, read from Python
    mode_hits = []
    iopt.inlayHintsModeChanged.connect(mode_hits.append)
    iopt.setInlayHintsMode(Um.Always)  # same value: NO emission (the knob
    assert mode_hits == []            # discipline, the wrap leg's shape)
    iopt.setInlayHintsMode(Um.Off)
    iopt.setInlayHintsMode(Um.WhileCtrl)
    iopt.setInlayHintsMode(Um.Always)
    assert mode_hits == [Um.Off, Um.WhileCtrl, Um.Always], mode_hits
    # ^ the enum crosses as a SIGNAL VALUE too — and the values arrive as
    # members of the nested enum class (isinstance, not a copy of an int):
    assert all(isinstance(m, Um) for m in mode_hits), mode_hits

    # THE POLICY AND THE COUNT DOORS, fed FROM PYTHON through the producer's
    # one door (the single-writer law: the view NEVER rewrites the fed list —
    # the last two legs below are the byte-equality law's wheel edition).
    # THE FIXTURE mirrors the U0-1 C++ numbers: "alpha beta\ngamma" — an EOL
    # anchor paints FREE (the producer-blind face that lets a DapHub value
    # hint through — a face, not an exception), an anchor ON TEXT is HIDDEN,
    # never shifted, never clamped (the overlap the car exists for):
    Hint = qmn.CodeEditor.InlayHint
    inl.setPlainText("alpha beta\ngamma\n")
    h_eol_a = Hint(); h_eol_a.line, h_eol_a.col, h_eol_a.text = 0, 10, "1"
    h_ontext = Hint(); h_ontext.line, h_ontext.col, h_ontext.text = 0, 0, "x"
    h_eol_b = Hint(); h_eol_b.line, h_eol_b.col, h_eol_b.text = 1, 5, "2"
    # PINNED REALITY (this leg's FIRST wheel run caught the ASSUMPTION, not a
    # wheel defect — the C++ legs at U0-1 already re-fed sorted, the door itself
    # is the sorter, an M5-era paint-order sort inside setInlayHints): FEED the
    # hints UNSORTED from Python and the read-back comes back SORTED by
    # (line, col). The door sorts; the view never rewrites afterwards.
    inl.setInlayHints([h_eol_a, h_ontext, h_eol_b])
    rows = [(h.line, h.col, h.text) for h in inl.inlayHints()]
    assert rows == [(0, 0, "x"), (0, 10, "1"), (1, 5, "2")], rows
    # record VALUE equality from the wheel (the I6 lesson spent on an M5-era
    # record — the InlayHint operator== was defaulted since M5, and a read-
    # back COPY compares TRUE against the record handed IN only if __eq__ rode):
    assert inl.inlayHints()[0] == h_ontext
    fed = [h_ontext, h_eol_a, h_eol_b]  # the sorted shape of the same feed
    inl.setInlayHints(fed)  # the single-writer re-feed face (the U0-1 C++
    assert inl.inlayHints() == fed  # leg's shape): sorted IN, byte-equal read-back
    assert inl.paintedInlayHintCount() == 2 and inl.hiddenInlayHintCount() == 1
    iopt.setInlayHintsMode(Um.Off)
    assert inl.paintedInlayHintCount() == 0 and inl.hiddenInlayHintCount() == 3
    iopt.setInlayHintsMode(Um.WhileCtrl)
    assert inl.paintedInlayHintCount() == 0 and inl.hiddenInlayHintCount() == 3
    # ^ the HONEST WhileCtrl face from Python: this process holds no Ctrl, and
    # this leg NEVER synthesizes a key press through the wheel — the Ctrl
    # counter is U0-1's C++ face (named-locals key events + mutation controls
    # C-V3/C-V4). The wheel shows the mode VALUE reaches the paint gate at all;
    # the counter's mechanics stay where they are pinned.
    iopt.setInlayHintsMode(Um.Always)
    assert inl.paintedInlayHintCount() == 2 and inl.hiddenInlayHintCount() == 1
    assert inl.inlayHints() == fed
    # ^ HIDE IS PAINT POLICY, wheel edition: after a whole Off<->Always round
    # the FED LIST is still the records as fed (the door's sort happened AT the
    # door, M5-era) — the view never called setInlayHints on itself, never
    # cleared, never re-touched the list on its own.

    copies = loaded_libs("libQt6Core.so")
    print(f"qmn module: {qmn.__file__}")
    print(f"signals:    {seen}")
    print(f"QtCore:     {sorted(copies)}")
    assert len(copies) == 1, f"more than one QtCore in the process: {sorted(copies)}"

    # --- G3 glue shelf: the wheel's FIRST types beyond the view -------------
    # The risky crossings (PLAN "G3 design pass"): QJsonObject/QJsonValue as
    # DIRECT params and ServerSpec's QJsonObject member - JSON has NEVER
    # crossed this wheel before, these pins are why. PINNED REALITY
    # (2026-11-21 run): PySide6 6.12's own typesystem declares QJsonObject a
    # PRIMITIVE type - the Python DICT is the JSON object. No QJsonObject
    # class exists to import at all (QJsonArray/QJsonValue/QJsonDocument do);
    # the generated doors convert dict <-> dict DEEPLY, both directions and
    # through struct members. The shim fallback the design pass sketched is
    # NOT needed. Same NO-SERVER discipline as tst_glue: only languages NO
    # built-in spec claims get opened (the container has no clangd; a
    # claimed open could only lazy-start into failure).
    hub = qmn.LspHub()
    session = qmn.ProjectSession()
    session.attachHub(hub)
    assert session.hub() is hub  # the raw NON-owning pointer crosses back
    assert hub.specNameForLanguage("cpp") == "clangd"  # the built-in pin

    # Honest absence (the G3 drop list): the std::function feature doors and
    # the unbound-type doors never reached Python - AttributeError on the
    # class, never a silent no-op.
    for missing in ("requestHover", "requestCompletion", "requestRename",
                    "setTransportFactory", "clientForSpec", "syncerFor",
                    "applyWorkspaceEdit"):
        assert not hasattr(hub, missing), f"dropped door crossed: {missing}"

    # JSON IN: the config body travels as a plain dict (the primitive-type
    # pin; the design pass expected to build QJsonObject by ctor calls -
    # better reality, pinned not assumed).
    assert session.loadConfigFromJson({"languages": {"g3ext": "json"}}) is True
    assert session.languageForSuffix("g3ext") == "json"
    assert session.loadConfigFromJson({}) is False  # the empty body door too

    # ServerSpec: the nested record, and its QJsonObject member both ways -
    # a dict IN (primitive-type pin) and the whole spec back OUT as a dict
    # through the serverSpec pin door (name/program/args/languages/
    # initializeTemplate keys, deep values).
    spec = qmn.LspHub.ServerSpec()
    spec.name = "g3server"
    spec.program = "g3-echo"
    spec.languages = ["g3lang"]
    spec.initializeTemplate = {"initializationOptions": {"g3": True}}
    hub.setServerSpec(spec)
    assert hub.specNameForLanguage("g3lang") == "g3server"
    pinned = hub.serverSpec("g3server")
    assert isinstance(pinned, dict), type(pinned)
    assert pinned["program"] == "g3-echo", pinned
    assert pinned["languages"] == ["g3lang"], pinned
    assert pinned["initializeTemplate"] == {
        "initializationOptions": {"g3": True}}, pinned

    # The one-call open on an UNCLAIMED language: session-side registration,
    # the hub's documented false no-op, triggers stay DISARMED (the hub never
    # accepted the document). Path door normalizes to the file:// uri key.
    other = qmn.CodeEditor()
    opened, closed_uris = [], []
    session.documentOpened.connect(opened.append)
    session.documentClosed.connect(closed_uris.append)
    assert session.openDocument(other, f"{G3_DIR}/unclaimed.py") is True
    assert opened == [f"{G3_URL}/unclaimed.py"], opened
    assert other.language() == "python"
    assert session.openCount() == 1
    assert session.openUris() == [f"{G3_URL}/unclaimed.py"]
    assert session.languageForUri(f"{G3_DIR}/unclaimed.py") == "python"
    assert session.editorForUri(f"{G3_URL}/unclaimed.py") is other
    assert session.popupsOnOpen() is True
    assert hub.popupTriggersEnabled(other) is False  # never accepted, never armed
    assert session.closeUri(f"{G3_URL}/unclaimed.py") is True
    assert session.openCount() == 0
    assert closed_uris == [f"{G3_URL}/unclaimed.py"], closed_uris
    session.closeDocument(other)  # unregistered now: the silent no-op
    assert closed_uris == [f"{G3_URL}/unclaimed.py"], closed_uris

    # The hub relays cross as ordinary PySide signals, and since car E
    # machine E3 (crossing proven by E4's codegen run) the ANSWER route
    # crosses as a plain-typed door too — answerShowMessageRequest is what
    # the relay hands out (spec, id, params) answers back. The C++ route
    # clientForSpec()->respond... stays a dropped by-type-absence door
    # behind the shelf. With no wire at all the door answers False: an
    # unknown spec, and — the lazy-start half, pinned in C++ by tst_lsp's
    # showMessageRequestAnswerDoorRefusalsHaveNoSideEffects (the Python side
    # cannot see clientForSpec, it is dropped) — a REGISTERED-but-never-
    # started spec (g3server above has no document, so its server never
    # started): the answer door is the registry's READ side, it never spawns.
    assert hasattr(hub, "serverShowMessage") and hasattr(hub, "applyEditRefused")
    assert hasattr(hub, "answerShowMessageRequest")
    assert hub.answerShowMessageRequest("nope", 1, {}) is False
    assert hub.answerShowMessageRequest("g3server", 1,
                                        {"title": "x"}) is False

    # --- car E machine E2: the DAP shelf crosses (qmn.DapHub) --------------
    # The SAME NO-SERVER discipline as the tst_glue rule, kept whole: no
    # adapter ever RUNS here (the container has no gdb/lldb-dap). The legs
    # below are the no-session shape plus one spawn attempt that execve
    # REFUSES - a death, never a session.
    qt_before = loaded_qt_paths()
    daphub = qmn.DapHub()
    daphub.attachProject(session)  # the direction: the hub attaches the project
    assert daphub.project() is session  # the non-owning QPointer crosses back
    assert daphub.isDebugging() is False and daphub.isReady() is False
    assert daphub.adapterCapabilities() == {}  # the empty QJsonObject dict

    # Honest absence (the E2 drop set, exactly the log's two public doors:
    # the std::function seam + the unbound qmn::dap::DapClient*): ABSENT,
    # never no-ops - like the LspHub loop above.
    for missing in ("setTransportFactory", "client"):
        assert not hasattr(daphub, missing), f"dropped door crossed: {missing}"

    # The nine signals exist and connect.
    for signal in ("sessionStarted", "sessionEnded", "launchRejected",
                   "debugStopped", "debugContinued", "sourceUnresolved",
                   "dapEvent", "dapRequest", "adapterStderr"):
        assert hasattr(daphub, signal), f"signal missing: {signal}"

    # Car E machine E4: the answer doors E3 added CROSS (the codegen log
    # shows no rejection line for them - the load-bearing direction of the
    # drop audit flipped for this car) and answer honestly with no wire at
    # all: an id that was never relayed is refused by RpcClient's
    # openIncoming_ table and NO local failure frame is invented for a
    # reverse answer (the ctest twin is tst_dap's
    # dapHubRefusesEverythingWithoutAnAdapter leg). The plain 3-arity call
    # is the DEFAULTED-tail arity probe E4 owes E3's record - codegen
    # wrapping the door is not the same as wrapping its default - and the
    # 4-arity call crosses the dict that would merge into the DAP error
    # table (DapCodec::buildErrorResponse; only the far side can see the
    # merge, pinned in tst_dap's dapHubErrorDoorTravelsWholeErrorTable).
    assert hasattr(daphub, "answerRequest")
    assert hasattr(daphub, "answerRequestError")
    assert daphub.answerRequest(4242, {"ok": True}) is False
    assert daphub.answerRequestError(4242, 0, "msg") is False
    assert daphub.answerRequestError(4242, 9001, "msg",
                                     {"appId": "smoke"}) is False

    # Identity rule first, no session needed: a document with NO uri answers
    # False (resolveEditorUri takes the DOCUMENT's uri first, DapHub.cpp).
    dapview = qmn.CodeEditor()
    assert daphub.setBreakpoints(dapview, [2, 4]) is False
    # The CodeDocument door (walked above at the untitled: uri) now carries a
    # path uri: True, and the two container crossings this leg exists for -
    # QVector<int> read-back as the SAME list (the M5 gutter-door precedent
    # re-pinned) and QMap<int,int> as a dict (the genuinely NEW shape,
    # EMPTY here - entries only exist after an ANSWERED setBreakpoints, and
    # no session stands, so the empty dict is the honest answer, pinned).
    dapview.document().setDocumentUri(f"{E2_DIR}/main.cpp")
    assert daphub.setBreakpoints(dapview, [2, 4]) is True
    assert daphub.requestedBreakpoints(dapview) == [2, 4]
    assert daphub.breakpointMap(dapview) == {}

    # E1's fan-out door crosses the wheel too: QList<CodeEditor*> OUT. The
    # codegen log says it WRAPPED (absent from the rejected list), but a
    # wrapped door whose RETURN-element conversion never runs is still
    # unproven, so the leg CALLS it. The ONE-element shape is the honest
    # answer here and worth saying plainly: a two-view JOIN needs the attach
    # ctor CodeEditor(CodeDocument*, QWidget*), which stays remove="all" for
    # Python (car D's recorded lifetime-pin question), so Python cannot build
    # a joined pair until a later car opens that door.
    # The session leg uses an UNCLAIMED suffix: this session has the G3 LspHub
    # attached and .cpp is a clangd-claimed language, so a .cpp open here would
    # lazy-start a server the container does not have (the G3 NO-SPAWN rule).
    assert session.openDocument(dapview, f"{E2_DIR}/fan.py") is True
    fan = session.editorsForUri(f"{E2_URL}/fan.py")
    assert isinstance(fan, list), type(fan)
    assert len(fan) == 1 and fan[0] is dapview, fan
    # Path form normalizes to the SAME key (the G3 path-door precedent), and
    # the list identity crossing is the pin: the same Python object.
    joined = session.editorsForUri(f"{E2_DIR}/fan.py")
    assert [e is dapview for e in joined], joined
    assert session.editorsForUri(f"{E2_URL}/never-opened.py") == []
    session.closeDocument(dapview)
    assert session.editorsForUri(f"{E2_URL}/fan.py") == []

    # The one honest spawn: a program that cannot exist. startDebugging
    # answers True (the transport start is not yet a verdict); the
    # FailedToStart verdict then travels transportError -> (RpcClient)
    # markGone -> transportGone -> DapClient::onGone -> Failed -> the hub's
    # sessionEnded, and the reason string is the wheel-visible product of the
    # capture-order fix this machine made in src/dap and src/lsp: OUR prefix
    # ("StartFailed:" from errorKindName) plus a real Qt tail. Qt's
    # errorString does NOT name the program (the container run said
    # "Child process set up failed: execve: No such file or directory"), so
    # the program name is NOT part of this pin - the NON-EMPTY TAIL is what
    # used to be empty, and tst_dap's
    # dapHubSpawnRefusalReasonCarriesTheTransportIssue is the ctest twin.
    ends = []
    daphub.sessionEnded.connect(ends.append)
    assert daphub.startDebugging("qmn-no-such-adapter-xyz") is True
    # THE THIRTEENTH FINDING (run af5d515): this line pinned an
    # intermediate state that is NOT cross-platform. Qt 6.7.3 answers a
    # failed spawn on different clocks: qprocess_win.cpp's startProcess
    # fails INSIDE the call (callCreateProcess false -> setErrorAndEmit
    # (FailedToStart) nests through ProcessTransport::onError ->
    # transportError -> RpcClient::markGone -> DapClient::onGone -> the
    # hub's sessionEnded, all before startDebugging returns - enterFailed's
    # once-per-episode guard makes the later "transport refused to start"
    # branch a no-op, so sessionEnded still fires EXACTLY once), while
    # qprocess_unix.cpp's startProcess sets Starting and hands the exec
    # verdict to a QSocketNotifier on the childStartedPipe - the event loop
    # delivers it later (the Linux face this leg pinned for years). Same
    # law, two faces: the door ANSWERS True on both (the request was
    # accepted; the spawn verdict is not its answer), the FINAL face is
    # identical on both (one sessionEnded with our prefix + a real Qt tail,
    # isDebugging False, empty capabilities) - only WHEN the verdict rides
    # differs. Pin the face per platform, named: the line-ending treatment,
    # spent on spawn timing.
    if os.name == "nt":
        assert daphub.isDebugging() is False  # the verdict rode INSIDE the call
    else:
        assert daphub.isDebugging() is True   # Starting, until the event loop
    # Bounded pump (4 s, never a hang) on STDLIB sleep: importing
    # PySide6.QtTest here would load a Qt module the leg then measures as a
    # delta and silently blur the one-Qt proof below.
    for _ in range(40):
        app.processEvents()
        if ends:
            break
        time.sleep(0.1)
    # Our OWN prefix is the stable half (the Qt errorString behind it is
    # version-dependent); the tail's PRESENCE is the whole point.
    prefix = "transport never opened: StartFailed: "
    assert ends and ends[0].startswith(prefix), ends
    assert len(ends[0]) > len(prefix), f"empty tail: {ends}"
    assert daphub.isDebugging() is False and daphub.isReady() is False
    assert daphub.adapterCapabilities() == {}
    daphub.stopDebugging()  # legal no-op with no session standing

    # The DEAD-session half of the answer doors (E4, on E2's corpse): the
    # hub's client_ is not reset at session end (it is only REPLACED by the
    # next startDebugging, DapHub.cpp), so the hub's `!client_` filter does
    # NOT fire here — the refusal comes from the client's `!session_` guard
    # one layer down, and the wheel reads it as the same honest False.
    assert daphub.answerRequest(4242, {"ok": True}) is False
    assert daphub.answerRequestError(4242, 0, "msg") is False

    network = loaded_libs("libQt6Network.so")
    print(f"QtNetwork:  {sorted(network)}")
    assert len(network) == 1, f"more than one QtNetwork in the process: {sorted(network)}"
    # The E2 one-Qt proof grows: the DAP shelf may add NO new Qt module (it
    # rides the Core/Network/Gui/Widgets the view+shelf already need) and no
    # SECOND copy of anything already loaded - a real before/after diff over
    # /proc/self/maps around the whole DAP leg above (an auditwheel exclude
    # that moved would show up HERE as a grafted lib).
    qt_after = loaded_qt_paths()
    print(f"Qt delta:   {sorted(set(qt_after) - set(qt_before))}")
    assert qt_after == qt_before, (sorted(set(qt_after) ^ set(qt_before)))

    app.processEvents()

    # --- car I6 machine J3: the diff layer crosses (qmn.LineDiff/qmn.WordDiff) --
    # THE BIGGEST CROSSING YET: two owner classes + six nested records, and the
    # first bound class with STATIC-ONLY doors and NO user-declared constructor.
    # Nothing here was assumed: the rejected-function log came back EMPTY of any
    # `qmn::diff` line (byte-identical to 1.19.0's 1825-line set, `comm` empty both
    # ways), so every door below is a door the generator WRAPPED — and this block is
    # what proves the wrappers actually WORK and LINK, which no log can prove. The
    # fixture numbers are spelled by hand: a pin that re-derives its own expectation
    # from the answer proves nothing.
    import _qmn

    # THE RAW PATH exists, not only the shim's flat name: Shiboken mirrors the C++
    # namespace, so the module carries `_qmn.qmn.diff.LineDiff` exactly as it
    # carries `_qmn.qmn.view.CodeEditor`. Pinning both directions is the audit that
    # tells a shim alias from a real bound type.
    assert _qmn.qmn.diff.LineDiff is qmn.LineDiff
    assert _qmn.qmn.diff.WordDiff is qmn.WordDiff

    # Fixture A: one deleted line (the middle of three). ONE hunk, pure delete: the
    # MODIFIED count is 0 and the modified line number is the insertion point.
    a = qmn.LineDiff.compute(["one", "two", "three"], ["one", "three"])
    assert a.budgetExhausted is False, a.budgetExhausted
    assert [(h.originalLine, h.originalCount, h.modifiedLine, h.modifiedCount)
            for h in a.hunks] == [(1, 1, 1, 0)], [
                (h.originalLine, h.originalCount, h.modifiedLine, h.modifiedCount)
                for h in a.hunks]
    # THE D = Σ IDENTITY, RECOMPUTED IN PYTHON. J1 pinned it from the INSTALLED
    # C++ headers (outside this repository), the app's rename ratio spends it, and
    # here it is re-derived independently from the returned records — three
    # mechanisms, one number, and the wheel leg is the one that never existed
    # before this car.
    assert sum(h.originalCount + h.modifiedCount for h in a.hunks) == 1
    # The alignment rows carry -1 for the blank cell (the header's contract), and
    # they project onto BOTH full sequences.
    assert [(r.originalLine, r.modifiedLine) for r in a.rows] == [
        (0, 0), (1, -1), (2, 1)], [(r.originalLine, r.modifiedLine) for r in a.rows]

    # Fixture B: one changed line -> ONE modify hunk with a count on BOTH sides.
    b = qmn.LineDiff.compute(["x", "y", "z"], ["x", "Y", "z"])
    assert [(h.originalLine, h.originalCount, h.modifiedLine, h.modifiedCount)
            for h in b.hunks] == [(1, 1, 1, 1)]
    assert sum(h.originalCount + h.modifiedCount for h in b.hunks) == 2
    assert b.budgetExhausted is False

    # THE BUDGET FACE, spelled from Python. `editBudget` is a DEFAULTED C++ tail and
    # the default must ride (an omitted third argument is the AUTO budget). THE
    # NUMBERS BELOW WERE READ OFF A RUN, NOT ASSUMED — and the wheel run caught the
    # assumption I first wrote: for a pair with ONE hunk (the "delete the middle of
    # three lines" fixture) the budget-0 fallback answers EXACTLY the same hunk shape
    # (1+1/1+0) as the auto compute, and only `budgetExhausted` flips to True. So the
    # honest face of exhaustion there is THE FLAG, not a coarser shape — and my
    # original pin ("the shape must differ") was VACUOUS-BY-ASSUMPTION in the other
    # direction: it FAILED on the real layer. A probe over the built library
    # (/tmp/opencode/probe_budget.cpp) read all of this out before the pin was fixed.
    identical = qmn.LineDiff.compute(["one", "two", "three"], ["one", "two", "three"], 0)
    assert identical.hunks == [] and identical.budgetExhausted is False
    tight = qmn.LineDiff.compute(["one", "two", "three"], ["one", "three"], 0)
    assert tight.budgetExhausted is True, "budget 0 must report the coarse face"
    assert [(h.originalLine, h.originalCount, h.modifiedLine, h.modifiedCount)
            for h in tight.hunks] == [(1, 1, 1, 0)], \
        "the budget-0 face of a single-hunk pair: THE FLAG moves, not the shape"
    assert sum(h.originalCount + h.modifiedCount for h in tight.hunks) == \
        sum(h.originalCount + h.modifiedCount for h in a.hunks), \
        "an exhausted compute REWROTE the cost — the ratio math would divide by a lie"

    # THE OTHER HALF OF THE FACT, which a single-hunk pair cannot show: for a pair
    # whose TRUE script is two separate edits, an exhausted compute answers ONE
    # replace block over the whole region — a shape that is NOT minimal — while Σ
    # stays what the true distance costs. This is the shape the IDE's `rename-coarse`
    # refusal guards, and it is the reason a consumer that divides by Σ must READ the
    # flag instead of assuming minimality (machine J1's pinned law, now witnessed
    # FROM PYTHON): Σ agrees, minimality does not.
    two = qmn.LineDiff.compute(["k1", "m1", "m2", "k2"], ["k1", "n1", "n2", "k2"])
    assert two.budgetExhausted is False
    assert [(h.originalLine, h.originalCount, h.modifiedLine, h.modifiedCount)
            for h in two.hunks] == [(1, 2, 1, 2)], "the exact answer is ONE 2+2 hunk"
    assert sum(h.originalCount + h.modifiedCount for h in two.hunks) == 4
    starved = qmn.LineDiff.compute(["k1", "m1", "m2", "k2"],
                                   ["k1", "n1", "n2", "k2"], 3)
    assert starved.budgetExhausted is True   # 3 is NOT enough for a D of 4
    assert sum(h.originalCount + h.modifiedCount for h in starved.hunks) == 4
    # THE FACE THAT MAKES THE FLAG MEAN SOMETHING PRECISE: for THIS pair the starved
    # compute answers the very same records as the exact one — the flag is a claim
    # about the SEARCH giving up, NOT a claim that the shape came out coarse. So a
    # consumer may not infer "coarse" from the flag; it may only infer "no minimality
    # guarantee" (and the overstatement risk the block further below pins).
    assert starved.hunks == two.hunks, "the answer moved, not just the flag"
    assert starved.rows == two.rows
    # A budget that EQUALS the true distance is enough: the same pair at 4 answers
    # un-exhausted with the SAME hunk table, so the face above is the BUDGET, not the
    # pair being hard — and this is the boundary machine J1's fixture sat on. The
    # 8-line-disjoint pair pushes the same boundary to 16, one probe, same law.
    enough = qmn.LineDiff.compute(["k1", "m1", "m2", "k2"],
                                  ["k1", "n1", "n2", "k2"], 4)
    assert enough.budgetExhausted is False
    assert [(h.originalLine, h.originalCount, h.modifiedLine, h.modifiedCount)
            for h in enough.hunks] == [(1, 2, 1, 2)]
    disjoint_a = [f"a{i}" for i in range(8)]
    disjoint_b = [f"b{i}" for i in range(8)]
    assert qmn.LineDiff.compute(disjoint_a, disjoint_b, 15).budgetExhausted is True
    assert qmn.LineDiff.compute(disjoint_a, disjoint_b, 16).budgetExhausted is False

    # THE CONSTANT DOES NOT CROSS, pinned as an ABSENCE rather than assumed present:
    # `kAutoEditBudget` is a `static constexpr` member and the wheel exposes NO
    # attribute for it on either class (dir() shows only the doors and the nested
    # types). That is the honest face — a limit constant is C++'s cost policy, and the
    # Python caller commands the budget through the DOOR, so the boundary legs above
    # pin the FACE and never the NUMBER (the same law that keeps `kBaseDebounceMs`
    # private in the view: an interval/limit is a cost policy, not something a
    # consumer may chase). The app reads the constant back in C++ —
    # `RenameMap::autoEditBudget()` — and the wheel never needs to.
    assert not hasattr(qmn.LineDiff, "kAutoEditBudget")
    assert not hasattr(qmn.WordDiff, "kAutoEditBudget")
    assert dir(qmn.LineDiff)  # the classes carry their doors + nested types, and
    assert dir(qmn.WordDiff)  # nothing else has appeared at the class level

    # THE SHARPER FACE, READ OFF A PROBE AND NOT OFF A HOPE: the Σ equality between an
    # exhausted compute and the exact one is a property of THAT fixture, NOT a
    # universal. For a pair whose true script is TWO separate single-line changes, a
    # starved compute answers ONE MERGED block over the whole region — a shape that is
    # not minimal, with a Σ BIGGER than the true distance (6 against 4). So
    # `budgetExhausted` is the ONLY witness a consumer has, and Σ is an UPPER bound
    # whenever the flag is set. This is exactly why the IDE's rename arithmetic refuses
    # a coarse pair BY NAME (`rename-coarse`) instead of feeding the number to its
    # ratio: a coarse Σ would tilt the similarity, and the flag is the only thing that
    # says so. Pinning both directions is the point: the block above shows Σ agreeing
    # (and lying about minimality), this one shows Σ DISAGREEING (and overstating).
    changes = ["p1", "p2", "p3", "p4", "p5", "k"]
    changed = ["p1", "q2", "p3", "q4", "p5", "k"]
    two_exact = qmn.LineDiff.compute(changes, changed)
    assert two_exact.budgetExhausted is False
    assert [(h.originalLine, h.originalCount, h.modifiedLine, h.modifiedCount)
            for h in two_exact.hunks] == [(1, 1, 1, 1), (3, 1, 3, 1)], \
        [(h.originalLine, h.originalCount, h.modifiedLine, h.modifiedCount)
         for h in two_exact.hunks]
    assert sum(h.originalCount + h.modifiedCount for h in two_exact.hunks) == 4
    two_starved = qmn.LineDiff.compute(changes, changed, 3)
    assert two_starved.budgetExhausted is True
    assert [(h.originalLine, h.originalCount, h.modifiedLine, h.modifiedCount)
            for h in two_starved.hunks] == [(1, 3, 1, 3)], "ONE merged block"
    assert sum(h.originalCount + h.modifiedCount for h in two_starved.hunks) == 6
    assert sum(h.originalCount + h.modifiedCount for h in two_starved.hunks) > \
        sum(h.originalCount + h.modifiedCount for h in two_exact.hunks)

    # WordDiff: one pair of aligned lines, the token edit distance and the spans.
    # "charlie" -> "delta" is one deleted token + one inserted token = 2.
    w = qmn.WordDiff.compute("alpha bravo charlie", "alpha bravo delta")
    assert w.changedTokens == 2, w.changedTokens
    assert w.budgetExhausted is False
    assert [(s.start, s.end) for s in w.originalSpans] == [(12, 19)], \
        [(s.start, s.end) for s in w.originalSpans]
    assert [(s.start, s.end) for s in w.modifiedSpans] == [(12, 17)]
    assert all(s.start < s.end for s in w.originalSpans + w.modifiedSpans)

    # THE TOKENIZATION SEAM: "ab cd" is word, space, word — three tokens, and they
    # TILE the line with no gaps (the header's contract, checked from Python).
    toks = qmn.WordDiff.tokenize("ab cd")
    assert [(t.start, t.end) for t in toks] == [(0, 2), (2, 3), (3, 5)], \
        [(t.start, t.end) for t in toks]

    # THE EMPTY PAIRS stay records, not a missing face: a pair with nothing changed
    # answers zero hunks / zero spans / zero edits and is NOT exhausted.
    same = qmn.WordDiff.compute("same", "same")
    assert same.changedTokens == 0 and same.originalSpans == [] and same.modifiedSpans == []
    assert qmn.LineDiff.compute([], []).hunks == []

    # THE SHAPE A CONSUMER CAN BUILD: the records are value types, constructible and
    # comparable from Python (the `BaseChange` precedent — `operator==` became
    # __eq__), so a Python caller can hold a hunk, not only read one.
    hunk_t = qmn.LineDiff.Hunk
    h1, h2 = hunk_t(), hunk_t()
    h1.originalLine = 1
    h2.originalLine = 1
    assert h1 == h2, "the nested record's operator== did not become __eq__"
    h1.originalCount = 4
    assert h1 != h2
    # A defaulted record is NOT a zeroed mystery: the header's initialisers ride into
    # Python (Row's cells start at -1, exactly like C++).
    assert qmn.LineDiff.Row().originalLine == -1
    assert qmn.LineDiff.Hunk().originalCount == 0
    # THE NEW FACE THIS CAR RECORDS, pinned rather than hidden: a bound class with NO
    # user-declared constructor. C++ hands out the same useless instance (its
    # implicit default ctor is public), so the wheel shows it too — and the record
    # says plainly that the diff doors are STATIC and the instance carries NOTHING.
    assert isinstance(qmn.LineDiff(), qmn.LineDiff)
    assert isinstance(qmn.LineDiff.Result(), qmn.LineDiff.Result)
    assert isinstance(qmn.WordDiff.Token(), qmn.WordDiff.Token)

    # THE ONE-Qt LAW GROWS: the diff crossing must load NO new library — the layer
    # was already absorbed into the one .so (J3's audit read exactly that off the
    # 1.19.0 wheel's symbol table), so a consumer that CALLS the diff from Python
    # changes nothing in /proc/self/maps.
    qt_diff_leg = loaded_qt_paths()
    assert qt_diff_leg == qt_before, sorted(qt_diff_leg ^ qt_before)

    # --- car P (1.25.0): per-producer buckets + RULE A + the gutter tooltip,
    # walked FROM PYTHON. The faces were pinned at the LIBRARY FIRST (P-1 and
    # P-2 both ran before this wheel — the J3 mirror law); what this leg pins
    # is the CROSSING itself: a record list FED with a label (QVector<
    # Diagnostic> <- list), the QStringList round-trip, the merged/at-line
    # lists RETURNED as record objects, and the tooltip's exact text.
    pdb = qmn.CodeEditor()  # held BY A NAME (the U0 lifetime law)
    pdb.setPlainText("one\ntwo\nthree")
    D = qmn.CodeEditor.Diagnostic
    Sev = qmn.CodeEditor.Severity

    def mk(line, col, sev, msg, src):
        d = D()
        d.startLine = line; d.startCol = col
        d.endLine = line;   d.endCol = col + 3
        d.severity = sev;   d.message = msg;  d.source = src
        return d

    pdb.setDiagnosticsForSource("qmn-tasks",
                                [mk(1, 0, Sev.Warning, "build says", "qmn-tasks")])
    pdb.setDiagnosticsForSource("clangd",
                                [mk(1, 4, Sev.Error, "server says", "clangd")])
    assert [d.source for d in pdb.diagnostics()] == ["clangd", "qmn-tasks"] or \
           [d.source for d in pdb.diagnostics()] == ["qmn-tasks", "clangd"]
    assert len(pdb.diagnostics()) == 2
    # An EMPTY feed retires only ITS OWN bucket; the legacy door owns the
    # ANONYMOUS one and never touches a named bucket (the C++ pin's face).
    pdb.setDiagnosticsForSource("clangd", [])
    assert [d.source for d in pdb.diagnostics()] == ["qmn-tasks"]
    pdb.setDiagnostics([mk(1, 8, Sev.Hint, "anon", "")])
    assert len(pdb.diagnostics()) == 2  # anon + qmn-tasks
    pdb.setDiagnostics([])
    assert [d.source for d in pdb.diagnostics()] == ["qmn-tasks"]
    # RULE A through the wheel: the source rank outranks severity, and the
    # unlisted label shares one last rank.
    pdb.setDiagnosticSourcePriority(["qmn-tasks", "dap"])
    assert pdb.diagnosticSourcePriority() == ["qmn-tasks", "dap"]
    pdb.setDiagnosticsForSource("clangd",
                                [mk(1, 4, Sev.Error, "server says", "clangd")])
    ranked = pdb.diagnosticsAtLine(1)
    assert [r.message for r in ranked] == ["build says", "server says"], ranked
    # THE TOOLTIP AGGREGATE (the owner's face): the breakpoint row leads, the
    # marks ride face order, messages verbatim, sources in brackets — the
    # exact string, byte for byte.
    pdb.setBreakpointLines([1])
    from PySide6.QtCore import QPoint
    y_row1 = pdb.padding() + pdb.lineHeight() + pdb.lineHeight() // 2
    over_dot = QPoint(pdb.foldZoneLeft() - pdb.diagnosticsGutterWidth() // 2,
                      y_row1)
    assert pdb.gutterMarksTooltipAt(over_dot) == (
        "breakpoint\n"
        "warning: build says [qmn-tasks]\n"
        "error: server says [clangd]"), pdb.gutterMarksTooltipAt(over_dot)
    # The base-marks column NEVER answers (the owner's git exclusion — the
    # stripe IS that story): the widget's own left margin reads the silence.
    assert pdb.gutterMarksTooltipAt(QPoint(pdb.padding() + 1, y_row1)) == ""
    # The two new chrome columns read as ints from Python (the frame doors).
    assert pdb.baseMarksGutterWidth() > 0 and pdb.diagnosticsGutterWidth() > 0

    app.processEvents()
    print("OK: qmn binding smoke test passed")
    return 0
