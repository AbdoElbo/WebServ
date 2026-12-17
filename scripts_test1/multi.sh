#!/bin/bash
source "$(dirname "$0")/lib.sh"
start configs/multi.conf 8080 8081 8082 8084
IP=$(hostname -I 2>/dev/null | awk '{print $1}')

part "PART 1: requests that should work"

section "each port serves its own page"
has "site1 - port 8080" "8080 -> index1.html"	"curl localhost:8080/" http://localhost:8080/
has "site2 - port 8081" "8081 -> index2.html"	"curl 127.0.0.1:8081/" http://127.0.0.1:8081/
has "site3 - port 8082" "8082 -> index3.html"	"curl localhost:8082/" http://localhost:8082/
has "webserv static site" "8084 -> static site"	"curl localhost:8084/" http://localhost:8084/

section "which address each server listens on"
if [ -z "$IP" ]; then
	echo "skipped: no non-localhost address found"
else
	has "site1 - port 8080" "8080 from the network"	"curl $IP:8080/  (listen 8080 = all of this machine's addresses)" http://$IP:8080/
fi
has "site1 - port 8080" "8080 from this machine"	"curl 127.0.0.1:8080/  (loopback: only this machine itself can use it)" http://127.0.0.1:8080/
has "site2 - port 8081" "8081 from this machine"	"curl 127.0.0.1:8081/  (listen 127.0.0.1:8081)" http://127.0.0.1:8081/
has "site3 - port 8082" "8082 from this machine"	"curl 127.0.0.1:8082/  (listen localhost:8082, localhost = 127.0.0.1)" http://127.0.0.1:8082/
has "webserv static site" "8084 from this machine"	"curl 127.0.0.1:8084/  (listen localhost:8084, localhost = 127.0.0.1)" http://127.0.0.1:8084/

part "PART 2: requests that should fail"

section "each port serves its own page"
check 000 "port not in the config"	"curl localhost:8083/  (nothing listens: the OS refuses, no HTTP answer)" http://localhost:8083/

section "which address each server listens on"
if [ -z "$IP" ]; then
	echo "skipped: no non-localhost address found"
else
	check 000 "8081 refuses the network"	"curl $IP:8081/  (network address, but 8081 only listens on loopback: no HTTP answer)" http://$IP:8081/
	check 000 "8082 refuses the network"	"curl $IP:8082/  (network address, but localhost = loopback only)" http://$IP:8082/
fi

alive
summary
