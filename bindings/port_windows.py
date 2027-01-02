#!/usr/bin/env python3
"""GATE 8 (CAR WIN, machine WIN-1): build + prove the Windows wheel of the
6.7.3 port profile, on a Windows host (GitHub CI's windows runner is the
machine the owner chose at CAR L67's run: the PREBUILT wheel).

The Windows twin of `build_in_container.sh --wheel-port67`, with the
differences the CAR WIN opening NAMED before code:
  * NO auditwheel - there is no Windows half, and nothing is vendored to
    repair; the wheel ships exactly as built, and the runtime pairing
    with PySide6 6.7.3 is held by the `~=6.7.0` pin (no versioned
    SONAMEs on Windows - honestly weaker than the Linux law).
  * The CI checkout IS the disposable copy the mutation law asks for -
    port_pins.py patches it IN PLACE (a runner checkout never carries a
    human's uncommitted work).

Run from the repo root, in a venv that carries ONLY PySide6-Essentials
+ shiboken6_generator at the pin (plus scikit-build-core/ninja/cmake):
  python bindings/port_windows.py --qt-dir <Qt673-root>
Exit nonzero at the first failed leg.
"""
import argparse
import glob
import os
import shutil
import subprocess
import sys
import sysconfig
import tarfile
import tempfile
import urllib.request
import zipfile
from pathlib import Path


# THE PARSE MUST EAT THE ERA IT SHIPS WITH (CAR WIN third finding,
# corrected twice against the real runner logs - the full record is
# PLAN's WIN-1 findings block):
#   (1) WRONG, corrected 2027-01-02: "the generator's always-on
#       -fdelayed-template-parsing makes the MSVC-STL static_asserts
#       fire at parse time". The cancel flag reached the parse command
#       line (visible in the log's cmd[...] line) and the wall did NOT
#       change. The flag is gone.
#   (2) THE WALL, read off the failing lines: the runner's MSVC
#       (VS 17.14, STL 14.44.35207) added conformance asserts INSIDE
#       the standard headers - non-dependent static_assert(false)
#       wordings (N4950 declval / N4971 variant+tuple / N4993
#       optional). Microsoft's own frontend tolerates them; the 2023
#       libclang inside the 6.7.3 generator rejects them at parse
#       time. 6.7.3 wheels were built against headers WITHOUT them:
#       measured 0 wording hits in microsoft/STL tag vs-2022-17.6,
#       62 in vs-2022-17.14. Fix: shadow the auto-detected MSVC
#       include chain with that era's stl/inc (user -I always precede
#       the system dirs clang probes). The image name never pinned
#       this - clang probes the newest installed toolset regardless -
#       so the pin moves to the header set the PARSE reads.
STL_ERA_TAG = "vs-2022-17.6"


def stl_era_inc(repo: Path) -> Path:
    root = repo / "_stl67"
    inc = next(iter(root.glob("*/stl/inc")), None) if root.exists() else None
    if inc is None:
        url = (f"https://github.com/microsoft/STL/archive/refs/tags/"
               f"{STL_ERA_TAG}.tar.gz")
        tar = root.with_suffix(".tar.gz")
        tar.parent.mkdir(exist_ok=True)
        urllib.request.urlretrieve(url, tar)
        with tarfile.open(tar) as tf:
            tf.extractall(root)
        inc = next(iter(root.glob("*/stl/inc")), None)
    if inc is None or not (inc / "variant").exists():
        raise SystemExit(f"FATAL: STL era headers ({STL_ERA_TAG}) missing "
                         f"under {root} - the era shadow never landed")
    # THE ERA GUARD: the pin is only real if the fetched headers lack
    # the exact wordings that broke the 14.44 parse. A retag to a newer
    # era SHOUTS here instead of reintroducing the silent wall.
    for h in ("variant", "tuple", "optional", "type_traits"):
        text = (inc / h).read_text(encoding="utf-8", errors="replace")
        if any(w in text for w in ("N4971", "N4950", "N4993")):
            raise SystemExit(f"FATAL: STL <{h}> of {STL_ERA_TAG} carries "
                             "the conformance-assert wording - the era "
                             "pin lost its teeth")
    return inc


def py_libs_dir() -> Path:
    """THE NINTH FINDING (run c82ae9a, 2027-01-02): find_package(Python ...
    Development.Module) SUCCEEDED on the Windows runner while the guard read
    Python3_LIBRARIES as NOTFOUND - a documented REQUIRED_VAR for that
    component on Windows (Support.cread 4.5.2 lines 1680/3041-3043), yet the
    find still passed without a usable import lib. Third different FindPython
    face in three readings (Module==Python alias, singular-vs-plural naming,
    this one), so the CMake-side variable is NOT a trustworthy carrier of
    this fact. THE INTERPRETER IS: the MSVC import libs sit in
    <base_prefix>/libs next to the interpreter (python.org layout, measured
    on the runner's class of toolcache install), and pyconfig.h's embedded
    linker directive names the python3.lib stub by bare name - so the
    DRIVER names the dir and checks the stub by fact, and the CMake-side
    guard refuses when either is absent."""
    d = Path(sys.base_prefix) / "libs"
    if not d.is_dir():
        raise SystemExit(f"FATAL: interpreter import-lib dir missing: {d}")
    if not (d / "python3.lib").exists():
        raise SystemExit(f"FATAL: python3.lib (the name the pyconfig.h linker "
                         f"directive asks for) missing from {d}")
    return d


def check_wheel_contents(wheel: Path) -> None:
    """THE TENTH FINDING (run 87a1781): the driver READS its own artifact and
    requires the importable spelling before any venv dance - the silent-zero
    law spent on the wheel itself. Windows' import matcher knows only plain
    '.pyd' plus its own tagged suffix (dynload_win.c): a '_qmn.abi3.pyd'
    inside the wheel would install perfectly and stay unimportable, and the
    smoke step alone would name it only after a full venv setup. Print every
    entry (a witness for the next tail), then require exactly '_qmn.pyd' at
    the wheel root."""
    with zipfile.ZipFile(wheel) as z:
        infos = z.infolist()
    print("wheel contents:")
    for i in infos:
        print(f"    {i.filename}  {i.file_size}")
    ext = [i.filename for i in infos
           if Path(i.filename).name.startswith("_qmn")
           and Path(i.filename).suffix in (".pyd", ".dll")]
    if ext != ["_qmn.pyd"]:
        raise SystemExit(
            "FATAL: the wheel must carry the extension as '_qmn.pyd' at the "
            f"root (Windows knows no '.abi3' suffix); found {ext}")


def sh(args, cwd=None, env=None):
    print("+", " ".join(str(a) for a in args))
    subprocess.run([str(a) for a in args], cwd=cwd, env=env, check=True)


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--qt-dir", required=True,
                    help="unpacked Qt 6.7.3 (MSVC x86_64) root, or its parent")
    ap.add_argument("--pin", default="6.7.3")
    ap.add_argument("--tag", default="qt67")
    args = ap.parse_args()

    repo = Path(__file__).resolve().parent.parent

    import PySide6
    if PySide6.__version__ != args.pin:
        raise SystemExit(f"FATAL: this venv carries PySide6 "
                         f"{PySide6.__version__}; the port wants {args.pin}")

    # The mirror archive's root may nest (the L67 lesson: the 6.7.3 line's
    # archives carry their own paths). THE WINDOWS RUN'S FIRST FINDING:
    # the 6.7.3 win64 archive nests TWO levels - <ver>/msvc2019_64/ - and
    # the root is the dir that CONTAINS lib/cmake/Qt6, so from the config
    # file it is parents[3] (Qt6 -> cmake -> lib -> ROOT). The first run
    # read parents[2] and handed the generator a `.../lib` root, whose
    # `lib/include` does not exist - QElapsedTimer file not found.
    qt = Path(args.qt_dir)
    if not (qt / "lib" / "cmake" / "Qt6" / "Qt6Config.cmake").exists():
        cands = list(qt.glob("*/lib/cmake/Qt6/Qt6Config.cmake"))
        cands += list(qt.glob("*/*/lib/cmake/Qt6/Qt6Config.cmake"))
        if not cands:
            raise SystemExit(f"FATAL: no lib/cmake/Qt6/Qt6Config.cmake under {qt}")
        qt = cands[0].parents[3]
    print(f"Qt root: {qt}")
    for probe in ("include/QtCore/qelapsedtimer.h",):
        if not (qt / probe).exists():
            raise SystemExit(f"FATAL: Qt root {qt} has no {probe} - the "
                             "nesting walk landed in the wrong dir")

    sp = Path(sysconfig.get_paths()["purelib"])
    headers = ["src/view/CodeEditor.hpp", "src/view/CodeEditorOptions.hpp",
               "src/view/CodeDocument.hpp", "src/view/CodeEditorTheme.hpp",
               "src/glue/LspHub.hpp", "src/glue/ProjectSession.hpp",
               "src/glue/DapHub.hpp", "src/diff/LineDiff.hpp",
               "src/diff/WordDiff.hpp"]

    # 1. THE GENERATOR FIRST - its own file list is the truth for the
    #    hand-written TU block (the 1.7.0 silent-drift guard; on this
    #    generator family the set may differ from the Linux 6.7 one too).
    gen = repo / "_gen67"
    shutil.rmtree(gen, ignore_errors=True)
    gen.mkdir()
    exe = sp / "shiboken6_generator" / ("shiboken6.exe" if os.name == "nt"
                                        else "shiboken6")
    # THE ERA SHADOW (Windows only - the Linux pipeline reads libstdc++
    # headers, which carry none of these asserts; the control that
    # proves it: emulating --compiler=msvc on Linux does NOT reproduce
    # the wall). User -I dirs precede every auto-detected MSVC/SDK
    # system dir, so <variant>/<tuple>/<optional>/<type_traits> all
    # resolve to the era set; vcruntime/ucrt stay the runner's own.
    #
    # THE SIXTH FINDING (run 19155ee, 2027-01-02): THIS pre-pass is NOT
    # the only generator run - bindings/CMakeLists.txt runs the SAME
    # shiboken again INSIDE the wheel build (the custom "Generating
    # bindings for _qmn" step), and that second parse carried NO era
    # shadow, so it died on MSVC 14.44's <variant>/<tuple> N4971
    # asserts while every library layer compiled clean. The era must
    # ride BOTH parses: the pre-pass gets -I here, the in-build run
    # gets it via CMAKE_ARGS -DQMN_ERA_STL_INC=... (port_pins.py's
    # patch_port_cmake wires that option into the copy's SHIBOKEN
    # include list). Linux leaves the option unset - the if() there is
    # a no-op and the Linux parse was always fine (libstdc++).
    era_includes = []
    era_inc = None
    py_libs = None
    if os.name == "nt":
        era_inc = stl_era_inc(repo)
        era_includes = [f"-I{era_inc}"]
        py_libs = py_libs_dir()
    # THE BUILTIN-HEADER WARNING STAYS, LOUD AND NAMED - UNTOUCHED ON
    # PURPOSE. Try #1 (d49fbad, 2027-01-02) pointed it at the image's
    # LLVM and THAT WAS ITS OWN WALL: the image ships LLVM 20, and its
    # builtin headers (uintrintrin.h, raointintrin.h, mmintrin.h ...)
    # reference `__builtin_ia32_*` identifiers the 2023 libclang inside
    # the 6.7.3 generator does not have - the parse died at the error
    # limit ON CLANG'S OWN HEADERS. THE ERA CUTS BOTH WAYS: too-new
    # STL headers broke the parse (fixed by the shadow above), too-new
    # BUILTIN headers break it exactly as hard - and the Linux pipeline
    # gets its builtins from the image's era-matched system LLVM, which
    # is why the warning never appears there. WHY LEAVING IT IS THE
    # PROVEN FACE: run d495c18 (no builtins dir) parsed the SAME chain
    # cwchar -> wchar.h -> <intrin.h> - resolving to MSVC's OWN intrin
    # set from VC 14.44 - and its only errors were the STL asserts; the
    # intrin chain was silent. (Linux audit 2027-01-02: the 6.7.3
    # shiboken wheel carries NO clang resource headers either -
    # site-packages holds none - the Linux silence is the system
    # llvm-config answering, not the wheel.)
    sh([exe,
        "--generator-set=shiboken",
        "--enable-parent-ctor-heuristic",
        "--enable-return-value-heuristic",
        "--use-isnull-as-nb_nonzero",
        "--avoid-protected-hack",
        "--enable-pyside-extensions",
        *era_includes,
        f"-I{repo / 'bindings'}", f"-T{repo / 'bindings'}",
        f"-I{qt / 'include'}", f"-I{qt / 'include/QtWidgets'}",
        f"-I{qt / 'include/QtGui'}", f"-I{qt / 'include/QtCore'}",
        f"-I{repo / 'src'}",
        f"-T{sp / 'PySide6/typesystems'}",
        f"--output-directory={gen}",
        *[repo / h for h in headers],
        repo / "bindings/typesystem_qmn.xml"])
    # WHERE THE REJECTED LOG ACTUALLY LANDS (measured on the real 6.7
    # generator): shiboken writes mjb_rejected_functions.log into the
    # CURRENT DIRECTORY, not the --output-directory - the first probe
    # of this reading printed "0" from a path that never existed, the
    # silent-zero class this gate refuses. Search both, name the winner.
    cands = [Path.cwd() / "mjb_rejected_functions.log",
             gen / "mjb_rejected_functions.log",
             gen / "_qmn" / "mjb_rejected_functions.log"]
    rej = next((c for c in cands if c.exists()), None)
    n = len(rej.read_text().splitlines()) if rej else 0
    print(f"=== {args.pin} generator done; rejected-function lines: {n} "
          f"({rej if rej else 'NO LOG FOUND - read failed, not empty'}) ===")

    # 2. Patch the checkout IN PLACE (the CI copy; repo literals on a dev
    #    machine stay untouched - never run this driver in a working tree).
    sh([sys.executable, repo / "bindings/port_pins.py",
        repo, "6.12", args.pin, args.tag, "--regen-list", gen])

    # 3. The wheel itself. Qt must be findable by the configure step.
    env = dict(os.environ)
    prefix = str(qt)
    if env.get("CMAKE_PREFIX_PATH"):
        prefix += os.pathsep + env["CMAKE_PREFIX_PATH"]
    env["CMAKE_PREFIX_PATH"] = prefix
    defs = []
    if era_inc is not None:
        # the SECOND parse (see the era block above): scikit-build-core
        # passes CMAKE_ARGS through to the configure step - measured at
        # the installed 1.2.1 source: the env var is shlex-split (SPACE-
        # separated, and a backslash path would be mangled by shlex -
        # hence as_posix()), and only CMAKE_BUILD_TYPE/CMAKE_INSTALL_PREFIX
        # defines are filtered out; an arbitrary -D passes through.
        defs.append(f"-DQMN_ERA_STL_INC={era_inc.as_posix()}")
    if py_libs is not None:
        # THE NINTH FINDING (run c82ae9a): the MSVC python libs dir rides
        # from the interpreter's own layout (py_libs_dir), NOT from
        # FindPython's variable - the runner proved find_package(Python)
        # can pass with that variable carrying NOTFOUND. Quotes survive
        # the shlex-split if a toolcache path ever carries spaces.
        defs.append(f'-DQMN_PY_LIBS_DIR="{py_libs.as_posix()}"')
    if defs:
        prior = os.environ.get("CMAKE_ARGS", "").strip()
        joined = " ".join(defs)
        env["CMAKE_ARGS"] = f"{joined} {prior}" if prior else joined
    dist = repo / "dist" / args.tag
    dist.mkdir(parents=True, exist_ok=True)
    for old in glob.glob(str(dist / "*.whl")):
        os.remove(old)
    sh([sys.executable, "-m", "pip", "wheel", "--no-build-isolation",
        "--no-deps", "-w", dist, repo], env=env)
    wheels = glob.glob(str(dist / "qmn_native-*.whl"))
    if len(wheels) != 1:
        raise SystemExit(f"FATAL: expected one built wheel, got {wheels}")
    wheel = wheels[0]
    print(f"built wheel: {wheel}")
    for need in (f"cp310-abi3", f"+{args.tag}", "win_amd64"):
        if need not in os.path.basename(wheel):
            raise SystemExit(f"FATAL: wheel tag lost {need!r}: {wheel}")
    check_wheel_contents(wheel)

    # 4. NO auditwheel here - the opening's named absence, stated LOUDLY
    #    so a Linux reader does not wonder where the repair step went.
    print("=== auditwheel: NO Windows half - the wheel ships as built ===")

    # 5. The consumer venv: ONLY PySide6 at the pin + this wheel.
    venv = repo / "_smokevenv"
    shutil.rmtree(venv, ignore_errors=True)
    sh([sys.executable, "-m", "venv", venv])
    vpy = venv / ("Scripts/python.exe" if os.name == "nt" else "bin/python")
    probe = subprocess.run([str(vpy), "-c", "import qmn"],
                           capture_output=True)
    if probe.returncode == 0:
        raise SystemExit("FATAL: qmn importable from the bare venv; refusing")
    sh([vpy, "-m", "pip", "install", "--no-cache-dir",
        f"PySide6-Essentials=={args.pin}"])
    sh([vpy, "-m", "pip", "install", "--no-cache-dir", "--force-reinstall",
        "--no-deps", wheel])

    # 6. The witnesses, from a scratch cwd with the repo OFF sys.path.
    work = Path(tempfile.mkdtemp(prefix="qmnwitness_"))
    env = dict(os.environ, QT_QPA_PLATFORM="offscreen")
    for script in ("smoke_wheel.py", "parity_monaco.py"):
        print(f"=== {script} against the installed {args.pin} wheel ===")
        sh([vpy, repo / "bindings/tests" / script], cwd=work, env=env)
    print(f"=== consumer_port_check.py against the installed {args.pin} wheel ===")
    sh([vpy, repo / "bindings/tests/consumer_port_check.py", args.pin],
       cwd=work, env=env)

    print(f"\nWIN-1 GREEN: {wheel}")


if __name__ == "__main__":
    main()
