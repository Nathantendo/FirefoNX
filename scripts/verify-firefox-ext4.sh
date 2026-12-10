#!/usr/bin/env bash
# Verify firefox.ext4 invariants for gx/FirefoNX on Switch hardware.
set -eu
IMG=${1:?path to firefox.ext4}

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
# Debian/bookworm CI closure is ~130 /lib entries; ounce v0.1.0 was ~158 on older
# packages. Required paths below are the real parity gate.
[ "$LIBS" -ge 120 ] || {
	echo "too few libraries in /lib ($LIBS)"
	exit 1
}

TMP=$(mktemp)
trap 'rm -f "$TMP"' EXIT

for must in \
	libEGL.so.1 libGLESv2.so.2 ld-linux-aarch64.so.1 libasound.so.2 \
	libnss3.so libnspr4.so libsoftokn3.so libgxproc.so libpulse.so.0; do
	must_path "/lib/$must"
done
for must in \
	/usr/lib/firefox-esr/firefox-esr \
	/usr/lib/firefox-esr/mozilla.cfg \
	/usr/lib/firefox-esr/defaults/pref/autoconfig.js \
	/etc/ssl/certs/ca-certificates.crt \
	/usr/share/gx/keymap.xkb \
	/usr/lib/aarch64-linux-gnu/libavcodec.so.59 \
	/usr/lib/aarch64-linux-gnu/libavutil.so.57; do
	must_path "$must"
done

debugfs -R "dump /lib/libasound.so.2 $TMP" "$IMG" >/dev/null 2>&1 || true
strings "$TMP" | grep -q gx_audio_stream_open || {
	echo "/lib/libasound.so.2 is not gx's shim (missing gx_audio_stream_open)"
	exit 1
}

sha=$(sha256sum "$IMG" | awk '{print $1}')
echo "firefox.ext4: $SIZE bytes, /lib: $LIBS files, sha256=$sha"
sha256sum "$IMG"