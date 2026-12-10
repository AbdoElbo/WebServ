#!/bin/bash
source "$(dirname "$0")/lib.sh"
[ -x "$WEBSERV" ] || { echo "no $WEBSERV: run make first"; exit 1; }

refused() {
	local desc=$1 out code; shift
	out=$(timeout 5 $VALGRIND "$WEBSERV" "$@" 2>&1); code=$?
	if [ $code -eq 124 ]; then ko "$desc: server started instead of refusing"
	elif [ $code -eq 0 ]; then ko "$desc: exit code 0"
	else ok "$(printf '%-28s' "$desc") $out"; fi
}

section "configs/bad/"
for f in configs/bad/*.conf; do
	refused "$(basename "$f" .conf)" "$f"
done

section "arguments"
refused "file doesn't exist"   configs/bad/nope.conf
refused "directory"            configs/bad/
refused "too many arguments"	configs/bad/empty.conf extra

summary
