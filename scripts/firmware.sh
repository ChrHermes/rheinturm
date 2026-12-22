#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
args=()
if [[ ${1:-esp32s3} == esp32 ]]; then
  args=(-B build-esp32 -D IDF_TARGET=esp32 -D SDKCONFIG="$PWD/firmware/build-esp32/sdkconfig"
        -D RHEINTURM_LED_GPIO="${2:?LED GPIO required}")
elif [[ ${1:-esp32s3} != esp32s3 ]]; then
  echo "Usage: $0 [esp32s3 | esp32 LED_GPIO]" >&2
  exit 2
fi
(cd frontend && npm ci && npm run check && npm run build)
python3 scripts/embed.py
export PATH="$PWD/.tools/bin:$PATH"
export IDF_TOOLS_PATH="${IDF_TOOLS_PATH:-$PWD/.tools/idf-tools}"
export IDF_PATH="${IDF_PATH:-$PWD/.tools/esp-idf}"
source "$IDF_PATH/export.sh" >/dev/null
cd firmware
idf.py "${args[@]}" build size
