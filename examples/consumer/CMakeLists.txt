# C++ consumer smoke (PLAN.md Phase F): an external project that ONLY does
# find_package(qmn) against the INSTALLED package — proves the export set,
# qmnConfig, the header layout and the internal-tree-sitter link re-fix all
# hold outside the build tree. Build:
#
#   cmake --install build --prefix /tmp/qmn-prefix
#   cmake -S examples/consumer -B build-consumer \
#         -DCMAKE_PREFIX_PATH=/tmp/qmn-prefix
#   cmake --build build-consumer
#   QT_QPA_PLATFORM=offscreen ./build-consumer/qmn-consumer-smoke

cmake_minimum_required(VERSION 3.22)
project(qmn_consumer_smoke LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(qmn REQUIRED) # pulls Qt6 (Core/Gui/Widgets) via find_dependency
# The G1 glue shelf: a SEPARATE find, separate decision (PLAN). Its config
# find_dependency(qmn)s on its own — pointing at the SAME prefix makes that
# second find resolve to the same installed package (the load-order proof).
find_package(qmnGlue REQUIRED)

qt_standard_project_setup()
qt_add_executable(qmn-consumer-smoke main.cpp)
target_link_libraries(qmn-consumer-smoke PRIVATE qmn::view)

# The shelf's own smoke TU: the qmn::glue doors compile+link across the
# export boundary and NOTHING spawns (clangd is not a CI guarantee — every
# door here answers without a server).
qt_add_executable(qmn-consumer-glue-smoke glue_smoke.cpp)
target_link_libraries(qmn-consumer-glue-smoke PRIVATE qmn::glue)

# The diff layer's smoke TU (car I6 machine J1, 2026-11-29): the promotion's
# own face. `qmn::diff` is a REAL export now, so this target links NOTHING but
# Qt6::Core (pulled by find_package(qmn)) and qmn::diff — it does NOT link
# qmn::view. That is the C++-package analogue of the wheel's catch #5: if the
# export name or the archive were wrong, this TU would meet undefined symbols
# at link, and the in-repo tst_diff (which links the target in the BUILD tree)
# would never notice. QtCore-only, so no QT_QPA_PLATFORM is needed to run it.
qt_add_executable(qmn-consumer-diff-smoke diff_smoke.cpp)
target_link_libraries(qmn-consumer-diff-smoke PRIVATE qmn::diff)
