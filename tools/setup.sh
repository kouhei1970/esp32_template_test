#!/usr/bin/env bash
set -euo pipefail
if ! command -v idf.py >/dev/null 2>&1; then
  echo "[!] idf.py not found. Did you run 'export.sh'?"
  exit 1
fi
echo "[OK] idf.py found: $(command -v idf.py)"
idf.py --version || true
