qt_add_executable(qmn-spike
    main.cpp)
target_link_libraries(qmn-spike PRIVATE qmn_view)

# The full demo app (PLAN follow-up, post-1.0 polish): tabbed main window
# + settings dialog over the M19 options object. The window and dialog
# compile into a small static lib so the offscreen test can drive the
# exact doors the menu slots call, without exec()ing any dialog.
qt_add_library(qmn_demo_app STATIC
    EditorSettings.cpp
    EditorSettingsDialog.cpp
    MainWindow.cpp
    ShowcaseTour.cpp)
target_link_libraries(qmn_demo_app PUBLIC qmn_view)
# The --lsp door (the M8 popup-trigger demo path): MainWindow is a CLIENT of
# the glue shelf (src/glue, a real layer since the G1 promotion): the demo
# links it PRIVATE, tst_demo never sees an lsp type through MainWindow.hpp,
# only the hub behind a unique_ptr.
target_link_libraries(qmn_demo_app PRIVATE qmn_glue)

qt_add_executable(qmn-demo
    demo_main.cpp)
target_link_libraries(qmn-demo PRIVATE qmn_demo_app)

# GATE 4 car I0: the IDE dogfood app — the SAME shape as the demo pair
# (window in a static lib, thin main) so tst_ide drives the exact doors
# the panel slots call, offscreen. The app is a CLIENT of the glue shelf
# and of the car-I1 search library (the AGENTS clause: app targets link
# qmn_glue; no glue type beyond fwd-decls in the app header) — PRIVATE
# both, so tst_ide compiles against IdeWindow.hpp without ever naming a
# glue or search type itself (the SearchSession/SearchQuery uses all
# live in IdeWindow.cpp).
qt_add_library(qmn_ide_app STATIC
    IdeWindow.cpp
    GitFace.cpp    # car I5: the read-only git face (its own TU: QProcess and the
                   # git records stay out of IdeWindow.hpp, and the header carries
                   # a fwd-decl — so tst_ide compiles against the window's doors
                   # alone and never names a git type. Qt6 Core only, like the
                   # search/fuzzy layers, though this one is APP code, not a lib)
    GitFace.hpp
    # car I6 J2: the rename pairing — the app's CONSUMER of the promoted diff
    # layer, in its own TU so the diff type reaches exactly one translation unit
    # and IdeWindow.hpp still shows none of it (the I0 fwd-decl law, a fifth time).
    # THE LAYERING POINT this line states, and it is a J1 consequence, not a new
    # freedom: J1 made `qmn::diff` a REAL export precisely so an app living on the
    # exported surface could ask it, so `qmn_ide_app` links it DIRECTLY as its
    # consumer (the car-I1 `qmn::search` precedent, one level further). The view's
    # own link stays what M10 chose — PRIVATE, in-build-tree, zero diff types in
    # its public headers — because the promotion is a PACKAGING change, not a
    # licence for the view to talk to VCS: the view gets a plain string base and
    # the word "rename" never enters one of its types (a test pins that absence as
    # DATA over the view's own headers).
    RenameMap.cpp
    RenameMap.hpp
    # GATE 5 car U2 machine U2-3: the SETTINGS CHAIN reader — the four-layer precedence
    # face (view defaults -> app file -> project file -> explicit --settings), in its
    # OWN TU for the same reason GitFace and RenameMap are their own: the refusal
    # vocabulary (`settings-*`) must live in ONE translation unit, and the window's
    # header keeps the records behind a fwd-decl so tst_ide drives the chain through the
    # window's doors and never names a settings record (the I0 fwd-decl law, a sixth
    # time). QtCore only: the reader builds a QFont DEFINITION and a decoded
    # EditorSettings, touches no widget, and — the never-write law — NEVER writes a
    # settings file: this machine adds zero write face to the product at all.
    SettingsChain.cpp
    SettingsChain.hpp
    # GATE 5 car U2 machine U2-4: the SESSION FILE — `<root>/.qmn/session.json`, the ONE
    # file this app writes under `.qmn/`, in its OWN TU for the same reason GitFace,
    # RenameMap and SettingsChain are their own: the `session-` refusal vocabulary lives
    # in ONE translation unit, and the window's header carries only the reader's value
    # records so tst_ide drives the session through the WINDOW's doors and never names a
    # session record (the I0 fwd-decl law, a seventh time). QtCore only: the reader and
    # writer take plain records plus dock bytes and touch no widget, no view object and
    # no window type — the WINDOW owns the policy (which tabs, when, which cap), this TU
    # owns the file and its faces.
    SessionFile.cpp
    SessionFile.hpp
    # GATE 5 car U2: `EditorSettings.cpp` (the TEMPLATE's home — the font recipe,
    # apply/collect pair) now compiles into BOTH app static libs: the demo's dialog
    # always asked it, and U2-3's settings chain + IdeWindow's ctor ask it from the
    # IDE side too. ONE SOURCE, two archives — the vocabulary cannot drift because
    # there is one text; the linker pulls the object out of only the FIRST archive
    # that resolves a reference, so even a binary linking both (the scratch-probe
    # class) never sees a duplicate. Chosen over a new one-TU shared lib because the
    # promotion law is a CAR decision and this is mid-car; if the pairing ever gains
    # a third consumer or the two copies diverge by a fix, that's the car that
    # promotes it. The demo tripwire (`defaultSettingsMirrorFreshEditorDefaults`)
    # keeps pinning this single source against a fresh editor either way.
    EditorSettings.cpp
    EditorSettings.hpp)
target_link_libraries(qmn_ide_app PUBLIC qmn_view)
target_link_libraries(qmn_ide_app PRIVATE qmn_glue qmn_search qmn_fuzzy qmn_diff)

qt_add_executable(qmn-ide-demo
    ide_main.cpp)
target_link_libraries(qmn-ide-demo PRIVATE qmn_ide_app)
target_compile_definitions(qmn-ide-demo PRIVATE
    QMN_PACKAGE_VERSION="${PROJECT_VERSION}")
# S1-4 (--tour): the CLI face's build-tree fixture GUESS needs the vendored
# python .scm at run time — a configure-time path define (the tests/ face
# hands tst_demo the very same path as QMN_TEST_PY_QUERY). Kept on the
# executable: ShowcaseTour itself takes every fixture through TourConfig.
target_compile_definitions(qmn-demo PRIVATE
    QMN_TOUR_PYQUERY_DEFAULT=\"${CMAKE_SOURCE_DIR}/third_party/tree-sitter/grammars/python/queries/highlights.scm\")
