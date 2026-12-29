#!/bin/bash
# Tutti i 65536 labirinti Remix: si finiscono? e i conti restano giusti giocandoci contro gli avversari? (pochi secondi)
cd "$(dirname "$0")/.."; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; e=0
cc -O2 -w -o $T/l tests/labirinti.c ../src/game.c -lm && cc -O2 -w -o $T/p tests/partite.c ../src/game.c -lm || exit 1
P=(); for i in $(seq 0 7); do (nice $T/l $((i*8192)) 8192 && nice $T/p $((i*8192)) 8192 20000) >$T/$i.txt & P+=($!); done
for p in "${P[@]}"; do wait $p || e=1; done
grep -hE 'GUASTO|SFASATO|SOSPESA' $T/?.txt | head
cat $T/?.txt | awk '/^provati/{n+=$2;g+=$4;r+=$6} /^partite/{m+=$4;d+=$6;q+=$8;v+=$10;s+=$12} END{print "labirinti",n,"guasti",g,"avversari chiusi",r,"| partite vinte",v,"conti sbagliati",s,"mosse",m,"morti",d,"pasti",q}'
exit $e
