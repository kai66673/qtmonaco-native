# Binding build environment for the PySide6/Shiboken6 extension (PLAN.md Phase B).
#
# Why a container at all: the pip shiboken6_generator binary needs libxml2.so.2,
# which Arch no longer ships (Arch moved to libxml2.so.16 with libxml2 2.14; the
# soname change is not ABI-safe, do not symlink it for a real build). RHEL9 - the
# base behind PySide6's own manylinux_2_34 wheels - has libxml2.so.2, and the
# wheel does not bundle libclang, so clang-libs is needed too.
#
# RHEL9 has no Qt6 dev packages, and the PySide6 wheel ships no Qt headers, no
# moc and no Qt6Config.cmake (see AGENTS.md), so a real Qt 6.12.0 - the exact
# version PySide6 6.12.0 bundles - is unpacked under /opt/Qt.
#
# aqtinstall is deliberately NOT used: with Qt >= 6.9 the Linux desktop build is
# a single package (qt.qt6.6120.linux_gcc_64) whose archives live in that
# package's own directory, and aqt 3.3.0 cannot parse it ("The packages
# ['qt_base'] were not found"). The two archives we actually need are downloaded
# directly instead - pinned by version string and checked against the mirror's
# .sha1. Qt 6.12's Linux build being RHEL 9 based also matches manylinux_2_34.
#
# patchelf is not in the RHEL9 base repos, so the PyPI patchelf wheel supplies
# it to auditwheel (Phase F: repair rewrites the extension's RUNPATH); both it
# and auditwheel are baked into /opt/venv because runs execute as --user and
# cannot pip into it.
# libicu-devel is deliberately absent too: Qt wants ICU 73 (bundled in the Qt
# archive, and the PySide6 wheel bundles the same 73), while RHEL9 ships ICU 67 -
# installing -devel would let find_package(ICU) record libicu*.so.67 in the link
# interface, which nothing would satisfy at runtime.
FROM rockylinux:9

# Port-profile pins (GATE 8 CAR L67): the DEFAULTS below are the shipped
# 6.12 line and keep it byte-for-byte; a port build passes the 6.7.3
# values (see build_in_container.sh --wheel-port67). The two layouts
# differ: 6.12's desktop build is one package dir with a RHEL 9.6 base,
# 6.7.3's lives under qt6_673/qt.qt6.673.linux_gcc_64 with a RHEL 8.8
# base (measured 2027-01-01 at the CAR L67 opening). The ICU archive
# name is IDENTICAL for both lines (icu-linux-Rhel8.6-x86_64) - the
# probe found the same file, so it stays a literal.
ARG PYQT_PIN=6.12.0
ARG QTV=6.12.0
ARG QT_REV=6.12.0-0-202609280346
ARG QT_BASE=https://mirror.yandex.ru/mirrors/qt.io/online/qtsdkrepository/linux_x64/desktop/qt6_6120/qt6_6120/qt.qt6.6120.linux_gcc_64
ARG QTBASE_ARCHIVE=qtbase-Linux-RHEL_9_6-GCC-Linux-RHEL_9_6-X86_64

RUN dnf -y install \
        python3.11 python3.11-pip python3.11-devel \
        clang-libs libxslt \
        gcc gcc-c++ make which findutils \
        mesa-libGL mesa-libEGL libxkbcommon libdrm fontconfig freetype dbus-libs \
        libglvnd-devel \
        glib2 zlib libzstd \
        dejavu-sans-mono-fonts \
    && dnf clean all
# dejavu-sans-mono-fonts is load-bearing for the parity test, NOT decoration:
# the editor's default is QFontDatabase::systemFont(FixedFont), and on a font
# package-less Rocky 9 base fontconfig resolves "monospace" to a PROPORTIONAL
# fallback (measured 2026-11-17: space 4.4px vs w 11.4px), which silently
# skews the monospace cell arithmetic the gesture math pins (the ORIGINAL
# column click chain landed ~2 cols off its word). Any real desktop user base
# has a monospace font installed; the test image must match that environment.

ENV VIRTUAL_ENV=/opt/venv
RUN python3.11 -m venv /opt/venv && \
    /opt/venv/bin/pip install --no-cache-dir --upgrade pip && \
    /opt/venv/bin/pip install --no-cache-dir \
        "PySide6-Essentials==${PYQT_PIN}" \
        "shiboken6_generator==${PYQT_PIN}" \
        py7zr scikit-build-core ninja cmake \
        auditwheel patchelf

# Qt headers, moc, CMake configs and runtime libs (the Qt matching
# PYQT_PIN). Unpacked under /opt/Qt/<ver>/gcc_64 and exposed as
# /opt/Qt/current, so ENV never needs version expansion.
# mirror.yandex.ru/mirrors/qt.io measured 0.32s from inside the container
# (ftp.fau.de/qtproject 0.40s also works; download.qt.io times out here).
RUN set -eux; \
    mkdir -p /opt/Qt/${QTV}/gcc_64/lib; \
    cd /tmp; \
    for a in "$QTBASE_ARCHIVE" icu-linux-Rhel8.6-x86_64; do \
        curl -fL -o "$a.7z" "$QT_BASE/$QT_REV$a.7z"; \
        curl -fsSL -o "$a.7z.sha1" "$QT_BASE/$QT_REV$a.7z.sha1"; \
        echo "$(cat "$a.7z.sha1")  $a.7z" | sha1sum --check; \
    done; \
    /opt/venv/bin/python -m py7zr x "$QTBASE_ARCHIVE.7z" /opt/Qt/${QTV}/gcc_64; \
    # The two profiles' archives extract differently (measured at CAR
    # L67): 6.12's single-package archive lands FLAT under the target
    # dir; 6.7.3's qtbase carries its own <ver>/gcc_64 path and ends up
    # DOUBLE-NESTED. Find the real root, then ICU joins ITS lib.
    QROOT=/opt/Qt/${QTV}/gcc_64; \
    if [ -d "/opt/Qt/${QTV}/gcc_64/${QTV}/gcc_64" ]; then \
        QROOT=/opt/Qt/${QTV}/gcc_64/${QTV}/gcc_64; \
    fi; \
    # The ICU archive carries its own layout too (measured at CAR L67:
    # the 6.7.3 line's icu file nests 6.7.3/gcc_64/lib/ INSIDE the target;
    # 6.12's extracted flat). Extract to scratch, find the directory that
    # actually holds libicudata, move the libraries into the Qt lib dir.
    mkdir -p /tmp/icux; \
    /opt/venv/bin/python -m py7zr x icu-linux-Rhel8.6-x86_64.7z /tmp/icux; \
    ICUDIR=$(dirname "$(find /tmp/icux -name 'libicudata.so.*' ! -type l | head -1)"); \
    test -n "$ICUDIR"; \
    mv "$ICUDIR"/libicu* "$QROOT/lib/"; \
    ln -s "$QROOT" /opt/Qt/current; \
    rm -rf /tmp/*.7z /tmp/*.sha1 /tmp/icux

ENV QTDIR=/opt/Qt/current
# The wheel's libclang is statically linked but has no built-in resource dir of
# its own; clang-libs provides /usr/lib/clang/<ver>/include (stddef.h etc.), and
# CLANG_INSTALL_DIR is the first location the generator checks.
ENV CLANG_INSTALL_DIR=/usr
ENV PATH=/opt/venv/bin:$QTDIR/bin:$PATH

WORKDIR /work
