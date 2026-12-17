#!/bin/bash
source "$(dirname "$0")/lib.sh"
start configs/cgi.conf 8080
U=http://localhost:8080

head -c 5000 /dev/urandom > "$TMP/bin_5k"
head -c 900000 /dev/urandom > "$TMP/big.bin"
MD5_5K=$(md5sum < "$TMP/bin_5k" | cut -c1-8)
MD5_BIG=$(md5sum < "$TMP/big.bin" | cut -c1-8)

part "PART 1: Python CGI (/cgi_py-bin, cgi_path /usr/bin/python3)"

group "These tests should work"

section "GET"
check 200 "script runs"									"curl /cgi_py-bin/hello.py" $U/cgi_py-bin/hello.py
has   "Hello from CGI" "code was executed"				"curl /cgi_py-bin/hello.py" $U/cgi_py-bin/hello.py
has   "method=GET" "script sees the method"				"curl /cgi_py-bin/hello.py" $U/cgi_py-bin/hello.py
has   "query=name=Legolas" "query string recognised"	"curl /cgi_py-bin/hello.py?name=Legolas" "$U/cgi_py-bin/hello.py?name=Legolas"
has   "QUERY_STRING=x=1" "QUERY_STRING is set"			"curl /cgi_py-bin/env.py?x=1" "$U/cgi_py-bin/env.py?x=1"

section "POST"
has   "CONTENT_LENGTH=3" "env variables added correctly"						"curl -d abc /cgi_py-bin/env.py" -d abc $U/cgi_py-bin/env.py
has   "CONTENT_TYPE=application/x-www-form-urlencoded" "...also CONTENT_TYPE"	"curl -d abc /cgi_py-bin/env.py" -d abc $U/cgi_py-bin/env.py
has   "method=POST" "script sees the method"									"curl -d abc /cgi_py-bin/hello.py" -d abc $U/cgi_py-bin/hello.py
has   "got 5000 bytes" "binary body arrives intact"								"curl --data-binary @bin_5k /cgi_py-bin/md5.py" --data-binary @"$TMP/bin_5k" $U/cgi_py-bin/md5.py
has   "got 900000 bytes" "big body fills the 64 KB pipe"						"curl --data-binary @big.bin /cgi_py-bin/md5.py" --data-binary @"$TMP/big.bin" $U/cgi_py-bin/md5.py
has   "got 3 bytes: abc" "chunked body is unchunked"							"curl -H \"Transfer-Encoding: chunked\" -d abc /cgi_py-bin/echo.py" -H "Transfer-Encoding: chunked" -d abc $U/cgi_py-bin/echo.py

section "no CGI configured"
has   "import os" "source code is returned"	"curl /scripts/hello.py" $U/scripts/hello.py

section "timeout (loop.py never ends)"
curl -s -o /dev/null -w '%{http_code}' --max-time 20 $U/cgi_py-bin/loop.py > "$TMP/loop_code" &
LOOP=$!
sleep 1
t=$(curl -s -o /dev/null -w '%{time_total}' --max-time 5 $U/)
awk "BEGIN { exit !($t < 1) }" \
	&& ok "server isn't blocked" "curl /cgi_py-bin/loop.py & curl / -> answered in ${t}s" \
	|| ko "server isn't blocked" "curl /cgi_py-bin/loop.py & curl / -> took ${t}s"

group "These tests should fail"

section "GET"
check 404 "script doesn't exist"	"curl /cgi_py-bin/nothing.py" $U/cgi_py-bin/nothing.py
check 502 "script crashes"			"curl /cgi_py-bin/crash.py  (raises an exception)" $U/cgi_py-bin/crash.py
check 502 "no Content-Type header"	"curl /cgi_py-bin/nocontenttype.py  (prints only X-Note: ...)" $U/cgi_py-bin/nocontenttype.py
check 502 "broken header line"		"curl /cgi_py-bin/badheader.py  (prints a header line without a colon)" $U/cgi_py-bin/badheader.py

section "POST"
check 405 "DELETE on a GET POST location"	"curl -X DELETE /cgi_py-bin/hello.py" -X DELETE $U/cgi_py-bin/hello.py

section "no CGI configured"
check 405 "POST on a GET-only location"	"curl -d abc /scripts/echo.py" -d abc $U/scripts/echo.py

section "timeout (loop.py never ends)"
echo "waiting for the CGI timeout..."
wait $LOOP
code=$(cat "$TMP/loop_code")
[ "$code" = 504 ] && ok "504 script times out" "curl /cgi_py-bin/loop.py  (endless loop)" \
	|| ko "504 script times out" "curl /cgi_py-bin/loop.py  -> received $code"

part "PART 2: PHP CGI (/cgi_php-bin, cgi_path /usr/bin/php-cgi)"

group "These tests should work"

section "GET"
check 200 "hello.php runs"									"curl /cgi_php-bin/hello.php" $U/cgi_php-bin/hello.php
has   "Hello from PHP 8" "PHP ran it (prints its version)"	"curl /cgi_php-bin/hello.php" $U/cgi_php-bin/hello.php
lacks "<?php" "code was executed"							"curl /cgi_php-bin/hello.php" $U/cgi_php-bin/hello.php
has   "method=GET" "script sees the method"					"curl /cgi_php-bin/hello.php" $U/cgi_php-bin/hello.php
has   "name=Legolas" "query string recognised"				"curl /cgi_php-bin/hello.php?name=Legolas" "$U/cgi_php-bin/hello.php?name=Legolas"
has   "/www/cgi_php-bin" "script runs in its own folder"	"curl /cgi_php-bin/cwd.php  (prints getcwd())" $U/cgi_php-bin/cwd.php

section "env variables php-cgi uses itself"
E="curl -H \"X-Test: hello\" /cgi_php-bin/env.php"
has   "REDIRECT_STATUS=200" "php-cgi refuses to run without it"		"$E" -H "X-Test: hello" $U/cgi_php-bin/env.php
has   "SCRIPT_FILENAME=env.php" "php-cgi finds the script with it"	"$E" -H "X-Test: hello" $U/cgi_php-bin/env.php
has   "SCRIPT_NAME=/cgi_php-bin/env.php" "URL path of the script"	"$E" -H "X-Test: hello" $U/cgi_php-bin/env.php
has   "SERVER_PROTOCOL=HTTP/1.1" "HTTP version of the request"		"$E" -H "X-Test: hello" $U/cgi_php-bin/env.php
has   "SERVER_PORT=8080" "port the request came in on"				"$E" -H "X-Test: hello" $U/cgi_php-bin/env.php
has   "HTTP_X_TEST=hello" "request header X-Test -> HTTP_X_TEST"	"$E" -H "X-Test: hello" $U/cgi_php-bin/env.php

section "POST"
has   "name=Legolas, age=20" "env variables added correctly"		"curl -d \"name=Legolas&age=20\" /cgi_php-bin/form.php" -d "name=Legolas&age=20" $U/cgi_php-bin/form.php
has   "got 5000 bytes" "binary body arrives intact"					"curl --data-binary @bin_5k /cgi_php-bin/md5.php" --data-binary @"$TMP/bin_5k" $U/cgi_php-bin/md5.php
has   "got 3 bytes" "chunked body is unchunked"						"curl -H \"Transfer-Encoding: chunked\" -d abc /cgi_php-bin/md5.php" -H "Transfer-Encoding: chunked" -d abc $U/cgi_php-bin/md5.php
echo "php upload" > "$TMP/php_up.txt"
has   "file=php_up.txt size=11" "multipart upload reaches \$_FILES"	"curl -F file=@php_up.txt /cgi_php-bin/upload.php" -F "file=@$TMP/php_up.txt" $U/cgi_php-bin/upload.php

section "headers set by the script"
check  201 "status from http_response_code(201)"	"curl /cgi_php-bin/status.php" $U/cgi_php-bin/status.php
header "X-Made-By: php" "header from header()"		"curl /cgi_php-bin/status.php" $U/cgi_php-bin/status.php
check  302 "Location without a status: 302"			"curl /cgi_php-bin/redirect.php" $U/cgi_php-bin/redirect.php
header "Location: /index.html" "redirect target"	"curl /cgi_php-bin/redirect.php" $U/cgi_php-bin/redirect.php

section "cookies and sessions"
S=$U/cgi_php-bin/session.php
JAR="$TMP/jar"

visit()  { curl -s -c "$JAR" -b "$JAR" -D "$TMP/head" -o "$TMP/body" "$@" $S; }
seen()   { grep -qF -- "$2" "$TMP/$1" && ok "$3" "$4 -> $1 has \"$2\"" || ko "$3" "$4 -> $1 lacks \"$2\""; }
unseen() { grep -qF -- "$2" "$TMP/$1" && ko "$3" "$4 -> $1 has \"$2\"" || ok "$3" "$4 -> $1 has no \"$2\""; }

visit
SID=$(grep -i '^Set-Cookie: PHPSESSID=' "$TMP/head" | sed 's/.*PHPSESSID=//; s/;.*//')

seen head "PHPSESSID=$SID" "visit 1: server hands out a session ID"				"curl -c jar -b jar session.php"
seen body "visits: 1" "visit 1: the session starts counting"					"same response"
seen body "name: (not set)" "visit 1: no name yet"								"same response"

visit
seen body "PHPSESSID = $SID" "visit 2: client sends back the same ID"			"same response"
seen body "visits: 2" "visit 2: visits counts up"								"same response"

visit
seen body "visits: 3" "visit 3: ...and up again"								"curl -c jar -b jar session.php"

visit -L -d "name=Legolas"
seen body "name: Legolas" "visit 4: POST stores a name in the session"			"curl -c jar -b jar -L -d name=Legolas session.php"
seen body "PHPSESSID = $SID" "visit 4: still the same session ID"				"same response"

visit
seen body "name: Legolas" "visit 5: name is remembered"							"curl -c jar -b jar session.php"

curl -s -D "$TMP/head" -o "$TMP/body" $S
SID2=$(grep -i '^Set-Cookie: PHPSESSID=' "$TMP/head" | sed 's/.*PHPSESSID=//; s/;.*//')

[ -n "$SID2" ] && [ "$SID2" != "$SID" ] && ok "other client: gets its own session ID"	"curl session.php -> PHPSESSID=$SID2" \
	|| ko "other client: gets its own session ID" 										"curl session.php -> same ID $SID2"
seen body "visits: 1" "other client: starts at 1 visit"									"same response"
seen body "name: (not set)" "other client: doesn't see Legolas"							"same response"
info "try it in a browser"																"./webserv configs/cgi.conf, then open http://localhost:8080/cgi_php-bin/session.php"

group "These tests should fail"

section "GET"
check 404 "script doesn't exist"	"curl /cgi_php-bin/nothing.php" $U/cgi_php-bin/nothing.php
check 500 "PHP fatal error"			"curl /cgi_php-bin/error.php  (calls a function that doesn't exist)" $U/cgi_php-bin/error.php

section "POST"
check 405 "DELETE on a GET POST location"	"curl -X DELETE /cgi_php-bin/hello.php" -X DELETE $U/cgi_php-bin/hello.php

alive
summary
