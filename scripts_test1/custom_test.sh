#!/bin/bash
source "$(dirname "$0")/lib.sh"
U=http://localhost:8040

part "PART 1: static site (expanded)"

section "static site"
check  200 "home page"                                      "curl /" $U/
check  200 "about page"                                     "curl /pages/about.html" $U/pages/about.html
header "Content-Type: text/css" "css has the right type"    "curl /style.css" $U/style.css
header "Content-Type: image/jpeg" "jpeg has the right type" "curl /images/Orange_cat.jpeg" $U/images/Orange_cat.jpeg
check  200 "double slash is merged"                         "curl --path-as-is //pages/about.html" --path-as-is $U//pages/about.html
check  200 "/./ is removed"                                 "curl --path-as-is /./pages/about.html" --path-as-is $U/./pages/about.html
check  200 "%2e is decoded to ."                            "curl /pages/about%2ehtml" $U/pages/about%2ehtml
check  200 "%61 is decoded to a"                            "curl /pages/%61bout.html" $U/pages/%61bout.html
slow   200 "request sent 1 byte at a time"                  '"GET /pages/about.html HTTP/1.1\r\nHost: x\r\n\r\n"' $'GET /pages/about.html HTTP/1.1\r\nHost: x\r\n\r\n'

section "basic errors"
check  404 "page doesn't exist"                             "curl /nope" $U/nope
check  405 "POST on a GET-only location"                    "curl -X POST -d x /" -X POST -d x $U/
check  400 "path traversal"                                 "curl --path-as-is /../../etc/passwd" --path-as-is $U/../../etc/passwd

summary
