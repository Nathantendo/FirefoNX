#!/usr/bin/env bash
# Download the pinned Firefox Ounce root image and install it as firefox.ext4.
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
# shellcheck source=firefox-ext4-ounce.env
. "$ROOT/scripts/firefox-ext4-ounce.env"
OUT_DIR=${OUT_DIR:-$ROOT/gx/dist-nx/switch/firefox-nx}
SD_NAME=${SD_NAME:-firefox.ext4}
DEST="$OUT_DIR/$SD_NAME"
CACHE=${CACHE:-/tmp/firefox-ext4-ounce.cache}
SRC="$CACHE/firefox-full.ext4"

mkdir -p "$OUT_DIR" "$CACHE"
if [ ! -f "$SRC" ] || [ "$(sha256sum "$SRC" | awk '{print $1}')" != "$OUNCE_EXT4_SHA256" ]; then
	echo "Fetching $OUNCE_EXT4_URL"
	curl -fsSL -o "$SRC.part" "$OUNCE_EXT4_URL"
	mv -f "$SRC.part" "$SRC"
fi
got=$(sha256sum "$SRC" | awk '{print $1}')
[ "$got" = "$OUNCE_EXT4_SHA256" ] || {
	echo "SHA-256 mismatch (got $got, want $OUNCE_EXT4_SHA256)"
	exit 1
}
size=$(stat -c%s "$SRC")
[ "$size" = "$OUNCE_EXT4_SIZE" ] || {
	echo "Size mismatch (got $size, want $OUNCE_EXT4_SIZE)"
	exit 1
}
cp -f "$SRC" "$DEST"
echo "Wrote $DEST ($size bytes, sha256=$got)"