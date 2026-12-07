#!/bin/bash
# Build firefox.ext4 for the SD card from this tree + Debian arm64 Firefox ESR.
# You assemble the image locally; the app does not need a prebuilt ext4 from a
# third party. Firefox itself comes from Debian's firefox-esr:arm64 package
# (Mozilla ESR binaries built by Debian — verify with apt source / rebuild minff
# via firefox/build-minff.sh if you want tighter control).
#
# Prerequisites (same host as gx/build-pc.sh — gx/docker/Dockerfile is suitable):
#   NO_TESTS=1 bash gx/build-pc.sh     → $PC_OUT/sysroot (EGL/GLES for the image)
#
# Docker example:
#   docker build -t firefox-nx-build -f gx/docker/Dockerfile .
#   docker run -d --name fnx-build -v "$PWD":/project -v fnx-work:/work firefox-nx-build sleep infinity
#   docker exec fnx-build bash /project/scripts/build-firefox-ext4.sh --install-deps
#
# Output: gx/dist-nx/switch/firefox-nx/firefox.ext4
# Install: copy next to firefox-nx.nro on sdmc:/switch/firefox-nx/
set -eu

ROOT=$(cd "$(dirname "$0")/.." && pwd)
PC_OUT=${PC_OUT:-/work/gx-out}
OUT_DIR=${OUT_DIR:-$ROOT/gx/dist-nx/switch/firefox-nx}
SD_NAME=${SD_NAME:-firefox.ext4}

install_deps() {
	need_root=
	[ "$(id -u)" -ne 0 ] && need_root=1
	run() { if [ -n "$need_root" ]; then sudo "$@"; else "$@"; fi; }
	run dpkg --add-architecture arm64 2>/dev/null || true
	run apt-get update
	run apt-get install -y --no-install-recommends \
		qemu-user-static e2fsprogs gcc-aarch64-linux-gnu binutils-aarch64-linux-gnu \
		firefox-esr:arm64 libxkbcommon-tools xkb-data \
		fonts-dejavu-core fonts-droid-fallback fonts-noto-color-emoji \
		glib2.0-bin
}

for arg in "$@"; do
	case "$arg" in
	--install-deps) install_deps; exit 0 ;;
	-h|--help)
		sed -n '2,18p' "$0" | sed 's/^# \{0,1\}//'
		exit 0
		;;
	esac
done

if [ ! -d "$PC_OUT/sysroot" ] || [ ! -e "$PC_OUT/libgxproc.so" ]; then
	echo "Missing $PC_OUT (run: NO_TESTS=1 bash gx/build-pc.sh)"
	exit 1
fi
if [ ! -x /usr/lib/aarch64-linux-gnu/ld-linux-aarch64.so.1 ] && ! command -v qemu-aarch64-static >/dev/null; then
	echo "Install arm64 Firefox build deps (qemu-user-static, firefox-esr:arm64); try: $0 --install-deps"
	exit 1
fi
if [ ! -x /usr/lib/firefox-esr/firefox-esr ] && [ ! -e /usr/lib/aarch64-linux-gnu/firefox-esr/firefox-esr ]; then
	echo "firefox-esr:arm64 not installed (try: $0 --install-deps as root)"
	exit 1
fi

export SRC="$ROOT/gx"
# On Ubuntu without Docker/binfmt, use a Debian bookworm arm64 root + qemu-user:
#   export QEMU="qemu-aarch64 -L /path/to/bookworm-arm64"
#   bind-mount .../usr/lib/firefox-esr onto /usr/lib/firefox-esr before running.
bash "$ROOT/firefox/build-firefox.sh"

IMAGE=/work/firefox-out/firefox-full.ext4
[ -e "$IMAGE" ] || { echo "build-firefox.sh did not create $IMAGE"; exit 1; }

mkdir -p "$OUT_DIR"
cp -f "$IMAGE" "$OUT_DIR/$SD_NAME"
echo "Wrote $OUT_DIR/$SD_NAME ($(du -h "$OUT_DIR/$SD_NAME" | awk '{print $1}'))"
echo "Copy to sdmc:/switch/firefox-nx/$SD_NAME beside firefox-nx.nro"
