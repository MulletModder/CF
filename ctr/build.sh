# runs inside the devkitpro/devkitarm image with the project at /g
set -e; export DEVKITPRO=/opt/devkitpro PATH=$PATH:/opt/devkitpro/devkitARM/bin:/opt/devkitpro/tools/bin; cd /g; mkdir -p build/c; O=build/c
picasso -o $O/v.shbin ctr/v.v.pica; (cd $O; bin2s -H v_shbin.h v.shbin > v.s; arm-none-eabi-as -march=armv6k -mfloat-abi=hard v.s -o v.o)
F="-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -O2 -ffast-math -mword-relocations -ffunction-sections -D__3DS__ -I$O -I$DEVKITPRO/libctru/include -Wall -Wno-misleading-indentation -Wno-unused-value -Wno-unused-variable"
for f in src/game src/app src/net src/look ctr/main; do arm-none-eabi-gcc $F -c $f.c -o $O/$(basename $f).o & done; wait
arm-none-eabi-gcc -specs=3dsx.specs -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -Wl,--gc-sections $O/game.o $O/app.o $O/net.o $O/look.o $O/main.o $O/v.o -L$DEVKITPRO/libctru/lib -lcitro3d -lctru -lm -o build/Fizzkeg.elf
smdhtool --create "Counter Force" "Round-based team shooter" "MulletModder" cia/icon48.png build/Fizzkeg.smdh
3dsxtool build/Fizzkeg.elf build/Fizzkeg.3dsx --smdh=build/Fizzkeg.smdh --romfs=romfs; arm-none-eabi-strip -o build/cia.elf build/Fizzkeg.elf; ls -la build/Fizzkeg.*
