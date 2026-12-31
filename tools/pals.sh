#!/bin/sh
# makes romfs/models.bin and src/modelids.h: sh tools/pals.sh (in the project folder)
set -e; A=$(mktemp -d) B=$(mktemp -d); python3 tools/models.py $A $A/ids.h >/dev/null & python3 tools/pal_models.py $B $B/ids.h >/dev/null; wait; python3 tools/merge.py $A $B romfs src/modelids.h; rm -r $A $B
