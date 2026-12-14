#!/bin/bash
# $1 = demo: ECU a 25 kbit/s no autoteste do bxCAN (transmite sem exigir ACK)
# $1 = normal: reinicia a ECU, que volta sozinha a 500 kbit/s
# $1 = ler: mostra o estado. Nada disto altera o programa gravado.
cat > /tmp/ecu-demo.cfg <<'EOF'
proc v {a} { return 0x[lindex [mdw $a] 1] }
init
if {$::env(M) == "normal"} { reset run; sleep 1500 }
if {$::env(M) == "demo"} {
 reset run; sleep 2500; halt
 mww 0x40006400 [expr [v 0x40006400]|1]; sleep 30
 mww 0x4000641c 0x411c0027
 mww 0x40006400 [expr [v 0x40006400]&~1]
 resume; sleep 500 }
echo "ECU BTR=[v 0x4000641c] SD=[expr 0x[lindex [mdb 0x20000080] 1]] LIGADA_MS=[expr [v 0x20000bd0]]"
exit
EOF
M=$1 timeout 30 openocd -f interface/stlink.cfg -c 'set CPUTAPID 0' -f target/stm32f1x.cfg -f /tmp/ecu-demo.cfg 2>&1 | grep -E '^ECU|rror'