set -e; cd "$(dirname "$0")/.."; gcc -O2 -g -w -fsanitize=address,undefined host/host.c src/app.c src/game.c -lm -o build/host; build/host | tail -${1:-4}
