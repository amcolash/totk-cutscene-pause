#!/usr/bin/env bash
set -euo pipefail

MOD="$(cd "$(dirname "$0")" && pwd)"
ROOT="${TOTK_ROOT:-$(cd "$MOD/.." && pwd)}"
LOG="$MOD/build/installer.log"

"$MOD/build.sh"

echo "Running headless totk-pc-recomp incremental rebuild (log: $LOG)..."
"$ROOT/python/bin/python3" -m installer --dest "$ROOT/game" --root "$ROOT" > "$LOG" 2>&1

echo "--- installer.log (last 8 lines) ---"
tail -n 8 "$LOG"
echo "--- game/build-cache/plugins.status ---"
cat "$ROOT/game/build-cache/plugins.status" 2>/dev/null || true
