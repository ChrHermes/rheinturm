#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export PATH="$PWD/.tools/bin:$PATH"
export PLATFORMIO_CORE_DIR="$PWD/.tools/platformio"
environment=nodemcu
if [[ "${1:-}" == "--check" && $# == 1 ]]; then
  environment=nodemcu-check
elif [[ $# != 0 ]]; then
  echo "Usage: scripts/esp8266.sh [--check]" >&2
  exit 2
elif [[ ! -f firmware-esp8266/include/wifi.local.hpp ]]; then
  echo "Copy firmware-esp8266/include/wifi.example.hpp to wifi.local.hpp and set credentials locally." >&2
  exit 1
fi
pio run --project-dir firmware-esp8266 --environment "$environment"
