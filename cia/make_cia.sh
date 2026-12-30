#!/bin/sh
# needs makerom and bannertool: M=... B=...
set -e; cd "$(dirname "$0")/.."
N="Counter Force"; R=cia/app.rsf; O=build/Fizzkeg.cia
[ -z "$TEST" ] || { N="Counter Force TEST"; R=build/test.rsf; O=build/CounterForce-test.cia; sed "s/0xF5A6B/0xF5A6C/;s/CounterForce/CounterForceT/;s/CTR-P-FZKG/CTR-P-FZKT/" cia/app.rsf > $R; }
$B makebanner -i cia/banner.png -a cia/banner.wav -o build/banner.bnr >/dev/null; $B makesmdh -s "$N" -l "$N" -p "MulletModder" -i cia/icon48.png -o build/icon.icn >/dev/null
$M -f cia -target t -exefslogo -rsf $R -elf build/cia.elf -icon build/icon.icn -banner build/banner.bnr -ver ${VER:-0} -o $O; ls -la $O
