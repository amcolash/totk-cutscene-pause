#!/usr/bin/env bash
set -euo pipefail

REPO="amcolash/totk-cutscene-pause"
MOD_NAME="CutscenePause"

MOD_DIR="$(cd "$(dirname "$0")" && pwd)"
ROOT="${TOTK_ROOT:-$(cd "$MOD_DIR/.." && pwd)}"
MODS_DIR="${MODS_DIR:-$ROOT/game/mods}"
PY="${PY:-}"
if [[ -z "$PY" ]]; then
  if [[ -x "$ROOT/python/bin/python3" ]]; then
    PY="$ROOT/python/bin/python3"
  else
    PY="python3"
  fi
fi

CHECK_ONLY=0
FORCE=0
NO_REBUILD=0

for arg in "$@"; do
  case "$arg" in
    --check) CHECK_ONLY=1 ;;
    --force) FORCE=1 ;;
    --no-rebuild) NO_REBUILD=1 ;;
    -h|--help)
      echo "Usage: $0 [--check] [--force] [--no-rebuild]"
      echo "  --check       Only check if a newer GitHub release is available"
      echo "  --force       Reinstall even if already on the latest version"
      echo "  --no-rebuild  Skip running the totk-pc-recomp incremental rebuild"
      exit 0
      ;;
    *)
      echo "Unknown option: $arg" >&2
      exit 1
      ;;
  esac
done

VERSION_FILE="$MODS_DIR/$MOD_NAME/.version"
CURRENT=""
if [[ -f "$VERSION_FILE" ]]; then
  CURRENT="$(tr -d '[:space:]' < "$VERSION_FILE")"
fi

API_JSON="$(curl -fsSL "https://api.github.com/repos/$REPO/releases/latest")"
read -r LATEST ASSET_URL ASSET_NAME < <(
  printf '%s' "$API_JSON" | "$PY" -c '
import json, sys
data = json.load(sys.stdin)
tag = data.get("tag_name", "")
assets = [a for a in data.get("assets", []) if a.get("name", "").endswith(".zip")]
if not tag or not assets:
    sys.exit("Error: latest release is missing a tag or .zip asset")
a = assets[0]
print(tag, a["browser_download_url"], a["name"])
'
)

echo "[$MOD_NAME] current: ${CURRENT:-unknown}, latest: $LATEST ($ASSET_NAME)"

if [[ "$CHECK_ONLY" -eq 1 ]]; then
  if [[ "$CURRENT" == "$LATEST" ]]; then
    echo "[$MOD_NAME] up to date."
  else
    echo "[$MOD_NAME] update available: ${CURRENT:-unknown} -> $LATEST"
  fi
  exit 0
fi

if [[ "$FORCE" -eq 0 && "$CURRENT" == "$LATEST" ]]; then
  echo "[$MOD_NAME] already up to date ($LATEST). Use --force to reinstall."
  exit 0
fi

TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

echo "[$MOD_NAME] downloading $ASSET_NAME..."
curl -fsSL -o "$TMP_DIR/$ASSET_NAME" "$ASSET_URL"

"$PY" - "$TMP_DIR/$ASSET_NAME" "$TMP_DIR/extract" <<'PY'
import sys, zipfile
with zipfile.ZipFile(sys.argv[1]) as zf:
    zf.extractall(sys.argv[2])
PY

SRC_MOD="$TMP_DIR/extract/$MOD_NAME"
if [[ ! -d "$SRC_MOD" ]]; then
  echo "Error: expected $MOD_NAME inside zip" >&2
  exit 1
fi

mkdir -p "$MODS_DIR"
rm -rf "$MODS_DIR/$MOD_NAME"
cp -a "$SRC_MOD" "$MODS_DIR/$MOD_NAME"
printf '%s\n' "$LATEST" > "$VERSION_FILE"
echo "[$MOD_NAME] installed $LATEST to $MODS_DIR/$MOD_NAME"

if [[ "$NO_REBUILD" -eq 0 ]]; then
  if [[ -d "$ROOT/installer" && -d "$ROOT/game" ]]; then
    echo "[$MOD_NAME] running totk-pc-recomp incremental rebuild..."
    "$PY" -m installer --dest "$ROOT/game" --root "$ROOT"
  else
    echo "[$MOD_NAME] note: totk-pc-recomp root not found at $ROOT; run rebuild manually."
  fi
fi
