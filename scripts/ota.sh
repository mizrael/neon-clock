#!/bin/sh
set -e
HOST="${CLOCK_HOST:-neonclock.local}"
BIN="${1:-.pio/build/neonclock-24/firmware.bin}"
COOKIE="${CLOCK_COOKIE:-/dev/null}"
curl --fail-with-body -sS -b "$COOKIE" -F "fw=@$BIN" "http://$HOST/api/ota"
echo
