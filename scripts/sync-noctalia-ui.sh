#!/usr/bin/env bash
# Refresh the vendored Noctalia UI library from a local checkout, then apply
# the local patches stored in vendor/patches/.
#
# Usage: scripts/sync-noctalia-ui.sh [path-to-noctalia/lib]
set -euo pipefail

ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
SOURCE="${1:-$HOME/Projects/noctalia/lib}"
DEST="$ROOT/vendor/noctalia-ui"
PATCHES="$ROOT/vendor/patches"

if [[ ! -d "$SOURCE" ]]; then
  echo "error: source not found: $SOURCE" >&2
  exit 1
fi

metadata="$(mktemp -d)"
trap 'rm -rf "$metadata"' EXIT
for file in VENDORED.md VERSION; do
  if [[ -f "$DEST/$file" ]]; then
    cp "$DEST/$file" "$metadata/$file"
  fi
done

rm -rf "$DEST"
mkdir -p "$DEST"
cp -a "$SOURCE/." "$DEST/"
chmod -R u+w "$DEST"

for patch_file in "$PATCHES"/*.patch; do
  [[ -e "$patch_file" ]] || continue
  echo "Applying $(basename "$patch_file")"
  patch -d "$DEST" -p1 --forward --batch < "$patch_file"
done

for file in VENDORED.md VERSION; do
  if [[ -f "$metadata/$file" ]]; then
    cp "$metadata/$file" "$DEST/$file"
  fi
done

# The Nix store preserves old upstream mtimes; bump them so incremental
# Meson builds recompile the refreshed library instead of reusing stale objects.
find "$DEST" -type f -exec touch {} +

echo "Synced $DEST from $SOURCE and applied $(ls "$PATCHES"/*.patch 2>/dev/null | wc -l) patch(es)."
