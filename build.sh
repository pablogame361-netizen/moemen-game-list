#!/bin/bash
set -e
: "${PS3DEV:=/usr/local/ps3dev}"
: "${PSL1GHT:=$PS3DEV}"
CID="UP0001-GAMELIST0_00-0000000000000000"
rm -rf pkg_build && mkdir -p pkg_build/USRDIR
ppu-gcc -O2 -Wall -mcpu=cell source/main.c \
  -I$PS3DEV/portlibs/ppu/include -I$PSL1GHT/ppu/include \
  -L$PS3DEV/portlibs/ppu/lib -L$PSL1GHT/ppu/lib \
  -ltiny3d -lfont -lpngdec -lsysutil -lio -lrsx -lgcm_sys -lsysmodule -lm -lnet \
  -o GameList.elf
sprxlinker GameList.elf
make_self_npdrm GameList.elf pkg_build/USRDIR/EBOOT.BIN $CID
python3 $PSL1GHT/bin/sfo.py --title "Game List" --appid "GAMELIST0" \
  -f $PSL1GHT/bin/sfo.xml pkg_build/PARAM.SFO
python3 $PSL1GHT/bin/pkg.py --contentid $CID pkg_build/ GameList.pkg
echo "Done: GameList.pkg"
