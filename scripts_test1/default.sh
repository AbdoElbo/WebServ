#!/bin/bash
source "$(dirname "$0")/lib.sh"
start configs/default.conf 8080
U=http://localhost:8080
MP="Content-Type: multipart/form-data"

echo "hello multipart" > "$TMP/test_a.txt"
echo "second file"     > "$TMP/test_b.txt"
echo "raw body"        > "$TMP/raw.txt"
head -c 5000 /dev/urandom > "$TMP/test_bin"
printf -- '--XYZ\r\nContent-Disposition: form-data; name="file"; filename="test_hand.txt"\r\n\r\nby hand\r\n--XYZ--\r\n' > "$TMP/body"

part "PART 1: requests that should work"

section "static site"
check  200 "home page"													"curl /" $U/
has    "<title>webserv static site</title>" "home page is index.html"	"curl /" $U/
check  200 "about page"													"curl /about.html" $U/about.html
header "Content-Type: text/css" "css has the right type"				"curl /style.css" $U/style.css
header "Content-Type: image/svg+xml" "svg has the right type"			"curl /img/logo.svg" $U/img/logo.svg
check  200 "double slash is merged"										"curl --path-as-is //about.html" --path-as-is $U//about.html
check  200 "/./ is removed"												"curl --path-as-is /./about.html  (--path-as-is = curl keeps the /./)" --path-as-is $U/./about.html
check  200 "%2e is decoded to ."										"curl /about%2ehtml" $U/about%2ehtml
check  200 "%61 is decoded to a"										"curl /%61bout.html" $U/%61bout.html
slow   200 "request sent 1 byte at a time"								'"GET /about.html HTTP/1.1\r\nHost: x\r\n\r\n"' $'GET /about.html HTTP/1.1\r\nHost: x\r\n\r\n'

section "redirects: folder without /"
check  301 "folder without /"									"curl /files" $U/files
header "Location: /files/" "is redirected to the folder with /"	"curl /files" $U/files
has    "a.txt" "following it shows the listing"					"curl -L /files" -L $U/files
check  301 "folder with an index file"							"curl /withindex" $U/withindex
has    "home index" "following it shows index.html"				"curl -L /withindex" -L $U/withindex
check  301 "upload folder"										"curl /upload" $U/upload

section "upload: multipart"
check 201 "one file"											"curl -F file=@test_a.txt /upload/  (-F = send as multipart/form-data)" -F "file=@$TMP/test_a.txt" $U/upload/
has   "hello multipart" "file has the right content"			"curl /upload/test_a.txt" $U/upload/test_a.txt
check 201 "two files in one request"							"curl -F a=@test_a.txt -F b=@test_b.txt /upload/" -F "a=@$TMP/test_a.txt" -F "b=@$TMP/test_b.txt" $U/upload/
has   "second file" "second file was saved too"					"curl /upload/test_b.txt" $U/upload/test_b.txt
check 201 "binary file (5000 random bytes)"						"curl -F file=@test_bin /upload/" -F "file=@$TMP/test_bin" $U/upload/
curl -s $U/upload/test_bin | cmp -s - "$TMP/test_bin" \
	&& ok "binary file is unchanged" "curl /upload/test_bin | cmp - test_bin" \
	|| ko "binary file is unchanged" "curl /upload/test_bin | cmp - test_bin  -> files differ"
check 201 "handmade body"										"curl -H \"...; boundary=XYZ\" --data-binary @body /upload/" -H "$MP; boundary=XYZ" --data-binary @"$TMP/body" $U/upload/
echo "space in the name" > "$TMP/test file.txt"
check 201 "filename with a space"								"curl -F \"file=@test file.txt\" /upload/" -F "file=@$TMP/test file.txt" $U/upload/
has   "test%20file.txt" "listing writes the space as %20"		"curl /upload/" $U/upload/
has   "space in the name" "%20 in the URL is read as a space"	"curl /upload/test%20file.txt" "$U/upload/test%20file.txt"

section "upload: raw body"
check 201 "plain body (Content-Length)"			"curl --data-binary @raw.txt /upload/test_raw.txt (raw.txt = \"raw body\")" --data-binary @"$TMP/raw.txt" $U/upload/test_raw.txt
has   "raw body" "file has the right content"	"curl /upload/test_raw.txt" $U/upload/test_raw.txt
check 201 "chunked body"						'curl -H "Transfer-Encoding: chunked" ... (sends "9\r\nraw body\n\r\n0\r\n\r\n")' -H "Transfer-Encoding: chunked" --data-binary @"$TMP/raw.txt" $U/upload/test_chunked.txt
has   "raw body" "file has the right content"	"curl /upload/test_chunked.txt" $U/upload/test_chunked.txt
CHUNKED=$'Host: x\r\nTransfer-Encoding: chunked\r\n\r\n'
raw   201 "chunked: two chunks"					'"5\r\nhello\r\n6\r\n world\r\n0\r\n\r\n"' $'POST /upload/test_two.txt HTTP/1.1\r\n'"$CHUNKED"$'5\r\nhello\r\n6\r\n world\r\n0\r\n\r\n'
has   "hello world" "the chunks are joined"		"curl /upload/test_two.txt" $U/upload/test_two.txt
raw   201 "chunked + trailer"					'"5\r\nhello\r\n0\r\nX-Checksum: abc\r\n\r\n"' $'POST /upload/test_trailer.txt HTTP/1.1\r\n'"$CHUNKED"$'5\r\nhello\r\n0\r\nX-Checksum: abc\r\n\r\n'
has   "hello" "file has the chunk data"			"curl /upload/test_trailer.txt" $U/upload/test_trailer.txt
lacks "X-Checksum" "...but not the trailer"		"curl /upload/test_trailer.txt" $U/upload/test_trailer.txt
slow  201 "upload sent 1 byte at a time"		'"POST /upload/test_slow.txt HTTP/1.1\r\nHost: x\r\nContent-Length: 9\r\n\r\nslow body"' $'POST /upload/test_slow.txt HTTP/1.1\r\nHost: x\r\nContent-Length: 9\r\n\r\nslow body'
has   "slow body" "file has all 9 body bytes"	"curl /upload/test_slow.txt" $U/upload/test_slow.txt

section "autoindex"
has   "test_a.txt" "/upload/ lists the uploads"		"curl /upload/" $U/upload/
has   "a.txt" "/files/ shows a listing"				"curl /files/" $U/files/
has   "home index" "/withindex/ shows index.html"	"curl /withindex/" $U/withindex/
check 200 "file inside /withindex"					"curl /withindex/other.txt" $U/withindex/other.txt
info  "see a listing in a browser"					"./webserv configs/default.conf, then open http://localhost:8080/files/"

section "DELETE"
check 204 "delete an uploaded file"	"curl -X DELETE /upload/test_a.txt  (-X = which method to send)" -X DELETE $U/upload/test_a.txt
check 404 "the file is gone"		"curl /upload/test_a.txt" $U/upload/test_a.txt

part "PART 2: requests that should fail"

section "static site"
check  404 "page doesn't exist"					"curl /nope" $U/nope
has    "404 - webserv" "custom 404 page"		"curl /nope" $U/nope
check  400 "% followed by non-hex"				"curl /%zz" $U/%zz
check  400 "% at the end of the URL"			"curl /%" $U/%
check  400 "%00 (null byte)"					"curl /index%00.html" $U/index%00.html
check  405 "POST on a GET-only location"		"curl -X POST -d x /" -X POST -d x $U/
header "Allow: GET" "405 says what is allowed"	"curl -X POST -d x /" -X POST -d x $U/
check  400 "path traversal"						"curl --path-as-is /../../etc/passwd" --path-as-is $U/../../etc/passwd
check  400 "path traversal, dots as %2e"		"curl /%2e%2e/%2e%2e/etc/passwd  (= /../../etc/passwd)" --path-as-is "$U/%2e%2e/%2e%2e/etc/passwd"
check  400 "path traversal, all encoded"		"curl /%2e%2e%2f%2e%2e%2fetc%2fpasswd  (= /../../etc/passwd)" --path-as-is "$U/%2e%2e%2f%2e%2e%2fetc%2fpasswd"

section "redirects: folder without /"
check  404 "folder that doesn't exist"		"curl /nofolder  (not redirected)" $U/nofolder
check  404 "file with a / after it"			"curl /about.html/  (not redirected)" $U/about.html/
check  403 "redirect to a forbidden folder"	"curl -L /indexoff  (301, then 403)" -L $U/indexoff

section "upload: multipart"
check 400 "wrong boundary"						"curl -H \"...; boundary=ABC\" --data-binary @body /upload/  (body uses XYZ)" -H "$MP; boundary=ABC" --data-binary @"$TMP/body" $U/upload/
check 400 "no boundary"							"curl -H \"$MP\" --data-binary @body /upload/" -H "$MP" --data-binary @"$TMP/body" $U/upload/
head -c -9 "$TMP/body" > "$TMP/body_noend"
check 400 "closing boundary missing"			"body without the last --XYZ-- line" -H "$MP; boundary=XYZ" --data-binary @"$TMP/body_noend" $U/upload/
check 400 "only a text field, no file"			"curl -F name=value /upload/" -F "name=value" $U/upload/
printf -- '--XYZ\r\nContent-Disposition: form-data; name="file"; filename="../../test_escape.txt"\r\n\r\nx\r\n--XYZ--\r\n' > "$TMP/body_escape"
check 201 "filename tries to leave the folder"	"filename=\"../../test_escape.txt\" in the body" -H "$MP; boundary=XYZ" --data-binary @"$TMP/body_escape" $U/upload/
[ ! -e test_escape.txt ] && [ -e www/uploads/test_escape.txt ] \
	&& ok "...but it's saved inside www/uploads" "ls www/uploads/test_escape.txt" \
	|| ko "...but it's saved inside www/uploads" "ls www/uploads/test_escape.txt  -> escaped the folder"

section "upload: raw body"
check 405 "POST outside /upload"			"curl --data-binary @raw.txt /about.html" --data-binary @"$TMP/raw.txt" $U/about.html
head -c 10485761 /dev/zero > "$TMP/too_big"
check 413 "body too big (10 MB + 1 byte)"	"curl --data-binary @too_big /upload/test_big.txt" --data-binary @"$TMP/too_big" $U/upload/test_big.txt
raw   400 "chunk longer than its size"		'"5\r\nhelloXX\r\n0\r\n\r\n"' $'POST /upload/test_bad.txt HTTP/1.1\r\n'"$CHUNKED"$'5\r\nhelloXX\r\n0\r\n\r\n'

section "autoindex"
check 403 "autoindex off, no index file"	"curl /indexoff/" $U/indexoff/

section "DELETE"
check 404 "file that's already gone"	"curl -X DELETE /upload/test_a.txt" -X DELETE $U/upload/test_a.txt
check 403 "a directory"					"curl -X DELETE /upload/" -X DELETE $U/upload/
check 405 "outside /upload"				"curl -X DELETE /index.html" -X DELETE $U/index.html

section "unknown requests"
check 501 "unknown method"				"curl -X UNKNOWN /" -X UNKNOWN $U/
raw   400 "garbage request line"		"HELLO" $'HELLO\r\n\r\n'
check 501 "unknown Transfer-Encoding"	"curl -H \"Transfer-Encoding: gzip\" /upload/test_te.txt" -H "Transfer-Encoding: gzip" $U/upload/test_te.txt
raw   505 "unsupported HTTP version"	"GET / HTTP/2.0" $'GET / HTTP/2.0\r\nHost: x\r\n\r\n'

rm -f www/uploads/test_* "www/uploads/test file.txt" test_escape.txt
alive
summary
