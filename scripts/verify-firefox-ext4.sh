#!/usr/bin/env bash
# Verify firefox.ext4 invariants (Ounce-compatible runtime on Switch hardware).
set -eu
IMG=${1:?path to firefox.ext4}
STRICT=
[ "${2:-}" = --strict ] && STRICT=1
ROOT=$(cd "$(dirname "$0")/.." && pwd)
# shellcheck source=firefox-ext4-ounce.env
. "$ROOT/scripts/firefox-ext4-ounce.env"

stat_one() {
	debugfs -R "stat $1" "$IMG" 2>/dev/null | grep -q '^Inode:'
}

must_path() {
	stat_one "$1" || {
		echo "missing $1"
		exit 1
	}
}

SIZE=$(stat -c%s "$IMG")
[ "$SIZE" -ge 400000000 ] || {
	echo "image too small: $SIZE"
	exit 1
}

LIBS=$(debugfs -R "ls -l lib" "$IMG" 2>/dev/null | grep -c '\.so' || true)
[ "$LIBS" -ge 100 ] || {
	echo "too few libraries in /lib ($LIBS)"
	exit 1
}

TMP=$(mktemp)
trap 'rm -f "$TMP"' EXIT

for must in libEGL.so.1 libGLESv2.so.2 ld-linux-aarch64.so.1 libasound.so.2; do
	must_path "/lib/$must"
done
must_path /usr/lib/firefox-esr/firefox-esr
must_path /usr/lib/firefox-esr/mozilla.cfg
must_path /usr/lib/firefox-esr/defaults/pref/autoconfig.js
must_path /etc/ssl/certs/ca-certificates.crt
must_path /usr/share/gx/keymap.xkb

debugfs -R "dump /lib/libasound.so.2 $TMP" "$IMG" >/dev/null 2>&1 || true
strings "$TMP" | grep -q gx_audio_stream_open || {
	echo "/lib/libasound.so.2 is not gx's shim (missing gx_audio_stream_open)"
	exit 1
}

sha=$(sha256sum "$IMG" | awk '{print $1}')
if [ "$sha" = "$OUNCE_EXT4_SHA256" ]; then
	echo "firefox.ext4: canonical Ounce image ($SIZE bytes, /lib: $LIBS files)"
else
	echo "firefox.ext4: $SIZE bytes, /lib: $LIBS files, sha256=$sha"
	if [ -n "$STRICT" ]; then
		echo "expected pinned sha256 $OUNCE_EXT4_SHA256"
		exit 1
	fi
	echo "note: sha256 differs from pinned Ounce reference $OUNCE_EXT4_SHA256"
fi
sha256sum "$IMG"