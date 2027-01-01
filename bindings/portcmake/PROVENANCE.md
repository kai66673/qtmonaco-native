# portcmake - synthesized CMake configs for the port profiles (GATE 8 CAR L67)

The PySide6 6.7.x wheels ship NO CMake package files at all (measured:
zero .cmake anywhere under site-packages/PySide6, site-packages/shiboken6
or site-packages/shiboken6_generator), while the shipped 6.12 wheels carry
PySide6/lib/cmake/... These three Config files reproduce, minimally, the
targets and variables bindings/CMakeLists.txt uses:

  Shiboken6::libshiboken          (+ SHIBOKEN_PYTHON_EXTENSION_SUFFIX,
                                   SHIBOKEN_PYTHON_INCLUDE_DIRS, abi3
                                   Py_LIMITED_API on the interface)
  Shiboken6::shiboken6            (the generator IMPORTED executable)
  shiboken_generator_create_binding()  (the macro)
  PySide6::pyside6

Shiboken6ToolsMacros.cmake is the INSTALLED 6.12 macro copied byte-for-byte
(copyright the PySide project, MIT-like as everywhere) - it is version-
agnostic: it only touches the targets and variables above, all of which
these configs define, so the same file also serves the future Windows port.

bindings/port_pins.py copies these files into the port build's copy as
portcmake/lib/cmake/<Package>/<Package>Config.cmake (the lib/cmake/ shape
is what find_package actually searches - measured at CAR L67), with
__SITE_PACKAGES__ and __PY_INCLUDE__ substituted for the live venv paths
(port_pins runs INSIDE the target venv), and inserts portcmake at the
front of CMAKE_PREFIX_PATH in the copy's bindings/CMakeLists.txt.

THE WIN32 BRANCHES (CAR WIN, machine WIN-1): the 6.7.x win_amd64 wheels
carry no .cmake files either (measured from the PyPI wheels), but they
DO carry MSVC import libs - shiboken6/shiboken6.abi3.lib + .dll and
PySide6/pyside6.abi3.lib + .dll (no versioned names: Windows has no
SONAMEs, the ~= pin is the pairing law there, recorded WEAKER than
Linux). The same Config files branch on WIN32; the driver for that
side is bindings/port_windows.py (the Windows twin of --wheel-port67,
minus auditwheel - no Windows half, nothing vendored).
