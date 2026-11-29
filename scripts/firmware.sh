#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
(cd frontend && npm ci && npm run check && npm run build)
python3 scripts/embed.py
export PATH="$PWD/.tools/bin:$PATH"
export IDF_TOOLS_PATH="${IDF_TOOLS_PATH:-$PWD/.tools/idf-tools}"
export IDF_PATH="${IDF_PATH:-$PWD/.tools/esp-idf}"
source "$IDF_PATH/export.sh" >/dev/null
cd firmware
idf.py build
idf.py size
