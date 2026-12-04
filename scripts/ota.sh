#!/bin/sh
set -e
HOST="${CLOCK_HOST:-neonclock.local}"
BIN="${1:-.pio/build/esp32-s3-n16r8/firmware.bin}"
if [ -n "$CLOCK_TOKEN" ]; then AUTH="Authorization: Bearer $CLOCK_TOKEN"; else AUTH="X-No-Auth: 1"; fi
COOKIE="${CLOCK_COOKIE:-/dev/null}"
curl --fail-with-body -sS -H "$AUTH" -b "$COOKIE" -F "fw=@$BIN" "http://$HOST/api/ota"
echo
