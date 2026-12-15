#!/bin/bash
# Builds the 64-bit EventScripts plugin and its Python 2.7, and puts them in this repository's cstrike/ folder:
#   cstrike/addons/mattie_eventscripts_x64.so
#   cstrike/addons/eventscripts/_engines/python/lib/   (libpython2.7.so.1.0 and the python2.7 standard library)
#
# Needs git, curl, rsync and Docker. Everything is compiled in quay.io/pypa/manylinux2014_x86_64 (gcc 10, glibc 2.17),
# so the result runs on any x86_64 Linux with glibc 2.17 or later. Downloads go to src/x64/.work (WORK=... to change).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../.." && pwd)
WORK=${WORK:-$HERE/.work}
# manylinux2014_x86_64 of 2026-12-11 (gcc 10.2.1): pinned, so the same sources give the same plugin
IMAGE=quay.io/pypa/manylinux2014_x86_64@sha256:87d00d62fe5a878c2ac82a1b6dd025b930ff665db6204298eff11f5d13cd0c35
SDK_COMMIT=47f0ea659bc70718f9c41a7830b6ad943a68ba09   # alliedmodders/hl2sdk, branch css
mkdir -p "$WORK"

# 1. Source SDK (CS:S branch): headers and the linux64 tier0/tier1/tier2/mathlib/vstdlib libraries
if [ ! -d "$WORK/hl2sdk-css" ]; then
  git clone -q -b css https://github.com/alliedmodders/hl2sdk "$WORK/hl2sdk-css"
fi
git -C "$WORK/hl2sdk-css" checkout -q "$SDK_COMMIT"

# 2. Python 2.7.18, shared, with SQLite linked in (build_py27.sh checks both SHA-256)
[ -f "$WORK/Python-2.7.18.tgz" ] || curl -fsSLo "$WORK/Python-2.7.18.tgz" https://www.python.org/ftp/python/2.7.18/Python-2.7.18.tgz
[ -f "$WORK/sqlite-autoconf-3460100.tar.gz" ] || curl -fsSLo "$WORK/sqlite-autoconf-3460100.tar.gz" https://www.sqlite.org/2024/sqlite-autoconf-3460100.tar.gz
cp "$HERE/build_py27.sh" "$WORK/"
if [ ! -f "$WORK/out/py27/lib/libpython2.7.so.1.0" ]; then
  mkdir -p "$WORK/out"
  docker run --rm -v "$WORK:/work" -v "$WORK/out:/out" $IMAGE bash /work/build_py27.sh
fi

# 3. The plugin (src/eventscripts: Mattie's source with the Linux x86_64 changes, see src/x64/patches)
docker run --rm -v "$REPO/src/eventscripts:/es:ro" -v "$WORK:/w" $IMAGE \
  make -C /es/linux -j"$(nproc)" SRC=/es/src SDK=/w/hl2sdk-css PY=/w/out/py27 OUT=/w/build
cp "$WORK/build/mattie_eventscripts.so" "$REPO/cstrike/addons/mattie_eventscripts_x64.so"

# 4. Python 2.7 for the plugin: libpython and the standard library, without tests, Tk, IDLE, 2to3, crypt (needs a
#    libcrypt.so.2 that most systems do not have) and compiled files. Then the pure-Python modules EventScripts 2.1.1
#    shipped in its own site-packages, a psyco stand-in (psyco is 32-bit only) and two modules Python 2.7 removed.
PY=$WORK/out/py27
E=$REPO/cstrike/addons/eventscripts/_engines/python/lib
rm -rf "$E"; mkdir -p "$E"
cp -a "$PY/lib/libpython2.7.so.1.0" "$E/"
rsync -a --exclude test --exclude 'lib-tk' --exclude idlelib --exclude 'lib2to3' --exclude bsddb/test --exclude ctypes/test \
      --exclude sqlite3/test --exclude unittest/test --exclude distutils/tests --exclude json/tests --exclude email/test \
      --exclude '*.pyc' --exclude '*.pyo' --exclude config --exclude 'lib-dynload/_tkinter.so' --exclude 'lib-dynload/crypt.so' \
      "$PY/lib/python2.7" "$E/"
cp "$REPO"/cstrike/addons/eventscripts/_engines/python/Lib/site-packages/*.py "$E/python2.7/site-packages/"
cp -r "$HERE/python/psyco" "$HERE/python/path.py" "$HERE/python/gopherlib.py" "$E/python2.7/site-packages/"
echo "built: cstrike/addons/mattie_eventscripts_x64.so and cstrike/addons/eventscripts/_engines/python/lib"
