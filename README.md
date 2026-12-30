# Counter Force

(The files are still called Fizzkeg, the game's first name, so that updates keep your save.)

An original round-based team shooter for the Nintendo 3DS: plant the bomb or stop it, 5 on 5, with bots or online with friends. All art, sound, music and the map are made by the scripts in `tools/`.

[How to play](HOW_TO_PLAY.txt)

## Get the game

Every push builds it on GitHub. Open the **Actions** tab, pick the newest "Build" run with a green check, and download **Fizzkeg** at the bottom of its page. The zip holds:

- `Fizzkeg.cia`: install it with FBI
- `Fizzkeg.3dsx`: for the Homebrew Launcher, in `/3ds` on the SD card

## Online play

One 3DS hosts and runs the match; the others send their buttons and get the results. There is no server of our own. Over the internet every packet goes through a public MQTT broker, encrypted with a key made from the room code, and addresses are never sent, so players can't see each other's IP address. Only the broker sees where a 3DS connects from. The public brokers are free and come without guarantees, so internet rooms stop at 4 players and use half the update rate. On the same Wi-Fi the consoles talk directly over UDP, up to 8 players.

## Source

- `src/game.c`: rules, movement, bots. No 3DS code.
- `src/net.c`: online play.
- `src/app.c`: drawing, HUD, menus.
- `ctr/`: the 3DS side (citro3d, ndsp, sockets). `host/`: the PC side, for tests.

## Build it yourself

    mkdir -p build; docker run --rm -v $PWD:/g devkitpro/devkitarm bash /g/ctr/build.sh
    B=bannertool M=makerom VER=48 sh cia/make_cia.sh

The second line needs [makerom](https://github.com/3DSGuy/Project_CTR) and [bannertool](https://github.com/carstene1ns/3ds-bannertool). [build.yml](.github/workflows/build.yml) shows how to build both.

Assets, only after changing the scripts:

    python3 tools/tex.py romfs tools/Rubik.ttf
    python3 tools/map.py romfs src/mapdata.h
    python3 tools/models.py romfs src/modelids.h
    python3 tools/snd.py romfs src/sndids.h

## Tests on a PC (Linux)

    mkdir -p build
    gcc -O2 host/sim.c src/game.c -lm -o build/sim && build/sim
    gcc -O2 -g -w -DNETSIM -fsanitize=address,undefined host/host.c src/app.c src/game.c src/net.c -lm -o build/host
    build/host                                  # scripted match with pictures in build/
    sh host/net/local.sh 3 40 50 2              # 3 guests, 40 seconds, 50 ms late, 2% lost
    sudo bash host/net/routers.sh 42 cone cone  # through two pretend home routers

`NETSIM` adds the late and lossy line. The 3DS version is built without it.

Font: Rubik, SIL Open Font License (`romfs/font-license.txt`).
