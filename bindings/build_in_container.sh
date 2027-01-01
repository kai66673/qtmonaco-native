#!/usr/bin/env bash
# Build the Shiboken6/PySide6 extension inside the container environment.
#
# Why a container: Shiboken codegen cannot run on the Arch host (the pip
# generator needs libxml2.so.2, see AGENTS.md), and PySide6 wheels carry their
# own Qt, so the extension is compiled against that Qt (bindings/Dockerfile
# pins PySide6 6.12.0 + the matching Qt 6.12.0 from the mirror archives).
#
#   ./bindings/build_in_container.sh              # image + configure + build + smoke
#   ./bindings/build_in_container.sh --codegen    # generator only, inspect output
set -euo pipefail

# GATE 8 (CAR L67) port profile: QMN_PYQT selects the PySide6/Qt pins the
# image carries (empty = the shipped 6.12 line), and --wheel-port67 below
# forces the 6.7.3 profile. The 6.7.3 mirror layout/revision were probed
# at the CAR L67 opening (the qt6_673 per-module dirs, RHEL 8.8 base).
FORCE_MODE=${1:-}
PYQT=${QMN_PYQT:-}
if [ "$FORCE_MODE" = "--wheel-port67" ]; then PYQT=6.7.3; fi
QT67_BUILD_ARGS="--build-arg PYQT_PIN=6.7.3 --build-arg QTV=6.7.3
  --build-arg QT_REV=6.7.3-0-202409200836
  --build-arg QTBASE_ARCHIVE=qtbase-Linux-RHEL_8_8-GCC-Linux-RHEL_8_8-X86_64
  --build-arg QT_BASE=https://mirror.yandex.ru/mirrors/qt.io/online/qtsdkrepository/linux_x64/desktop/qt6_673/qt.qt6.673.linux_gcc_64"
if [ "$PYQT" = "6.7.3" ]; then
    IMAGE=${IMAGE:-qmn-binding:qt67}
    BUILD_ARGS=$QT67_BUILD_ARGS
else
    IMAGE=${IMAGE:-qmn-binding:0}
    BUILD_ARGS=""
fi
REPO=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)

ensure_image() {
    if [ "${REBUILD_IMAGE:-0}" = "1" ] || ! docker image inspect "$IMAGE" >/dev/null 2>&1; then
        # shellcheck disable=SC2086  # BUILD_ARGS is a deliberate word list
        docker build -f "$REPO/bindings/Dockerfile" $BUILD_ARGS -t "$IMAGE" "$REPO"
    fi
}

# --user keeps build artifacts in the bind mount owned by the invoking user.
run() {
    docker run --rm \
        -v "$REPO":/work -w /work \
        --user "$(id -u):$(id -g)" \
        -e HOME=/tmp \
        "$IMAGE" bash -euo pipefail -c "$1"
}

if [ "${1:-}" = "--codegen" ]; then
    ensure_image
    # Exactly the CLI the Shiboken6 CMake macro runs (Shiboken6ToolsMacros.
    # cmake), reproduced by hand so the generated names and the rejected-API
    # log can be inspected before any compiling happens.
    run '
SP=$(/opt/venv/bin/python -c "import sysconfig;print(sysconfig.get_paths()[\"purelib\"])")
mkdir -p /tmp/gen
"$SP/shiboken6_generator/shiboken6" \
  --generator-set=shiboken \
  --enable-parent-ctor-heuristic \
  --enable-return-value-heuristic \
  --use-isnull-as-nb_nonzero \
  --avoid-protected-hack \
  --enable-pyside-extensions \
  -I/work/bindings -T/work/bindings \
  -I"$QTDIR/include" -I"$QTDIR/include/QtWidgets" \
  -I"$QTDIR/include/QtGui" -I"$QTDIR/include/QtCore" \
  -I/work/src \
  -T"$SP/PySide6/typesystems" \
  --output-directory=/tmp/gen \
  /work/src/view/CodeEditor.hpp /work/src/view/CodeEditorOptions.hpp \
  /work/src/view/CodeDocument.hpp \
  /work/src/view/CodeEditorTheme.hpp \
  /work/src/glue/LspHub.hpp /work/src/glue/ProjectSession.hpp \
  /work/src/glue/DapHub.hpp \
  /work/src/diff/LineDiff.hpp /work/src/diff/WordDiff.hpp \
  /work/bindings/typesystem_qmn.xml
echo "=== generated files ==="
find /tmp/gen -type f | sort
echo "=== rejected functions ==="
cat /tmp/gen/mjb_rejected_functions.log 2>/dev/null || true
'
    exit 0
fi

if [ "${1:-}" = "--wheel" ]; then
    # scikit-build-core path: wheel from pyproject.toml, auditwheel-repaired
    # (Phase F), installed into a scratch location, then smoke-tested with the
    # repo off sys.path entirely.
    ensure_image
    run '
mkdir -p /work/dist && rm -f /work/dist/qmn_native-*.whl
/opt/venv/bin/pip wheel --no-build-isolation --no-deps -w /work/dist /work
RAW=$(ls /work/dist/qmn_native-*.whl)
echo "raw wheel:     $RAW"
# Tripwire: the abi3 promise (wheel.py-api = "cp310" in pyproject.toml).
case "$RAW" in
    *-cp310-abi3-*) ;;
    *) echo "FATAL: wheel is not cp310-abi3: $RAW" >&2; exit 1 ;;
esac
# Guard: a leftover from an earlier partial install would make the smoke pass
# for the wrong reason - qmn must be unimportable until the wheel is installed.
if /opt/venv/bin/python -c "import qmn" 2>/dev/null; then
    echo "FATAL: qmn already importable from the base venv; refusing to test" >&2
    exit 1
fi

echo "=== auditwheel show (pre-repair verdict) ==="
auditwheel show "$RAW" || true
# Repair pinned to manylinux_2_34: PySide6 6.12 own tag (the Qt_6.12 versioned
# refs of the wrappers only resolve against the Qt it bundles, and that Qt
# needs glibc >= 2.34; the extension ELF itself only references up to
# GLIBC_2.14 - measured - so the floor is the dependency, not our code).
# Excludes: Qt + its ICU subtree (pruned), the pyside/shiboken 6.12 SONAMEs -
# all provided by the pinned PySide6 at runtime, grafting copies would load a
# second Qt and violate the one-Qt-at-runtime rule - plus libGLX/libOpenGL,
# host-provided libglvnd exactly like PySide6 needs it. Keep in sync with
# [tool.cibuildwheel.linux] repair_command in pyproject.toml.
mkdir -p /work/dist/repaired && rm -f /work/dist/repaired/*.whl
auditwheel repair --plat manylinux_2_34_x86_64 -w /work/dist/repaired \
    --exclude libQt6Core.so.6 --exclude libQt6Gui.so.6 \
    --exclude libQt6Widgets.so.6 --exclude libQt6DBus.so.6 \
    --exclude libQt6Network.so.6 \
    --exclude libpyside6.abi3.so.6.12 --exclude libshiboken6.abi3.so.6.12 \
    --exclude libGLX.so.0 --exclude libOpenGL.so.0 \
    "$RAW"
WHL=$(ls /work/dist/repaired/*.whl)
echo "repaired wheel: $WHL"
# Tripwire: abi3 python tag + the pinned manylinux baseline in the name.
case "$WHL" in
    *-cp310-abi3-*manylinux_2_34_x86_64.whl) ;;
    *) echo "FATAL: repaired wheel has unexpected tag: $WHL" >&2; exit 1 ;;
esac
echo "=== repaired wheel contents ==="
/opt/venv/bin/python -m zipfile -l "$WHL"
/opt/venv/bin/pip install --target /tmp/pylibs --force-reinstall --no-deps "$WHL"
echo "=== smoke test against repaired wheel (cwd=/tmp) ==="
cd /tmp
PYTHONPATH=/tmp/pylibs /opt/venv/bin/python /work/bindings/tests/smoke_wheel.py
echo "=== qtmonaco parity test against repaired wheel (cwd=/tmp) ==="
PYTHONPATH=/tmp/pylibs /opt/venv/bin/python /work/bindings/tests/parity_monaco.py
'
    exit 0
fi

if [ "$FORCE_MODE" = "--wheel-port67" ]; then
    # GATE 8 CAR L67: a wheel for PySide6/Qt 6.7.3, built from a COPY of
    # the repo inside the container - the repo's own literals STAY the
    # shipped 6.12 line (opening law + the mutation-harness law). The 6.7
    # GENERATOR runs FIRST and its own file list becomes the CMake
    # `_generated` block of the copy (the 1.7.0 silent-drift guard: the
    # hand-written list is 6.8+ behaviour; a 6.7 generator may differ).
    ensure_image
    run '
set -euo pipefail
V=$(/opt/venv/bin/python -c "import PySide6; print(PySide6.__version__)")
if [ "$V" != "6.7.3" ]; then
    echo "FATAL: this image carries PySide6 $V; --wheel-port67 wants 6.7.3 (wrong IMAGE profile)" >&2
    exit 1
fi
rm -rf /tmp/port67
cp -a /work /tmp/port67
rm -rf /tmp/port67/build /tmp/port67/build-py /tmp/port67/.git /tmp/port67/dist
SP=$(/opt/venv/bin/python -c "import sysconfig;print(sysconfig.get_paths()[\"purelib\"])")
rm -rf /tmp/gen67; mkdir -p /tmp/gen67
# REAL HOME OF THE PARSE REPORTS (measured on the 6.7 generator): the
# mjb_rejected_* logs land in the CURRENT directory, NOT the
# --output-directory - so the generator RUNS inside /tmp/gen67 and its
# reports sit beside the generated set (the --codegen mode above reads
# /tmp/gen the same way; the old reading of /tmp/gen67/... pointed at a
# file that never existed and printed 0 - the silent-zero class).
# (No apostrophes in comments inside this single-quoted run block - an
# apostrophe here silently closes the shell quoting; a trap this file
# carries and every editor of these blocks should know.)
(cd /tmp/gen67 && "$SP/shiboken6_generator/shiboken6" \
  --generator-set=shiboken \
  --enable-parent-ctor-heuristic \
  --enable-return-value-heuristic \
  --use-isnull-as-nb_nonzero \
  --avoid-protected-hack \
  --enable-pyside-extensions \
  -I/tmp/port67/bindings -T/tmp/port67/bindings \
  -I"$QTDIR/include" -I"$QTDIR/include/QtWidgets" \
  -I"$QTDIR/include/QtGui" -I"$QTDIR/include/QtCore" \
  -I/tmp/port67/src \
  -T"$SP/PySide6/typesystems" \
  --output-directory=/tmp/gen67 \
  /tmp/port67/src/view/CodeEditor.hpp /tmp/port67/src/view/CodeEditorOptions.hpp \
  /tmp/port67/src/view/CodeDocument.hpp /tmp/port67/src/view/CodeEditorTheme.hpp \
  /tmp/port67/src/glue/LspHub.hpp /tmp/port67/src/glue/ProjectSession.hpp \
  /tmp/port67/src/glue/DapHub.hpp \
  /tmp/port67/src/diff/LineDiff.hpp /tmp/port67/src/diff/WordDiff.hpp \
  /tmp/port67/bindings/typesystem_qmn.xml
)
# The rejected-function count is read from beside the generated set now.
REJ=/tmp/gen67/mjb_rejected_functions.log
if [ -f "$REJ" ]; then
  echo "=== 6.7 generator done; rejected-function lines: $(wc -l < "$REJ") ==="
else
  echo "=== 6.7 generator done; rejected-function log NOT FOUND (read failed, not empty) ==="
fi
/opt/venv/bin/python /tmp/port67/bindings/port_pins.py /tmp/port67 6.12 6.7.3 qt67 --regen-list /tmp/gen67
mkdir -p /work/dist/qt67 && rm -f /work/dist/qt67/*.whl
/opt/venv/bin/pip wheel --no-build-isolation --no-deps -w /work/dist/qt67 /tmp/port67
RAW=$(ls /work/dist/qt67/qmn_native-*.whl)
echo "raw wheel:     $RAW"
case "$RAW" in
    *-cp310-abi3-*) ;;
    *) echo "FATAL: wheel is not cp310-abi3: $RAW" >&2; exit 1 ;;
esac
case "$RAW" in
    *+qt67*) ;;
    *) echo "FATAL: the port wheel lost its +qt67 identity: $RAW" >&2; exit 1 ;;
esac
# Guard (same law as --wheel): qmn must be unimportable until the wheel is in.
if /opt/venv/bin/python -c "import qmn" 2>/dev/null; then
    echo "FATAL: qmn already importable from the base venv; refusing to test" >&2
    exit 1
fi
echo "=== auditwheel show (pre-repair verdict) ==="
auditwheel show "$RAW" || true
# The one-Qt-at-runtime law rides UNCHANGED on the 6.7 line: Qt + its ICU
# subtree + the versioned pyside/shiboken SONAMEs (now spelling 6.7) are
# excluded - the venv PySide6 provides them at runtime.
mkdir -p /work/dist/qt67/repaired && rm -f /work/dist/qt67/repaired/*.whl
auditwheel repair --plat manylinux_2_34_x86_64 -w /work/dist/qt67/repaired \
    --exclude libQt6Core.so.6 --exclude libQt6Gui.so.6 \
    --exclude libQt6Widgets.so.6 --exclude libQt6DBus.so.6 \
    --exclude libQt6Network.so.6 \
    --exclude libpyside6.abi3.so.6.7 --exclude libshiboken6.abi3.so.6.7 \
    --exclude libGLX.so.0 --exclude libOpenGL.so.0 \
    "$RAW"
WHL=$(ls /work/dist/qt67/repaired/*.whl)
echo "repaired wheel: $WHL"
case "$WHL" in
    *-cp310-abi3-*manylinux_2_34_x86_64.whl) ;;
    *) echo "FATAL: repaired wheel has unexpected tag: $WHL" >&2; exit 1 ;;
esac
/opt/venv/bin/pip install --target /tmp/pylibs67 --force-reinstall --no-deps "$WHL"
echo "=== smoke test against the repaired 6.7 wheel (cwd=/tmp) ==="
cd /tmp
PYTHONPATH=/tmp/pylibs67 /opt/venv/bin/python /work/bindings/tests/smoke_wheel.py
echo "=== qtmonaco parity test against the repaired 6.7 wheel (cwd=/tmp) ==="
PYTHONPATH=/tmp/pylibs67 /opt/venv/bin/python /work/bindings/tests/parity_monaco.py
'
    exit 0
fi

# Rebuild the image only when told to (it is slow: Qt download + py7zr).
ensure_image

run '
cmake -S /work -B /work/build-py -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DQMN_BUILD_PYTHON=ON \
  -DPython_EXECUTABLE=/opt/venv/bin/python
cmake --build /work/build-py

echo "=== extension ==="
find /work/build-py/bindings -name "*.so" -printf "%p (%s bytes)\n"

echo "=== smoke test ==="
PYTHONPATH=/work/bindings/python /opt/venv/bin/python /work/bindings/tests/smoke_qmn.py

echo "=== qtmonaco parity test (build tree) ==="
PYTHONPATH=/work/bindings/python:/work/build-py/bindings \
  /opt/venv/bin/python /work/bindings/tests/parity_monaco.py
'
