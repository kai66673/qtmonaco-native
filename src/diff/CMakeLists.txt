# Layer rule (PLAN.md GATE 2 / M10, AGENTS.md): QtCore ONLY — pure line
# diff + alignment table, headless like core (tested by tst_diff).
add_library(qmn_diff STATIC
    LineDiff.hpp
    LineDiff.cpp
    MyersCore.hpp
    WordDiff.hpp
    WordDiff.cpp)

target_include_directories(qmn_diff PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/qmn>)
target_link_libraries(qmn_diff PUBLIC Qt6::Core)

# Packaging. THE SHAPE CHANGED TWICE, and both records stay readable:
#   M10 (2026-11-16) — internal, link-only target mirroring
#   qmn::internal_tree_sitter: qmn_view PRIVATE-links qmn_diff, CMake drops a
#   PRIVATE archive from a STATIC export, so the installed qmn_view re-names
#   the target through its $<INSTALL_INTERFACE:...> line; consumers never
#   linked it and LineDiff.hpp was NOT installed — the seam policy that made
#   GATE 4 LEDGER catch #3 a HOLE and not a matter of taste.
#   GATE 4 car I6 machine J1 (2026-11-29) — the GATE promoted the layer to a
#   REAL export (PLAN's I6 opening record: catch #3 answered at the level the
#   ledger named it; the promotion is a gate decision, not a car's side
#   effect). qmn_diff now exports as `qmn::diff` and BOTH public faces install
#   src-relative, exactly like every other real layer. WHAT DID NOT CHANGE:
#   the single qmnTargets export set and qmnConfig.cmake (only the glue shelf
#   has its own Config — a second one here would be an invention); the view's
#   link shape (PRIVATE in the build tree, re-named in the INSTALL_INTERFACE),
#   which keeps the archive reachable for a consumer of qmn::view; and the
#   rule that NO diff type appears in a public view header. MyersCore.hpp
#   STAYS uninstalled on purpose — it is the shared internal kernel seam of
#   the two shipped classes, not a face any consumer has a door to.
set_target_properties(qmn_diff PROPERTIES EXPORT_NAME diff)
install(TARGETS qmn_diff EXPORT qmnTargets ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES
    LineDiff.hpp
    WordDiff.hpp
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/qmn/diff)
