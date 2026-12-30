#!/bin/bash
# routers.sh SECONDS KIND_HOST KIND_GUEST (root): two homes behind their own routers, the meeting points on the "internet"
# KIND: cone (a usual home router keeps the port) or strict (a new random port for every contact)
cd "$(dirname "$0")/../.."; S=$1; T=/tmp/rt$$; mkdir -p $T; X=x$$
for n in net ra rb a b; do ip netns add $X$n; ip -n $X$n link set lo up; done; trap 'for n in net ra rb a b; do ip netns del $X$n; done' EXIT
wire(){ ip link add v1 netns $X$1 type veth peer name v2 netns $X$3; ip -n $X$1 link set v1 name $2; ip -n $X$3 link set v2 name $4; ip -n $X$1 link set $2 up; ip -n $X$3 link set $4 up; }
wire net e0 ra wan; wire net e1 rb wan; wire ra lan a eth; wire rb lan b eth
ip -n ${X}net addr add 203.0.113.1/25 dev e0; ip -n ${X}net addr add 203.0.113.129/25 dev e1; ip -n ${X}net addr add 198.51.100.5/32 dev lo
ip -n ${X}ra addr add 203.0.113.10/25 dev wan; ip -n ${X}rb addr add 203.0.113.140/25 dev wan; ip -n ${X}ra addr add 192.168.1.1/24 dev lan; ip -n ${X}rb addr add 192.168.1.1/24 dev lan
ip -n ${X}a addr add 192.168.1.20/24 dev eth; ip -n ${X}b addr add 192.168.1.20/24 dev eth; ip -n ${X}ra route add default via 203.0.113.1; ip -n ${X}rb route add default via 203.0.113.129; for c in a b; do ip -n $X$c route add default via 192.168.1.1; done
for n in net ra rb; do ip netns exec $X$n sysctl -qw net.ipv4.ip_forward=1; done
nat(){ local f=""; [ "$2" = strict ] && f="--random-fully"; ip netns exec $X$1 iptables -t nat -A POSTROUTING -o wan -j MASQUERADE $f; ip netns exec $X$1 iptables -A FORWARD -i wan -m conntrack --ctstate ESTABLISHED,RELATED -j ACCEPT; ip netns exec $X$1 iptables -A FORWARD -i wan -j DROP; ip netns exec $X$1 iptables -A INPUT -i wan -m conntrack ! --ctstate ESTABLISHED,RELATED -j DROP; }
nat ra $2; nat rb $3; for r in ra rb; do ip netns exec $X$r iptables -N OTHER; ip netns exec $X$r iptables -A OTHER; ip netns exec $X$r iptables -I FORWARD -o wan ! -d 198.51.100.5 -j OTHER; done
export NET_FILE=$T/net.txt NET_WAIT=2 NET_DELAY=${4:-0}; printf 'broker 198.51.100.5 11883\n' > $NET_FILE
ip netns exec ${X}net python3 host/net/meet.py 198.51.100.5 11883 > $T/meet.log & M=$!; sleep .5
ip netns exec ${X}a build/host net host $S Hosty > $T/h.log 2>&1 & A=$!; for i in $(seq 60); do grep -q ^CODE $T/h.log && break; sleep .2; done; export NET_CODE=$(sed -n 's/^CODE //p' $T/h.log)
ip netns exec ${X}b build/host net join $((S-6)) Pal > $T/g.log 2>&1 & B=$!; wait $A $B; kill $M
echo "host $2, guest $3: packets to anywhere but the broker: $(for r in ra rb; do ip netns exec $X$r iptables -nvxL OTHER | awk 'NR==3{print $1}'; done | tr '\n' ' '); guest: $(grep -E 'END|MSG' $T/g.log | tr '\n' ' ') first picture: $(grep -m1 phase $T/g.log)"; [ -s $T/g.log ] && grep -q ^POS $T/g.log && python3 host/net/check.py $T/h.log $T/g.log
