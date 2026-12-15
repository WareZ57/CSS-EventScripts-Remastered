#!/bin/bash
# Builds Python 2.7.18 x86_64 for EventScripts (shared libpython, glibc 2.17) into /out/py27.
# Run in quay.io/pypa/manylinux2014_x86_64 with this folder mounted on /work and the output folder on /out:
#   docker run --rm -v $PWD:/work -v $PWD/out:/out quay.io/pypa/manylinux2014_x86_64 bash /work/build_py27.sh
# SQLite and expat are linked into the modules, so a server needs nothing beyond glibc, zlib and libbz2.
set -euo pipefail
PY_SHA256=da3080e3b488f648a3d7a4560ddee895284c3380b11d6de75edb986526b9a814
SQLITE=sqlite-autoconf-3460100
SQLITE_SHA256=67d3fe6d268e6eaddcae3727fce58fcc8e9c53869bdd07a0c61e38ddf2965071
echo "$PY_SHA256  /work/Python-2.7.18.tgz" | sha256sum -c -
echo "$SQLITE_SHA256  /work/$SQLITE.tar.gz" | sha256sum -c -
yum install -y -q zlib-devel bzip2-devel libffi-devel >/dev/null 2>&1 || true
# No sqlite-devel: Python must find only the static SQLite built here.
yum remove -y -q sqlite-devel >/dev/null 2>&1 || true

cd /tmp && tar xzf /work/$SQLITE.tar.gz && cd $SQLITE
./configure --prefix=/tmp/sqlite --disable-shared --enable-static CFLAGS="-O2 -fPIC" >/tmp/sqlite-conf.log 2>&1
make -j"$(nproc)" install >/tmp/sqlite-make.log 2>&1

cd /tmp && tar xzf /work/Python-2.7.18.tgz && cd Python-2.7.18
# Without --with-system-expat, pyexpat uses the expat bundled with Python.
./configure --prefix=/out/py27 --enable-shared --enable-unicode=ucs4 CFLAGS="-O2 -fPIC" \
  CPPFLAGS="-I/tmp/sqlite/include" LDFLAGS='-L/tmp/sqlite/lib -Wl,-rpath,$$ORIGIN' >/tmp/conf.log 2>&1
make -j"$(nproc)" >/tmp/make.log 2>&1 || { tail -30 /tmp/make.log; exit 1; }
make install >/tmp/install.log 2>&1
grep -A12 "Python build finished" /tmp/make.log || true
grep -B2 -A10 "necessary bits to build these modules were not found" /tmp/make.log || true
ls -la /out/py27/lib/libpython2.7.so*
