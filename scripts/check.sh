#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export PATH="$PWD/.tools/bin:$PATH"
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
python3 simulator/tests/integration.py
python3 simulator/tests/persistence.py
python3 scripts/test_wifi.py
.tools/bin/python scripts/schemas.py
(cd frontend && npm ci && npm run check && npm run lint && npm run test && npm run build && npm run e2e)
