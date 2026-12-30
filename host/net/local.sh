#!/bin/sh
# [BIN=build/host] [LATE=seconds before the last guest joins] local.sh GUESTS SECONDS DELAY_MS LOSS: a host and some guests on this PC, through the stand-in meeting points
cd "$(dirname "$0")/../.."; N=$1 S=$2 T=$(mktemp -d) BIN=${BIN:-build/host}; export NET_DELAY=$3 NET_LOSS=$4 NET_WAIT=$((LATE?N:N+1)) NET_SHOT=${NET_SHOT:-25} NET_FILE=$T/net.txt
printf 'broker 127.0.0.1 11883\nstun 127.0.0.1 13478\nstun 127.0.0.1 13479\n' > $NET_FILE
python3 host/net/meet.py 127.0.0.1 11883 13478 13479 > $T/meet.log & M=$!; sleep .5
$BIN net host $S Hosty > $T/h.log 2>&1 & for i in $(seq 60); do grep -q ^CODE $T/h.log && break; sleep .2; done; export NET_CODE=$(sed -n 's/^CODE //p' $T/h.log)
for i in $(seq $N); do (W=0; [ $i = $N ] && W=${LATE:-0}; sleep $W; exec $BIN net join $((S-6-W)) Pal$i) > $T/g$i.log 2>&1 & done
sleep $S; sleep 2; kill $M; python3 host/net/check.py $T/h.log $(for i in $(seq $N); do echo $T/g$i.log; done); grep -hE "END|MSG|ERROR|runtime" $T/h.log $T/g?.log
