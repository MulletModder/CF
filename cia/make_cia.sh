#!/bin/sh
# needs makerom and bannertool: M=... B=...
set -e; cd "$(dirname "$0")/.."
$B makebanner -i cia/banner.png -a cia/banner.wav -o build/banner.bnr >/dev/null; $B makesmdh -s "FIZZKEG" -l "FIZZKEG: plant it, guard it, run" -p "MulletModder" -i cia/icon48.png -o build/icon.icn >/dev/null
$M -f cia -target t -exefslogo -rsf cia/app.rsf -elf build/cia.elf -icon build/icon.icn -banner build/banner.bnr -ver ${VER:-0} -o build/Fizzkeg.cia; ls -la build/Fizzkeg.cia
