#!/usr/bin/env bash
# Builds releases/firefox-nx-<version>-source.zip: tracked source only (no releases/).
# Submodule third_party/borealis is expanded at the commit recorded in the parent repo.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VERSION="$(grep -oP '#define GX_VERSION "\K[^"]+' "$ROOT/gx/version.h")"
OUT="$ROOT/releases/firefox-nx-${VERSION}-source.zip"
PREFIX="firefox-nx-${VERSION}-source"
TMP="$(mktemp -d)"

cleanup() { rm -rf "$TMP"; }
trap cleanup EXIT

WORK="$TMP/$PREFIX"
mkdir -p "$WORK"

cd "$ROOT"
git archive HEAD -- . ':(exclude)releases' | tar -x -C "$WORK"

SUB="$ROOT/third_party/borealis"
if [[ -f "$SUB/.git" || -d "$SUB/.git" ]]; then
	mkdir -p "$WORK/third_party/borealis"
	git -C "$SUB" archive HEAD | tar -x -C "$WORK/third_party/borealis"
	{
		echo "third_party/borealis=$(git -C "$SUB" rev-parse HEAD)"
		echo "parent=$(git rev-parse HEAD)"
		echo "version=$VERSION"
	} >"$WORK/SOURCE_BUNDLE.txt"
fi

rm -f "$OUT"
(
	cd "$TMP"
	zip -r -9 -y "$(basename "$OUT")" "$PREFIX"
)
mv "$TMP/$(basename "$OUT")" "$OUT"
echo "Wrote $OUT ($(du -h "$OUT" | awk '{print $1}'))"