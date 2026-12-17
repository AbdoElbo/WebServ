#!/bin/bash
source "$(dirname "$0")/lib.sh"
start configs/errors.conf 8080 8081
A=http://localhost:8080
B=http://localhost:8081

head -c 100 /dev/zero | tr '\0' a > "$TMP/100"
head -c 101 /dev/zero | tr '\0' a > "$TMP/101"

part "PART 1: requests that should work"

section "error pages: custom (:8080) vs default (:8081)"
check 200 ":8080 home page"	"curl :8080/" $A/
check 200 ":8081 home page"	"curl :8081/" $B/

section "return"
check  301 "moved permanently"											"curl /old   (return 301 /index.html)" $A/old
header "Location: /index.html" "/old redirects to index.html"			"curl /old" $A/old
check  302 "no code given: default 302"									"curl /temp  (return /index.html)" $A/temp
check  307 "temporary redirect"											"curl /keep  (return 307 /index.html)" $A/keep
check  302 "redirect to another site"									"curl /away  (return 302 https://example.com)" $A/away
header "Location: https://example.com" "/away redirects to example.com"	"curl /away" $A/away
has    "webserv works" "redirect can be followed"						"curl -L /old" -L $A/old

section "methods and body size (client_max_body_size 100)"
check 200 "body of exactly 100 bytes"	"curl -X GET --data-binary @100 /" -X GET --data-binary @"$TMP/100" $A/

section "permissions"
echo secret > www/test_perm.html
check 200 "readable file"	"curl /test_perm.html" $A/test_perm.html
echo old > www/uploads/test_write.txt
check 201 "writable file"	"curl --data-binary @100 /upload/test_write.txt  (file exists, mode 644)" --data-binary @"$TMP/100" $A/upload/test_write.txt

section "well-formed requests"
check 200 "correct HTTP/1.1 request"		"curl /" $A/
check 200 "HTTP/1.0 without Host is fine"	"curl --http1.0 -H \"Host:\" /  (-H \"Host:\" = send no Host)" --http1.0 -H "Host:" $A/
codes=$(curl -sv -o /dev/null -o /dev/null -w '%{http_code} ' $A/ $A/index.html 2> "$TMP/verbose")
if [ "$codes" = "200 200 " ] && grep -q "Re-using existing connection" "$TMP/verbose"; then
	ok "200 keep-alive: 2 requests, 1 connection" "curl -v / /index.html -> 2nd says \"Re-using existing connection\""
else
	ko "200 keep-alive: 2 requests, 1 connection" "curl -v / /index.html  -> codes: $codes, connection not reused?"
fi

section "client hangs up (nobody left to answer: the server must just keep running)"
hangup() { exec 3<>/dev/tcp/127.0.0.1/"$PORT" && printf '%s' "$1" >&3; exec 3<&- 3>&-; sleep 0.2; }
hangup $'GET / HTTP/1.1\r\nHo'
check 200 "after a hang-up in the headers"		"send \"GET / HTTP/1.1, Ho\", close; then curl /" $A/
hangup $'POST /readonly HTTP/1.1\r\nHost: x\r\nContent-Length: 50\r\n\r\n12345'
check 200 "after a hang-up in the body"			"send 5 of the 50 body bytes, close; then curl /" $A/
head -c 5000000 /dev/zero > www/test_big.bin
hangup $'GET /test_big.bin HTTP/1.1\r\nHost: x\r\n\r\n'
check 200 "after a hang-up during the response"	"GET a 5 MB file, close at once; then curl /" $A/
rm -f www/test_big.bin

part "PART 2: requests that should fail"

section "error pages: custom (:8080) vs default (:8081)"
check 404 ":8080 page doesn't exist"					"curl :8080/nope" $A/nope
has   "Custom 404: not here" ":8080 custom 404 page"	"curl :8080/nope" $A/nope
check 404 ":8081 page doesn't exist"					"curl :8081/nope" $B/nope
lacks "Custom 404: not here" ":8081 built-in 404 page"	"curl :8081/nope" $B/nope

section "return"
check 404 "return 404"	"curl /gone" $A/gone
check 503 "return 503"	"curl /boom" $A/boom

section "methods and body size (client_max_body_size 100)"
check  405 "POST on a GET-only location"		"curl --data-binary @100 /readonly" --data-binary @"$TMP/100" $A/readonly
header "Allow: GET" "405 says what is allowed"	"curl --data-binary @100 /readonly" --data-binary @"$TMP/100" $A/readonly
check  413 "body of 101 bytes"					"curl --data-binary @101 /readonly" --data-binary @"$TMP/101" $A/readonly
check  413 "body of 101 bytes, chunked"			"curl -H \"Transfer-Encoding: chunked\" --data-binary @101 /readonly" -H "Transfer-Encoding: chunked" --data-binary @"$TMP/101" $A/readonly

section "permissions"
if [ "$(id -u)" -eq 0 ]; then
	echo "skipped: root can read everything"
else
	chmod 000 www/test_perm.html
	check 403 "file without read permission"	"chmod 000 test_perm.html; curl /test_perm.html" $A/test_perm.html
	chmod 444 www/uploads/test_write.txt
	check 500 "file without write permission"	"chmod 444 test_write.txt; curl --data-binary @100 /upload/test_write.txt" --data-binary @"$TMP/100" $A/upload/test_write.txt
fi
rm -f www/test_perm.html www/uploads/test_write.txt

section "malformed requests"
check 400 "path without leading /"		"curl --request-target index.html /" --request-target index.html $A/
check 400 "HTTP/1.1 without Host"		"curl -H \"Host:\" /  (-H \"Host:\" = send no Host)" -H "Host:" $A/
raw   400 "header without colon"		"header line: broken" $'GET / HTTP/1.1\r\nHost: x\r\nbroken\r\n\r\n'
check 400 "body length given twice"		"curl -H \"Transfer-Encoding: chunked\" -H \"Content-Length: 3\" -d abc /readonly (both = illegal)" -H "Transfer-Encoding: chunked" -H "Content-Length: 3" -d abc $A/readonly
check 400 "Content-Length not a number"	"curl -H \"Content-Length: abc\" -d x /readonly" -H "Content-Length: abc" -d x $A/readonly
check 414 "URI too long"				"curl /aaa...a  (9000 characters)" "$A/$(head -c 9000 /dev/zero | tr '\0' a)"

alive
summary
