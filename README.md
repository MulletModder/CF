<p align="center"><img src="docs/banner.png" width="640" alt="Counter Force"></p>

# Counter Force

A free round-based team shooter for the Nintendo 3DS. One team plants the bomb, the other stops it: 5 on 5, with bots or with friends online. You play as a PAL, a Personal Artillery Loser, that you make yourself.

See who is waiting for a match: [open rooms](https://mulletmodder.github.io/CF/)

<p align="center"><img src="docs/bandanas.png" width="640" alt="Five PALs with yellow, blue, green, purple and white bandanas"></p>

- Bots that split up, guard, regroup and cover each other
- Online play for up to 8, without showing anyone's IP address
- Two maps: Mesa, a sunny warehouse yard, and Aurora, an old icebreaker stranded in the Arctic
- A game browser with quick join, also into running matches; the open games are on the web too
- Six PALs of your own, with faces, hair, hats, clothes, things to say and codes to share. PAL codes work in PAL Sports too
- A callout wheel on the D-pad: your team hears you, and bots answer and do it
- Look at your gun or knife from both sides, with its skin
- Crates for the matches you win: 20 gun skins, 8 knives, 7 knife skins, 17 hats and 18 suits. No real money
- A bandana color for every player on your team, with the same color on the map
- Chickens

## Screenshots

| Your team | Bomb planted | Shop |
|:-:|:-:|:-:|
| <img src="docs/team.png" width="260" alt="The team at the start of a round"> | <img src="docs/planted.png" width="260" alt="The bomb is planted and marked on the map"> | <img src="docs/shop.png" width="260" alt="Buying gear on the touch screen"> |
| **PAL maker** | **Gun skins** | **Crates** |
| <img src="docs/pal-maker.png" width="260" alt="Choosing hats and hair for a PAL"> | <img src="docs/gun-skins.png" width="260" alt="An M4A1 with the tiger skin"> | <img src="docs/crate.png" width="260" alt="Opening a crate"> |
| **Online room** | **In a match** | |
| <img src="docs/online-room.png" width="260" alt="A room with four players and its code"> | <img src="docs/match.png" width="260" alt="Playing with an AK-47, with the map below"> | |

The pictures come from the PC test version, which draws the same screens as the 3DS.

## Get the game

Scan this in FBI (Remote Install, Scan QR Code):

<img src="docs/install-qr.png" width="220" alt="QR code that installs the game">

You can also open the **Actions** tab, pick the newest "Build" run with a green check, and download **CounterForce** at the bottom of its page (GitHub asks you to sign in). The zip holds:

- `CounterForce.cia`: install it with FBI
- `CounterForce.3dsx`: for the Homebrew Launcher, in `/3ds` on the SD card

[How to play](HOW_TO_PLAY.txt)

## Online play

One 3DS hosts and runs the match; the others send their buttons and get the results. There is no server of our own. Over the internet every packet goes through a public MQTT broker, encrypted with a key made from the room code, and addresses are never sent, so players can't see each other's IP address. Only the broker sees where a 3DS connects from. The public brokers are free and come without guarantees, so internet players get half the update rate, and the host sends one shared copy that the broker hands to everybody. That way 8 players take less of the host's upload than 4 did before. On the same Wi-Fi the consoles talk directly over UDP, up to 8 players.

## Source

- `src/game.c`: rules, movement, bots. No 3DS code.
- `src/net.c`: online play.
- `src/app.c`: drawing, HUD, menus.
- `ctr/`: the 3DS side (citro3d, ndsp, sockets). `host/`: the PC side, for tests.

## Build it yourself

    mkdir -p build; docker run --rm -v $PWD:/g devkitpro/devkitarm bash /g/ctr/build.sh
    B=bannertool M=makerom VER=96 sh cia/make_cia.sh

The second line needs [makerom](https://github.com/3DSGuy/Project_CTR) and [bannertool](https://github.com/carstene1ns/3ds-bannertool). [build.yml](.github/workflows/build.yml) shows how to build both.

Assets, only after changing the scripts:

    python3 tools/tex.py romfs tools/Rubik.ttf
    python3 tools/map.py romfs src/mapdata.h
    python3 tools/models.py romfs src/modelids.h
    python3 tools/snd.py romfs src/sndids.h

## Tests on a PC (Linux)

    mkdir -p build
    gcc -O2 host/sim.c src/game.c src/look.c -lm -o build/sim && build/sim 0 6 && build/sim 1 6   # Mesa, Aurora
    gcc -O2 -g -w -DNETSIM -fsanitize=address,undefined host/host.c src/app.c src/game.c src/net.c src/look.c -lm -o build/host
    build/host                                  # scripted match with pictures in build/
    build/host p A =setup                       # press buttons, take pictures (see script() in host/host.c)
    sh host/net/local.sh 3 40 50 2              # 3 guests, 40 seconds, 50 ms late, 2% lost
    sudo bash host/net/routers.sh 42 cone cone  # through two pretend home routers

`NETSIM` adds the late and lossy line. The 3DS version is built without it.

Font: Rubik, SIL Open Font License (`romfs/font-license.txt`).

## About

Counter Force is an original, free, fan-made game. The characters, map, sound, music and code were made for it. It is not affiliated with or endorsed by Valve or Nintendo, and it contains none of their files.
