#!/bin/bash

cd "$(dirname "${BASH_SOURCE[0]}")/.." || exit 1

WEBSERV=./webserv
PASS=0
FAIL=0
PID=
LOG=$(mktemp)
TMP=$(mktemp -d)
PORT=8080

GREEN=$'\033[32m'; RED=$'\033[31m'; BOLD=$'\033[1m'; RESET=$'\033[0m'

R_STATUS=(); R_TEXT=(); R_CTX=()

ok() { PASS=$((PASS + 1)); R_STATUS+=("${GREEN}OK${RESET}  "); R_TEXT+=("$1"); R_CTX+=("$2"); }
ko() { FAIL=$((FAIL + 1)); R_STATUS+=("${RED}FAIL${RESET}"); R_TEXT+=("$1"); R_CTX+=("$2"); }
info() { R_STATUS+=("${BOLD}INFO${RESET}"); R_TEXT+=("$1"); R_CTX+=("$2"); }

flush() {
	local i width=0
	for i in "${!R_TEXT[@]}"; do
		[ ${#R_TEXT[i]} -gt $width ] && width=${#R_TEXT[i]}
	done
	for i in "${!R_TEXT[@]}"; do
		if [ -n "${R_CTX[i]}" ]; then
			printf '%s %-*s | %s\n' "${R_STATUS[i]}" $width "${R_TEXT[i]}" "${R_CTX[i]}"
		else
			printf '%s %s\n' "${R_STATUS[i]}" "${R_TEXT[i]}"
		fi
	done
	R_STATUS=(); R_TEXT=(); R_CTX=()
}

section() { flush; echo; echo "${BOLD}== $1${RESET}"; }
part()    { flush; echo; echo "${BOLD}################ $1${RESET}"; }
group()   { flush; echo; echo "${BOLD}-------- $1${RESET}"; }

cleanup() {
	if [ -n "$PID" ]; then kill "$PID" 2>/dev/null; wait "$PID" 2>/dev/null; fi
	rm -rf "$LOG" "$TMP"
}
trap cleanup EXIT

start() {
	local conf=$1 port i; shift
	[ -x "$WEBSERV" ] || { echo "no $WEBSERV: run make first"; exit 1; }
	for port in "$@"; do
		if (exec 3<>/dev/tcp/127.0.0.1/"$port") 2>/dev/null; then
			echo "port $port is already in use: stop the other webserv first"; exit 1
		fi
	done
	$VALGRIND "$WEBSERV" "$conf" > "$LOG" 2>&1 &
	PID=$!
	for port in "$@"; do
		for i in $(seq 50); do
			kill -0 "$PID" 2>/dev/null || { echo "webserv exited:"; cat "$LOG"; exit 1; }
			(exec 3<>/dev/tcp/127.0.0.1/"$port") 2>/dev/null && break
			sleep 0.1
		done
	done
	echo "webserv running: $conf (pid $PID)"
}

check() {
	local want=$1 desc=$2 ctx=$3 got; shift 3
	got=$(curl -s -o /dev/null -w '%{http_code}' --max-time 5 "$@")
	[ "$got" = "$want" ] && ok "$want $desc" "$ctx" || ko "$want $desc" "$ctx  -> received $got"
}

has() {
	local text=$1 desc=$2 ctx=$3; shift 3
	curl -s --max-time 5 "$@" | grep -qF -- "$text" \
		&& ok "$desc" "$ctx -> has \"$text\"" || ko "$desc" "$ctx -> body lacks \"$text\""
}

lacks() {
	local text=$1 desc=$2 ctx=$3; shift 3
	curl -s --max-time 5 "$@" | grep -qF -- "$text" \
		&& ko "$desc" "$ctx -> body has \"$text\"" || ok "$desc" "$ctx -> no \"$text\""
}

header() {
	local text=$1 desc=$2 ctx=$3; shift 3
	curl -s -o /dev/null -D - --max-time 5 "$@" | grep -qiF -- "$text" \
		&& ok "$desc" "$ctx -> $text" || ko "$desc" "$ctx -> no header \"$text\""
}

raw() {
	local want=$1 desc=$2 ctx=$3 req=$4 line got
	if ! exec 3<>/dev/tcp/127.0.0.1/"$PORT"; then ko "$want $desc" "$ctx  -> cannot connect"; return; fi
	printf '%s' "$req" >&3
	IFS= read -r -t 3 line <&3
	exec 3<&- 3>&-
	got=$(echo "$line" | cut -d' ' -f2)
	[ "$got" = "$want" ] && ok "$want $desc" "$ctx" || ko "$want $desc" "$ctx  -> received '${line%$'\r'}'"
}

slow() {
	local want=$1 desc=$2 ctx=$3 req=$4 line got i before after
	before=$(grep -c "buffered" "$LOG")
	if ! exec 3<>/dev/tcp/127.0.0.1/"$PORT"; then ko "$want $desc" "$ctx  -> cannot connect"; return; fi
	for ((i = 0; i < ${#req}; i++)); do
		printf '%s' "${req:i:1}" >&3
		sleep 0.01
	done
	IFS= read -r -t 3 line <&3
	exec 3<&- 3>&-
	after=$(grep -c "buffered" "$LOG")
	got=$(echo "$line" | cut -d' ' -f2)
	ctx="$ctx -> ${#req} bytes, server read it in $((after - before + 1)) pieces"
	[ "$got" = "$want" ] && ok "$want $desc" "$ctx" || ko "$want $desc" "$ctx  -> received '${line%$'\r'}'"
}

alive() {
	kill -0 "$PID" 2>/dev/null && ok "server still running" "kill -0 $PID" || { ko "server died"; flush; cat "$LOG"; }
}

summary() {
	flush
	echo
	echo "${BOLD}$PASS passed, $FAIL failed${RESET}"
	[ "$FAIL" -eq 0 ]
}
