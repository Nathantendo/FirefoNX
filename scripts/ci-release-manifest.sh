#!/usr/bin/env bash
# manifest.txt for the Switch 1 launcher (gx/launcher/update.c), same shape as scripts/release.py.
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
NRO=${1:?firefox-nx.nro path}
EXT4=${2:?firefox.ext4 path}
OUT=${3:-manifest.txt}
V=$(grep -oP '#define GX_VERSION "\K[^"]+' "$ROOT/gx/version.h")
TAG=${RELEASE_TAG:-v$V}
sha256() { sha256sum "$1" | awk '{print $1}'; }
{
	echo "version=$V"
	echo "tag=$TAG"
	echo "file=firefox-nx.nro $(stat -c%s "$NRO") $(sha256 "$NRO")"
	echo "file=firefox.ext4 $(stat -c%s "$EXT4") $(sha256 "$EXT4")"
} >"$OUT"
cat "$OUT"
