#!/bin/bash
set -e
: "${PS3DEV:=/usr/local/ps3dev}"
: "${PSL1GHT:=$PS3DEV}"
CID="UP0001-GAMELIST0_00-0000000000000000"

# إيجاد بايثون المتوفر
PY=$(command -v python2 || command -v python || command -v python3 || true)
echo "Using python: $PY"
[ -z "$PY" ] && { echo "NO PYTHON FOUND"; exit 1; }

# إيجاد أدوات التغليف
SFOPY=$(find $PS3DEV $PSL1GHT / -name sfo.py 2>/dev/null | head -1)
PKGPY=$(find $PS3DEV $PSL1GHT / -name pkg.py 2>/dev/null | head -1)
SFOXML=$(find $PS3DEV $PSL1GHT / -name sfo.xml 2>/dev/null | head -1)
echo "sfo.py: $SFOPY"
echo "pkg.py: $PKGPY"
echo "sfo.xml: $SFOXML"

rm -rf pkg_build && mkdir -p pkg_build/USRDIR
ppu-gcc -O2 -Wall -mcpu=cell source/main.c \
  -I$PS3DEV/portlibs/ppu/include -I$PSL1GHT/ppu/include \
  -L$PS3DEV/portlibs/ppu/lib -L$PSL1GHT/ppu/lib \
  -ltiny3d -lfont -lpngdec -lsysutil -lio -lrsx -lgcm_sys -lsysmodule -lm -lnet \
  -o GameList.elf
sprxlinker GameList.elf
make_self_npdrm GameList.elf pkg_build/USRDIR/EBOOT.BIN $CID
$PY $SFOPY --title "Game List" --appid "GAMELIST0" -f $SFOXML pkg_build/PARAM.SFO
$PY $PKGPY --contentid $CID pkg_build/ GameList.pkg
echo "Done: GameList.pkg"
