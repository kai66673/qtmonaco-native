add_library(qmn_view STATIC
    CodeEditor.hpp
    CodeEditor.cpp
    # GATE 6 W1: cell widths (CharWidth.hpp is INTERNAL — not installed, not bound)
    CharWidth.hpp
    CharWidth.cpp
    CodeDocument.hpp
    CodeDocument.cpp
    CodeEditorOptions.hpp
    CodeEditorOptions.cpp
    CodeEditorTheme.hpp
    CodeEditorTheme.cpp
    LanguageProperties.hpp
    LanguageProperties.cpp
    CodeEditorAccessible.hpp
    CodeEditorAccessible.cpp
    HighlightEngine.hpp
    HighlightEngine.cpp
    QueryData.hpp)

target_include_directories(qmn_view PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/qmn>)
# Vendored tree-sitter stays PRIVATE: the HighlightEngine seam keeps it out
# of the public view headers, so it never leaks into qmn_core's consumers
# (layering rule, PLAN.md D2). The second line is the STATIC-private-dep
# export fix: CMake drops a PRIVATE archive from the export of another
# STATIC lib, so the installed qmn_view must name the (installed, internal)
# qmn_ts target again — $<INSTALL_INTERFACE:...> evaluates only inside the
# exported package, where qmn::internal_tree_sitter is defined.
# M10 (layering decision 2026-11-16): qmn_diff rode the EXACT same mechanism
# for the VIEW's own link — the pure QtCore line-diff is not a network layer,
# it links into the view, and no diff type crosses a public header (the
# include lives inside CodeEditor.cpp only). At that tree the installed name
# was the internal `qmn::internal_diff` and LineDiff.hpp was NOT installed —
# the seam policy that made GATE 4 LEDGER catch #3 a hole, not a matter of
# taste.
# GATE 4 car I6 machine J1 (2026-11-29): the layer became a REAL export
# (`qmn::diff`, headers installed — PLAN's I6 opening record, catch #3
# answered by the GATE). THE LINK SHAPE IS DELIBERATELY UNCHANGED: PRIVATE in
# the build tree, re-named only in the INSTALL_INTERFACE. Two reasons, both
# load-bearing: (1) an app that wants the layer links `qmn::diff` DIRECTLY
# (the I1 `qmn::search` precedent) rather than leaning on a transitive edge it
# never asked for; (2) keeping the view's own link PRIVATE is what stops the
# promotion from reading as a licence for the view to talk to VCS — the view
# still never spawns, still gets TEXT through setBaseText (car I5's layering
# point), and the edge below only makes the (installed) archive reachable for a
# consumer of qmn::view, exactly like the vendored tree-sitter edge above.
# READ THIS HONESTLY, because a mutation control proved it: CMake ALREADY
# exports a STATIC library's PRIVATE dependencies as `$<LINK_ONLY:…>`, so
# deleting the INSTALL_INTERFACE line below leaves the installed package (and a
# view-consuming link) UNCHANGED — machine J1's control C5 is retired as VACUOUS
# for exactly that reason (PLAN's J1 record). What the line IS for is the case
# the M10 record named: naming the target inside the exported package, where the
# build-tree target does not exist.
target_link_libraries(qmn_view
    PUBLIC qmn_core Qt6::Widgets
        $<INSTALL_INTERFACE:qmn::internal_tree_sitter>
        $<INSTALL_INTERFACE:qmn::diff>
    PRIVATE qmn_ts qmn_diff)

# Public-header review (PLAN.md Phase F): the install allow-list is exactly
# the consumer-facing surface. HighlightEngine.hpp/QueryData.hpp (the
# tree-sitter seam) and CodeEditorAccessible.hpp (registered automatically
# from the CodeEditor ctor; screen readers talk to Qt's own QAccessible
# API, consumers never need the class) are deliberately NOT installed.
set_target_properties(qmn_view PROPERTIES EXPORT_NAME view)
install(TARGETS qmn_view EXPORT qmnTargets ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES
    CodeEditor.hpp
    CodeDocument.hpp
    CodeEditorOptions.hpp
    CodeEditorTheme.hpp
    LanguageProperties.hpp
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/qmn/view)
