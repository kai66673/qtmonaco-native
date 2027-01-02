#!/usr/bin/env python3
"""GATE 8 (CAR L67): rewrite the packaging pins of a COPY of the repo for a
port-profile wheel (e.g. PySide6/Qt 6.7.3), and - with --regen-list -
rewrite the hand-written `_generated` TU list of bindings/CMakeLists.txt
from the generator's OWN file list.

Why a copy: the repo's own literals are the shipped 6.12 line (the two
version pins, the ~= runtime dep, the auditwheel-exclude SONAMEs); a port
build must not move them (GATE 8's opening law: "the 6.7 wheel is built
from a COPY, the repo pins stay 6.12" - the mutation-harness law paid
twice in GATE 6/7: mutate copies, never the tree with the work in it).

Why --regen-list exists: the hand-written TU list is correct for the 6.8+
generators (smart enums ride inside the owner class's TU - the I5
record); a 6.7 generator may emit a different set, and a wrong list is
the 1.7.0 silent-drift class (configures clean, compiles nothing, dies
at import with an undefined symbol). The generator's own output is the
truth; the diff against the written list is PRINTED, never swallowed.

Usage:
  port_pins.py <copy_dir> <from_series> <to_pin> <tag> [--regen-list <gen_dir>]
e.g.
  port_pins.py /tmp/port67 6.12 6.7.3 qt67 --regen-list /tmp/gen67

Every replacement asserts its exact hit count - a silent zero is the
class of nothing this project refuses. Exit nonzero on any miss.
"""

import re
import sys
from pathlib import Path


def replace_exactly(text: str, old: str, new: str, count: int, what: str) -> str:
    found = text.count(old)
    if found != count:
        raise SystemExit(f"FATAL: {what}: expected {count} occurrence(s) of "
                         f"{old!r}, found {found}")
    return text.replace(old, new)


def patch_cmake_floor(copy_dir: Path, from_series: str, to_pin: str) -> None:
    """bindings/CMakeLists.txt carries find_package(Qt6 6.12 ...) - the
    floor matching the shipped PySide6's Qt. The root project's floor is
    6.6 (unchanged); only the bindings copy re-pins to the port series.
    (Found at the CAR L67 opening audit: the wheel build would die in
    configure on 6.7.3 headers without this.)"""
    path = copy_dir / "bindings" / "CMakeLists.txt"
    text = path.read_text()
    to_series = ".".join(to_pin.split(".")[:2])
    text = replace_exactly(
        text, f"find_package(Qt6 {from_series} REQUIRED",
        f"find_package(Qt6 {to_series} REQUIRED", 1, "bindings Qt floor")
    path.write_text(text)
    print(f"bindings/CMakeLists.txt Qt floor: {from_series} -> {to_series}")


def patch_port_cmake(copy_dir: Path, from_series: str, to_pin: str) -> None:
    """THE 6.7.x FACT THAT DECIDED THIS (measured at CAR L67): the
    PySide6/shiboken6/shiboken6_generator 6.7.x wheels ship ZERO CMake
    package files (the 6.12 wheels carry lib/cmake/...) - find_package
    dies in configure. The repo's bindings/portcmake/ templates are the
    minimal synthesized configs (targets + the two SHIBOKEN_* variables
    + PYSIDE_TYPESYSTEMS + the 6.12 macro copied byte-for-byte); copy
    them into <copy>/portcmake/cmake/<Package>/ with the live venv paths
    substituted, and make the copy's bindings/CMakeLists.txt find them.

    The 6.7.x include layout also differs: PySide6/include/QtCore, not
    the include/PySide6/QtCore nesting the shipped CMakeLists uses -
    rewrite the three sites in the copy (never in the repo)."""
    import sysconfig

    to_series = ".".join(to_pin.split(".")[:2])
    site_packages = Path(sysconfig.get_paths()["purelib"])
    py_include = Path(sysconfig.get_paths()["include"])

    templates = copy_dir / "bindings" / "portcmake"
    # find_package searches <prefix>/lib*/cmake/<Name>*/ - a bare
    # <prefix>/cmake/<Name> is NOT on that list (measured: the first
    # --wheel-port67 configure still missed the synthesized files).
    dest_root = copy_dir / "portcmake" / "lib" / "cmake"
    copied = 0
    # THE WINDOWS RUN'S FOURTH FINDING (the run past the clean parse):
    # str() of a Windows path embeds BACKSLASHES into the synthesized
    # .cmake text, and CMake reads "C:\hostedtoolcache" as an invalid
    # escape ('\h') - configure died in Shiboken6Config. as_posix() is
    # the ONE spelling that is safe on both platforms: CMake accepts
    # forward slashes on Windows everywhere.
    sp_text = site_packages.as_posix()
    inc_text = py_include.as_posix()
    # THE GUARD RIDES THE SUBSTITUTED VALUES, NOT THE WHOLE TEXT - the
    # first version scanned the finished file and died on Linux against
    # the 6.12 macro's own REGEX ("\\.framework"), a legitimate
    # backslash that is not a path (caught by the local Linux
    # re-verification BEFORE any CI run; recorded because a guard that
    # fires on clean input is the vacuous-control class, spent here on
    # its author). The substitution values are the only place a
    # backslash path can enter.
    for name, val in (("site-packages", sp_text), ("py-include", inc_text)):
        if "\\" in val:
            raise SystemExit(f"FATAL: {name} path carries backslashes into "
                             "the synthesized .cmake - CMake would read it "
                             "as an escape; as_posix() was bypassed")
    for src in templates.rglob("*.cmake"):
        text = src.read_text()
        text = text.replace("__SITE_PACKAGES__", sp_text)
        text = text.replace("__PY_INCLUDE__", inc_text)
        # The versioned .so names follow the pin series (6.7 -> .so.6.7).
        text = text.replace(".abi3.so.6.7", f".abi3.so.{to_series}")  # template default
        dest = dest_root / src.parent.name / src.name
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_text(text)
        copied += 1

    path = copy_dir / "bindings" / "CMakeLists.txt"
    text = path.read_text()
    anchor = ('foreach(_wheel PySide6 shiboken6 shiboken6_generator)\n'
              '    list(APPEND CMAKE_PREFIX_PATH "${QMN_SITE_PACKAGE}/${_wheel}")\n'
              'endforeach()')
    text = replace_exactly(
        text, anchor,
        anchor + '\n\n# [port profile] the 6.7.x wheels carry NO CMake configs - use the\n'
                 '# synthesized ones (bindings/portcmake templates, port_pins.py copied them\n'
                 '# to portcmake/cmake/).\n'
                 'list(INSERT CMAKE_PREFIX_PATH 0 "${PROJECT_SOURCE_DIR}/portcmake")',
        1, "CMAKE_PREFIX_PATH insertion anchor")
    # Include-layout rewrites (longest sites first, so the -I prefix does
    # not eat the QtCore/QtGui ones).
    text = replace_exactly(
        text, '"${QMN_SITE_PACKAGE}/PySide6/include/PySide6/QtCore"',
        '"${QMN_SITE_PACKAGE}/PySide6/include/QtCore"', 1, "QtCore include")
    text = replace_exactly(
        text, '"${QMN_SITE_PACKAGE}/PySide6/include/PySide6/QtGui"',
        '"${QMN_SITE_PACKAGE}/PySide6/include/QtGui"', 1, "QtGui include")
    text = replace_exactly(
        text, "-I${QMN_SITE_PACKAGE}/PySide6/include/PySide6",
        "-I${QMN_SITE_PACKAGE}/PySide6/include", 1, "PySide6 -I extra option")
    # THE SIXTH FINDING (CAR WIN run 19155ee, 2027-01-02): the wheel
    # build runs the SAME shiboken AGAIN as a custom step INSIDE the
    # build, and that SECOND parse carried no era shadow - it died on
    # MSVC 14.44's <variant>/<tuple> N4971 asserts while every library
    # layer had compiled clean. The era rides both parses: the Windows
    # driver hands the path through CMAKE_ARGS -DQMN_ERA_STL_INC=...,
    # and the block below feeds it into the generator's -I list. The
    # option is unset on Linux (libstdc++ carries no such asserts),
    # where the if() is inert and the codegen command is unchanged.
    text = replace_exactly(
        text,
        'endforeach()\n\nshiboken_generator_create_binding(',
        'endforeach()\n\n'
        '# [port profile] the in-build generator parse needs the era-matched\n'
        '# STL set too, or it dies on the newer MSVC STL conformance asserts\n'
        '# (CAR WIN 19155ee). Set by the Windows driver via CMAKE_ARGS;\n'
        '# unset means no era shadow is needed on this platform.\n'
        'set(QMN_ERA_STL_INC "" CACHE PATH\n'
        '    "era-matched STL include dir for the in-build generator parse")\n'
        'if(QMN_ERA_STL_INC)\n'
        '    if(NOT EXISTS "${QMN_ERA_STL_INC}")\n'
        '        message(FATAL_ERROR "QMN_ERA_STL_INC is set but does not "\n'
        '            "exist: ${QMN_ERA_STL_INC}")\n'
        '    endif()\n'
        '    list(APPEND _qmn_qt_incs "-I${QMN_ERA_STL_INC}")\n'
        'endif()\n\n'
        'shiboken_generator_create_binding(',
        1, "in-build era shadow wiring")
    # THE SEVENTH FINDING (CAR WIN, run 0338a7e, 2027-01-02): every library
    # layer AND the whole wrapper compiled clean under MSVC, and the link of
    # _qmn.abi3.pyd died with LNK1104 naming the BARE name 'python3.lib'.
    # The mechanism is CPython's own header: PC/pyconfig.h line 280 (read at
    # tag v3.11.9) embeds a linker DIRECTIVE into every TU that includes
    # Python.h outside Py_BUILD_CORE - and when Py_LIMITED_API is set (our
    # portcmake configs carry it, the wheel is honest abi3) the directive is
    # '#pragma comment(lib,"python3.lib")' - a bare NAME. link.exe resolves
    # directive names through /LIBPATH search dirs only; FindPython brings
    # python311.lib by FULL path (which does not answer a python3.lib
    # directive), and the toolcache interpreter's libs\ dir is in no search
    # path. THE FIX: hand the linker that dir - FindPython already knows it,
    # it is the directory of the Python3_LIBRARY it located (Development.
    # Module requires the LIBRARY artifact on Windows, read at Support.cmake
    # lines 1672-1675). Unset/absent library on a WIN32 configure refuses by
    # NAME; on Linux the whole block is untaken and unparsed, so the shipped
    # pipeline cannot be moved by it.
    text = replace_exactly(
        text,
        "set_target_properties(_qmn PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)",
        "set_target_properties(_qmn PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)\n\n"
        "# [port profile] CAR WIN finding 7: CPython pyconfig.h embeds a bare-"
        "name\n"
        "# linker directive (python3.lib) when Py_LIMITED_API is set; point the\n"
        "# linker at the interpreter libs dir FindPython already found.\n"
        "# THE EIGHTH FINDING (run 6ca51ef): the first shape read the WRONG\n"
        "# variable (Python3_LIBRARY singular - FindPython never defines it);\n"
        "# THE NINTH (run c82ae9a): the right variable is no guarantee either -\n"
        "# find_package(Python ... Development.Module) PASSED on the runner\n"
        "# while Python3_LIBRARIES carried NOTFOUND (Support.cmake 4.5.2 makes\n"
        "# it a REQUIRED_VAR for that component on Windows, lines 1680 and\n"
        "# 3041-3043, and the find still succeeded without an import lib).\n"
        "# Three different FindPython faces in three readings - the CMake-side\n"
        "# variable is NOT a trustworthy carrier. THE FACT NOW RIDES FROM THE\n"
        "# INTERPRETER: the driver checks <base_prefix>/libs and its stub\n"
        "# python3.lib (the bare name pyconfig.h's pragma asks for) and hands\n"
        "# the dir through CMAKE_ARGS -DQMN_PY_LIBS_DIR=... Both absences\n"
        "# refuse by NAME (unset option / missing stub). Untaken and unparsed\n"
        "# on Linux, so the shipped pipeline cannot move.\n"
        "if(WIN32)\n"
        "    set(QMN_PY_LIBS_DIR \"\" CACHE PATH\n"
        "        \"dir holding the MSVC python import libs (driver-set)\")\n"
        "    if(NOT QMN_PY_LIBS_DIR)\n"
        "        message(FATAL_ERROR \"WIN32 port build: QMN_PY_LIBS_DIR is not \"\n"
        "            \"set - the driver must hand it the interpreter libs dir\")\n"
        "    endif()\n"
        "    if(NOT EXISTS \"${QMN_PY_LIBS_DIR}/python3.lib\")\n"
        "        message(FATAL_ERROR \"python3.lib, the name the pyconfig.h \"\n"
        "            \"linker directive asks for, is not in ${QMN_PY_LIBS_DIR}\")\n"
        "    endif()\n"
        "    target_link_directories(_qmn PRIVATE \"${QMN_PY_LIBS_DIR}\")\n"
        "    # THE TENTH FINDING (run 87a1781): the wheel BUILT, linked and\n"
        "    # installed clean - the clean venv then died on `import _qmn`:\n"
        "    # Windows' import matcher knows ONLY the plain '.pyd' suffix plus\n"
        "    # the consuming interpreter's own tagged suffix (CPython\n"
        "    # dynload_win.c _PyImport_DynLoadFiletab = PYD_TAGGED_SUFFIX +\n"
        "    # '.pyd'); there is NO '.abi3' suffix on Windows at all, while\n"
        "    # Linux HAS '.abi3.so' (dynload_shlib.c) - which is why the shipped\n"
        "    # pipeline has always been right naming the artifact _qmn.abi3.so.\n"
        "    # The macro's OUTPUT_NAME '_qmn.abi3' + SUFFIX '.pyd' spells\n"
        "    # '_qmn.abi3.pyd', a file the finder can never match to module\n"
        "    # _qmn. Measured witnesses: the real PySide6 6.7.3 win_amd64 wheel\n"
        "    # spells its modules bare (Shiboken.pyd, QtWidgets.pyd - no infix),\n"
        "    # and our Linux wheel carries _qmn.abi3.so (7 422 568 B) fine.\n"
        "    # Drop the infix on Windows ONLY; the import symbol (PyInit__qmn,\n"
        "    # from the typesystem package name) is not the file name and does\n"
        "    # not move.\n"
        "    set_target_properties(_qmn PROPERTIES OUTPUT_NAME \"_qmn\")\n"
        "endif()",
        1, "MSVC python libs search dir")
    path.write_text(text)
    print(f"portcmake: {copied} config files synthesized under portcmake/cmake/, "
          "CMAKE_PREFIX_PATH + include-layout sites patched in the copy")


def patch_root_cmake(copy_dir: Path) -> None:
    """THE 6.7.x C++ FACT FROM THE FIRST PORT COMPILE (measured, CAR L67):
    every LIBRARY TU (core/view/glue/diff/search/fuzzy/protocol/lsp/dap)
    compiles clean against Qt 6.7.3 - the ONE incompatibility is in TEST
    code: tst_codeeditor.cpp builds QDragEnterEvent/QDragMoveEvent with
    the QPointF ctor that the shipped Qt 6.12 offers; 6.7.3's header
    (read in the image) gives those two classes ONLY the QPoint ctor
    (its QDropEvent base is already QPointF - the drag subclasses lag).
    A wheel ships no test binaries and the port's witnesses are smoke +
    parity, so the COPY's tests/ subdir is dropped from the port build;
    the repo keeps its tests, and the Qt-6.12-only test ctor is recorded
    in PLAN as a named absence a future test-portability car can fix."""
    path = copy_dir / "CMakeLists.txt"
    text = path.read_text()
    text = replace_exactly(
        text, "add_subdirectory(tests)",
        "# [port profile] tests dropped from the wheel build: no test binary\n"
        "# ships in a wheel, and tst_codeeditor uses the Qt-6.12-only QPointF\n"
        "# drag-event ctors (6.7.3 has QPoint only) - see PLAN's CAR L67 record.\n"
        "# add_subdirectory(tests)",
        1, "tests subdirectory")
    path.write_text(text)
    print("root CMakeLists patched: tests/ dropped from the port build")


def patch_pyproject(copy_dir: Path, from_series: str, to_pin: str, tag: str) -> None:
    path = copy_dir / "pyproject.toml"
    text = path.read_text()
    to_series = ".".join(to_pin.split(".")[:2])  # 6.7.3 -> 6.7

    # 1. build-time pins (build-system.requires), one occurrence each.
    text = replace_exactly(
        text, f'"PySide6-Essentials=={from_series}.0"',
        f'"PySide6-Essentials=={to_pin}"', 1, "build pin PySide6")
    text = replace_exactly(
        text, f'"shiboken6_generator=={from_series}.0"',
        f'"shiboken6_generator=={to_pin}"', 1, "build pin generator")

    # 2. runtime dep: the ~= series floor follows the pin's series.
    text = replace_exactly(
        text, f'"PySide6-Essentials~={from_series}.0"',
        f'"PySide6-Essentials~={to_series}.0"', 1, "runtime dep")

    # 3. wheel identity: PEP 440 local version. Two wheels for the same
    #    version and different PySide6 series IS the 1.8.0/1.9.0 artifact-
    #    ambiguity class; the local segment names the artifact.
    m = re.search(r'^version = "([^"]+)"', text, re.M)
    if not m:
        raise SystemExit("FATAL: no project version literal in pyproject.toml")
    base = m.group(1)
    if "+" in base:
        raise SystemExit(f"FATAL: version {base!r} already carries a local "
                         "segment - is this copy already patched?")
    text = replace_exactly(text, f'version = "{base}"',
                           f'version = "{base}+{tag}"', 1, "version literal")

    # 4. the auditwheel-exclude pyside/shiboken SONAMEs - the string lives
    #    in TWO places of pyproject (the DT_NEEDED comment and the
    #    repair_command mirror list; found-2 was measured at the first
    #    CAR L67 run). Rewriting both keeps the copy's prose true too.
    text = replace_exactly(
        text, f"libpyside6.abi3.so.{from_series}", f"libpyside6.abi3.so.{to_series}",
        2, "exclude pyside SONAME")
    text = replace_exactly(
        text, f"libshiboken6.abi3.so.{from_series}", f"libshiboken6.abi3.so.{to_series}",
        2, "exclude shiboken SONAME")

    path.write_text(text)
    print(f"pyproject patched: pins -> {to_pin}, runtime ~= {to_series}.0, "
          f"version {base}+{tag}, excludes -> .so.{to_series}")


def patch_generated_list(copy_dir: Path, gen_dir: Path) -> None:
    path = copy_dir / "bindings" / "CMakeLists.txt"
    text = path.read_text()
    lines = text.splitlines(keepends=True)
    try:
        start_i = next(i for i, l in enumerate(lines) if l.startswith("set(_generated"))
    except StopIteration:
        raise SystemExit("FATAL: no set(_generated block in bindings/CMakeLists.txt")
    # The block ends at the entry line whose final `"` is followed by ')'
    # - a LINE rule, because the block's own COMMENTS carry parentheses
    # (a balanced-paren scan truncates at the first `)` in a comment -
    # exactly what the first CAR L67 drill caught).
    end_i = next(i for i in range(start_i + 1, len(lines))
                 if lines[i].rstrip().endswith('")'))
    block = "".join(lines[start_i:end_i + 1])

    # What the generator ACTUALLY emitted (this generator's truth). The
    # output nests one level under a directory named after the typesystem
    # package (`_qmn/`) - the same nesting CMake's _gen_dir carries - so
    # the walk is recursive and the BASE NAMES are the flat names the
    # build sees. (Measured at CAR L67: the 6.7 generator nests too.)
    emitted = sorted(p.name for p in gen_dir.rglob("*.cpp"))
    if not emitted:
        raise SystemExit(f"FATAL: no generated .cpp under {gen_dir} - "
                         "the generator step must run before this tool")

    # What the block claims.
    written = re.findall(r'"\$\{_gen_dir\}/([^"]+\.cpp)"', block)

    only_written = sorted(set(written) - set(emitted))
    only_emitted = sorted(set(emitted) - set(written))
    print(f"generated TU list: written {len(written)}, emitted {len(emitted)}")
    if not only_written and not only_emitted:
        print("  identical sets (the 6.7 list matches the written one)")
        return
    for name in only_written:
        print(f"  LISTED BUT NOT EMITTED (the 1.7.0 drift class): {name}")
    for name in only_emitted:
        print(f"  EMITTED BUT NOT LISTED: {name}")

    new_block = ("set(_generated\n"
                 "    # REGENERATED by port_pins.py from the generator's own\n"
                 "    # output for THIS generator version (port profile).\n"
                 + "".join(f'    "${{_gen_dir}}/{name}"\n' for name in emitted).rstrip("\n")
                 + ")\n")
    path.write_text("".join(lines[:start_i]) + new_block
                    + "".join(lines[end_i + 1:]))
    print(f"  bindings/CMakeLists.txt _generated list REWRITTEN "
          f"({len(written)} -> {len(emitted)} entries)")


def main() -> None:
    args = sys.argv[1:]
    if len(args) < 4:
        raise SystemExit(__doc__)
    copy_dir = Path(args[0])
    from_series, to_pin, tag = args[1:4]
    gen_dir = None
    if "--regen-list" in args:
        gen_dir = Path(args[args.index("--regen-list") + 1])
    if not copy_dir.is_dir():
        raise SystemExit(f"FATAL: copy dir {copy_dir} does not exist")
    patch_pyproject(copy_dir, from_series, to_pin, tag)
    patch_cmake_floor(copy_dir, from_series, to_pin)
    patch_port_cmake(copy_dir, from_series, to_pin)
    patch_root_cmake(copy_dir)
    if gen_dir is not None:
        patch_generated_list(copy_dir, gen_dir)


if __name__ == "__main__":
    main()
