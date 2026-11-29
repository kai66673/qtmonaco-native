# Shiboken6/PySide6 extension for CodeEditor (PLAN.md: the Phase B "thin spine"
# spike, now grown into the frozen Gate 1 binding surface of Phase F). Only
# reached when the root option QMN_BUILD_PYTHON=ON, so the C++-only build and CI
# stay Python-free.
#
# Everything here is written against facts read out of the installed 6.12.0
# wheels (see AGENTS.md):
#  * shiboken_generator_create_binding() comes from find_package(Shiboken6Tools);
#    its command is Shiboken6::shiboken6 (an IMPORTED executable pointing at
#    site-packages/shiboken6_generator/shiboken6), it hardcodes
#    --output-directory=${CMAKE_CURRENT_BINARY_DIR}, -I/-T
#    ${CMAKE_CURRENT_SOURCE_DIR} and -T${PYSIDE_TYPESYSTEMS}, creates a MODULE
#    library with PREFIX "" and OUTPUT_NAME <target>${SHIBOKEN_PYTHON_EXTENSION_SUFFIX}
#    (= ".abi3"), and it does NOT compute GENERATED_SOURCES for us.
#  * Generated file names, as produced by an actual run for module _qmn with the
#    classes qmn::view::CodeEditor / qmn::view::TextPosition.
#  * PySide6::pyside6 and Shiboken6::libshiboken carry include dirs only; Qt
#    itself comes from a real Qt install (Qt6Config.cmake is not in the wheel).

find_package(Python 3.10 REQUIRED COMPONENTS Interpreter Development.Module)

# The CMake packages we need live inside the interpreter's site-packages, under
# <site-packages>/<pkg>/lib/cmake/<Package>. Deriving the site-packages path from
# the interpreter we are actually building for keeps this self-configuring.
execute_process(
    COMMAND "${Python_EXECUTABLE}" -c
        "import sysconfig; print(sysconfig.get_paths()['purelib'])"
    OUTPUT_VARIABLE QMN_SITE_PACKAGE
    OUTPUT_STRIP_TRAILING_WHITESPACE
    COMMAND_ERROR_IS_FATAL ANY)
foreach(_wheel PySide6 shiboken6 shiboken6_generator)
    list(APPEND CMAKE_PREFIX_PATH "${QMN_SITE_PACKAGE}/${_wheel}")
endforeach()

# Qt for headers, moc and link libraries: QMN_QT_PREFIX wins, else the QTDIR the
# container image exports (bindings/Dockerfile).
set(QMN_QT_PREFIX "" CACHE PATH "Qt 6 install used for headers, moc and linking")
if(QMN_QT_PREFIX)
    list(APPEND CMAKE_PREFIX_PATH "${QMN_QT_PREFIX}")
elseif(DEFINED ENV{QTDIR})
    list(APPEND CMAKE_PREFIX_PATH "$ENV{QTDIR}")
endif()

find_package(Qt6 6.12 REQUIRED COMPONENTS Core Gui Widgets Network)
find_package(Shiboken6 REQUIRED)
find_package(Shiboken6Tools REQUIRED)
find_package(PySide6 REQUIRED)

# -T${PYSIDE_TYPESYSTEMS} (needed to resolve load-typesystem typesystem_widgets.
# xml) is only set by the abi3 flavour of the PySide6 config, so pin it to the
# wheel's copy unless the config already provided a valid one.
if(NOT DEFINED PYSIDE_TYPESYSTEMS OR NOT EXISTS "${PYSIDE_TYPESYSTEMS}/typesystem_widgets.xml")
    set(PYSIDE_TYPESYSTEMS "${QMN_SITE_PACKAGE}/PySide6/typesystems")
endif()

# Names emitted by the generator (verified by running it, see
# bindings/build_in_container.sh --codegen). Output lands in a subdirectory
# named after the typesystem package, i.e. _qmn/. One TU per bound type: the
# four QObjects (editor, options, document, theme), the free TextPosition
# struct, and one per nested record struct (HighlightSpan/Diagnostic/InlayHint/
# MatchRange/FoldRange/TextEdit/CompletionItem/HoverRange). The nested ENUMS
# (RevealMode, LineNumbersMode, the theme's Role/Preset, ...) get no file of
# their own - since Shiboken 6.8 smart enums are emitted inside the owning
# class's TU.
set(_gen_dir "${CMAKE_CURRENT_BINARY_DIR}/_qmn")
set(_generated
    "${_gen_dir}/_qmn_module_wrapper.cpp"
    "${_gen_dir}/qmn_wrapper.cpp"
    "${_gen_dir}/qmn_view_wrapper.cpp"
    "${_gen_dir}/qmn_view_codeeditor_wrapper.cpp"
    "${_gen_dir}/qmn_view_codedocument_wrapper.cpp"
    "${_gen_dir}/qmn_view_codeeditoroptions_wrapper.cpp"
    "${_gen_dir}/qmn_view_codeeditortheme_wrapper.cpp"
    "${_gen_dir}/qmn_view_textposition_wrapper.cpp"
    "${_gen_dir}/qmn_view_codeeditor_highlightspan_wrapper.cpp"
    "${_gen_dir}/qmn_view_codeeditor_diagnostic_wrapper.cpp"
    "${_gen_dir}/qmn_view_codeeditor_inlayhint_wrapper.cpp"
    "${_gen_dir}/qmn_view_codeeditor_matchrange_wrapper.cpp"
    "${_gen_dir}/qmn_view_codeeditor_foldrange_wrapper.cpp"
    "${_gen_dir}/qmn_view_codeeditor_textedit_wrapper.cpp"
    "${_gen_dir}/qmn_view_codeeditor_completionitem_wrapper.cpp"
    "${_gen_dir}/qmn_view_codeeditor_hoverrange_wrapper.cpp"
    # CAR I5 (the git gutter, 2026-11-28): ONE new TU, PREDICTED from the
    # established nested-record pattern (basechange, lowercase, prefixed by the
    # owning class) and CONFIRMED against the --codegen file list BEFORE any
    # compiling — the confirmation ritual that killed the 1.6.1 (listed, no
    # header) and 1.7.0 (typesystem yes, TU list no: configures CLEAN and only
    # explodes at import with "undefined symbol: init_qmn_view_...") drifts.
    # The two new nested ENUMS (BaseChangeKind, BaseMarksStatus) get NO file of
    # their own, exactly like every other nested enum in this binding since
    # Shiboken 6.8 smart-enum handling — and the third copy (the header list in
    # build_in_container.sh --codegen) needed NO edit at all, because BaseChange
    # lives in CodeEditor.hpp, which is already listed there. THAT is the drift
    # shape of 1.6.1 in reverse: a new type whose header is not listed errors at
    # generation; a new type inside an already-listed header needs no listing,
    # and the audit that proves it is the rejected-function log, read both ways.
    "${_gen_dir}/qmn_view_codeeditor_basechange_wrapper.cpp"
    # G3 (the first growth beyond the view): the glue shelf TUs. These names
    # were PREDICTED from the established pattern and CONFIRMED against the
    # 2026-11-21 --codegen file list (AGENTS: the 1.6.1 drift configure-
    # errors, the 1.7.0 drift configures CLEAN and only explodes at import
    # with "undefined symbol: init_qmn_glue_..." - the confirmation ritual
    # is what makes either drift impossible).
    "${_gen_dir}/qmn_glue_wrapper.cpp"
    "${_gen_dir}/qmn_glue_lsphub_wrapper.cpp"
    "${_gen_dir}/qmn_glue_lsphub_serverspec_wrapper.cpp"
    "${_gen_dir}/qmn_glue_projectsession_wrapper.cpp"
    # car I6 machine J3 (2026-11-29): the diff NAMESPACE layer (`qmn::diff` enters
    # the module's namespace tree, so the generator emits its namespace TU exactly
    # like `qmn_wrapper.cpp` / `qmn_view_wrapper.cpp` / `qmn_glue_wrapper.cpp`).
    "${_gen_dir}/qmn_diff_wrapper.cpp"
    # car E machine E2 (2026-11-24): DapHub on the shelf. PREDICTED from
    # the pattern (DapHub adds no value-type, so exactly ONE new TU) and
    # CONFIRMED against the E2 --codegen file list before any compiling —
    # the same confirmation ritual that killed the 1.6.1/1.7.0 drift.
    "${_gen_dir}/qmn_glue_daphub_wrapper.cpp"
    # GATE 4 car I6 machine J3 (2026-11-29): the diff layer crosses — the biggest
    # crossing yet (two owner classes + six nested records = EIGHT bound types), and
    # the FIRST car since G3 to edit all THREE codegen copies (typesystem, this list,
    # and the hand-reproduced CLI in build_in_container.sh). These EIGHT TU names are
    # PREDICTED from the established pattern — one wrapper per bound TYPE, lowercased,
    # prefixed by namespace + owning class (the `qmn_view_codeeditor_basechange`
    # shape) — and must be CONFIRMED against the `--codegen` file list BEFORE any
    # compiling, the confirmation ritual that killed both the 1.6.1 drift (listed
    # without a header: generation errors) and the 1.7.0 drift (typesystem yes, TU
    # list no: configures CLEAN and only explodes at import with "undefined symbol:
    # init_qmn_..."). The names below were checked against the generator's own output
    # and the record says which of them the generator actually produced.
    "${_gen_dir}/qmn_diff_linediff_wrapper.cpp"
    "${_gen_dir}/qmn_diff_linediff_hunk_wrapper.cpp"
    "${_gen_dir}/qmn_diff_linediff_row_wrapper.cpp"
    "${_gen_dir}/qmn_diff_linediff_result_wrapper.cpp"
    "${_gen_dir}/qmn_diff_worddiff_wrapper.cpp"
    "${_gen_dir}/qmn_diff_worddiff_token_wrapper.cpp"
    "${_gen_dir}/qmn_diff_worddiff_span_wrapper.cpp"
    "${_gen_dir}/qmn_diff_worddiff_result_wrapper.cpp")

# The macro forwards -I only for the listed QT_MODULES, and Qt6::Widgets'
# interface carries [include, include/QtWidgets]; CodeEditor.hpp itself includes
# <QElapsedTimer>/<QString>/<QPointF>, so Core and Gui dirs are added too.
# Each -I must be its own option, so build one "-I<dir>" entry per directory.
set(_qmn_qt_incs "")
foreach(_mod Core Gui Widgets Network)
    get_target_property(_incs Qt6::${_mod} INTERFACE_INCLUDE_DIRECTORIES)
    foreach(_dir ${_incs})
        list(APPEND _qmn_qt_incs "-I${_dir}")
    endforeach()
endforeach()

shiboken_generator_create_binding(
    EXTENSION_TARGET  _qmn
    LIBRARY_TARGET    qmn_view          # src/view, PUBLIC include dir = src/
    TYPESYSTEM_FILE   "${CMAKE_CURRENT_SOURCE_DIR}/typesystem_qmn.xml"
    # Every binding-header is handed to the parser explicitly (not relying on
    # CodeEditor.hpp's includes): CodeEditorOptions.hpp, CodeDocument.hpp and
    # CodeEditorTheme.hpp are each reachable that way, but naming them keeps
    # the generated set independent of those includes. G3 adds the two glue
    # headers (car E's E2 adds the third, DapHub.hpp); the parser also
    # SEES lsp/LspClient.hpp transitively (the hub
    # header includes it for the Reply typedef) - seeing an unlisted type is
    # harmless, only LISTED types are generated (the 1.6.1 lesson runs the
    # other direction: listed without a header errors).
    HEADERS           "${PROJECT_SOURCE_DIR}/src/view/CodeEditor.hpp"
                      "${PROJECT_SOURCE_DIR}/src/view/CodeDocument.hpp"
                      "${PROJECT_SOURCE_DIR}/src/view/CodeEditorOptions.hpp"
                      "${PROJECT_SOURCE_DIR}/src/view/CodeEditorTheme.hpp"
                      "${PROJECT_SOURCE_DIR}/src/glue/LspHub.hpp"
                      "${PROJECT_SOURCE_DIR}/src/glue/ProjectSession.hpp"
                      "${PROJECT_SOURCE_DIR}/src/glue/DapHub.hpp"
                      # car I6 J3 (2026-11-29): the two diff headers enter the parser's
                      # LISTED set. The listed set decides which types are GENERATED,
                      # so a typesystem entry whose header is absent here is the 1.6.1
                      # drift shape ("type ... specified in typesystem, but not
                      # defined"), while a listed header with no typesystem entry is
                      # harmless (only the SHIM/pre-existing types ride it).
                      "${PROJECT_SOURCE_DIR}/src/diff/LineDiff.hpp"
                      "${PROJECT_SOURCE_DIR}/src/diff/WordDiff.hpp"
    GENERATED_SOURCES ${_generated}
    QT_MODULES        Widgets
    SHIBOKEN_EXTRA_OPTIONS
        # Generated code includes <view/CodeEditor.hpp>, and the typesystem's
        # <include file-name> is resolved the same way.
        -I${PROJECT_SOURCE_DIR}/src
        -I${QMN_SITE_PACKAGE}/PySide6/include/PySide6
        ${_qmn_qt_incs}
)

# G3 static absorption (PLAN): the glue shelf - and through it lsp/protocol/
# core/diff - rides INTO the one _qmn.abi3.so (the view/core precedent, no
# runtime .so proliferation). QtNetwork joins the link through qmn_lsp's
# PUBLIC Qt6::Network (protocol's TcpTransport); its DT_NEEDED soname is
# auditwheel-excluded and satisfied by the PySide6-bundled Qt, which the
# shim preloads (import PySide6.QtNetwork before _qmn - the one-Qt rule).
target_link_libraries(_qmn PRIVATE qmn_glue)

target_include_directories(_qmn PRIVATE "${_gen_dir}")
# The macro adds <PySide6 include>/QtWidgets (the one QT_MODULES entry), but the
# generated _qmn_python.h chain includes pyside6_qtwidgets_python.h, which pulls
# <pyside6_qtgui_python.h> and <pyside6_qtcore_python.h> by name from their own
# module subdirectories.
target_include_directories(_qmn PRIVATE
    "${QMN_SITE_PACKAGE}/PySide6/include/PySide6/QtCore"
    "${QMN_SITE_PACKAGE}/PySide6/include/PySide6/QtGui"
)
set_target_properties(_qmn PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)

# The wheel layout (pyproject.toml wheel.packages): the Python package qmn/ is
# shipped from bindings/python/qmn, and the extension module sits next to that
# package at site-packages root - `import _qmn` searches sys.path, not the qmn/
# subdirectory. The generated import path is _qmn.qmn.view.CodeEditor; the
# package flattens it to qmn.CodeEditor.
# COMPONENT python is the wheel filter: pyproject sets scikit-build-core's
# install.components = ["python"], so the wheel build installs ONLY this rule -
# without the filter the whole Phase F C++ install tree (include/, lib64/*.a,
# lib/cmake/qmn) rode into the wheel too (measured). A plain `cmake --install`
# without --component still installs everything, C++ side unaffected.
install(TARGETS _qmn LIBRARY DESTINATION . COMPONENT python)
