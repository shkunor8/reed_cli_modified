#!/bin/bash
# Send one shell command through a running UART skill server and print the reply.
#
# usage: tools/uartcmd.sh <server-port> <command> [expect-regex] [timeout_s]
#   e.g. tools/uartcmd.sh 8102 "ot state"
#
# SKILLS_DIR overrides the skills location (default ~/.claude/skills).
set -euo pipefail

if [ $# -lt 2 ]; then
	echo "usage: $0 <server-port> <command> [expect-regex] [timeout_s]" >&2
	exit 2
fi

SKILLS_DIR=${SKILLS_DIR:-$HOME/.claude/skills}
SERVER=$SKILLS_DIR/nordicsemi-uart-monitor/scripts/uart_server.py
PORT=$1
TEXT=$2
EXPECT=${3:-'uart:~\$'}
TIMEOUT=${4:-5}

TOKEN="$(python3 "$SERVER" token --port-num "$PORT")"
BODY=$(python3 -c 'import json,sys; print(json.dumps({"text": sys.argv[1], "expect": sys.argv[2], "timeout_s": float(sys.argv[3])}))' \
	"$TEXT" "$EXPECT" "$TIMEOUT")

# The NCS toolchain's LD_LIBRARY_PATH breaks the system curl.
env -u LD_LIBRARY_PATH curl -sS -H "X-UART-Token: $TOKEN" -H 'Content-Type: application/json' \
	-d "$BODY" "http://127.0.0.1:$PORT/send" |
	python3 -c '
import json, sys
d = json.load(sys.stdin)
for line in d.get("lines", []):
    print(line["text"])
if d.get("matched") is False:
    print("[no match]")'
