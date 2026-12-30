# Online test

This branch is only for testing online play. The normal game is on `main`.

**CounterForce-partner.exe** is a second player for Windows. It joins the room of a 3DS with the room code, or opens a room for the 3DS to join, plays by itself, and writes `online-test-log.txt` next to itself: how long joining took, the way the line goes (relay or same Wi-Fi), the answer time, and every silence over half a second. The log has room codes in it, but no IP addresses. The program uses the network the same way the game does and changes nothing else on the PC. It has no window with pictures.

**CounterForce-partner.html** is the same second player as one web page, for a PC that doesn't run the program. Open it in a browser. It only works over the internet relays, through their secure WebSocket ports. Build it with `docker run --rm -v $PWD:/src emscripten/emsdk sh host/web/build.sh`.

**CounterForce-test.cia** is the 3DS game as "Counter Force TEST", next to the normal one. While a room waits for players it shows each internet relay and the step that failed:

- `no address found`: the 3DS couldn't look up the relay's name
- `connect, error N` or `connect, no answer`: the relay can't be reached from this network
- `greeting` or `line`: it was reached, but the talk with it broke off

It also tries a third relay, looks up a name again if that failed, and doesn't depend on how the 3DS reports a finished connection.

Build the partner on Linux: `x86_64-w64-mingw32-gcc -O2 -w -DNETSTATS -Ihost/win host/partner.c src/game.c src/net.c -static -lws2_32 -lwinmm -ladvapi32 -lm -o CounterForce-partner.exe`. After a change of the map: `python3 host/walls.py`. The 3DS test version: `TEST=1 sh cia/make_cia.sh`.

Error numbers on the 3DS: 11 try again, 104 the other side reset the line, 111 refused, 116 no answer in time, 118 no way there. The number after the slash is what `poll()` said. `host/net/like3ds.c` makes a PC act like the 3DS while it connects.
