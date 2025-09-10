#!/usr/bin/env bash
set -euo pipefail
PORT=${1:-/dev/tty.usbmodem*}
idf.py -p "$PORT" monitor
