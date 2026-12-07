#!/bin/bash
# Build firefox-nx.nro (FirefoNX) for the original Nintendo Switch (devkitPro
# libnx + Mesa GLES), not Switch 2 (ounce-devkit).
#
# Prerequisites:
#   - devkitPro with switch-dev (devkitA64, libnx, portlibs/switch, switch-glfw,
#     switch-mesa) and cmake (builds the Borealis launcher UI; GX_USE_BOREALIS=0
#     restores the legacy framebuffer launcher)
#   - LKL kernel built: bash gx/build-lkl.sh (Debian aarch64 cross tools)
#   - PC guest stubs: NO_TESTS=1 bash gx/build-pc.sh
#   - profile.ext4.gz in $PC_OUT (from build-chromium.sh or mke2fs; see below)
#
# In Docker (recommended upstream):
#   docker run -d --name lkl-gx-nx -v <repo>:/project -v lklwork:/work \
#       devkitpro/devkita64:latest sleep infinity
#   docker exec lkl-gx-nx apt-get install -y flex bison bc libelf-dev cpio rsync \
#       build-essential python3 gcc-aarch64-linux-gnu
#   docker exec lkl-gx-nx bash /project/gx/build-lkl.sh
#   docker exec lkl-gx-nx bash -c 'NO_TESTS=1 bash /project/gx/build-pc.sh'
#   docker exec lkl-gx-nx bash /project/scripts/build-switch1.sh
#
# Do not set SWITCH2=1. Output: gx/dist-nx/switch/firefox-nx/firefox-nx.nro
set -eu

ROOT=$(cd "$(dirname "$0")/.." && pwd)
PC_OUT=${PC_OUT:-/work/gx-out}

if [ -n "${SWITCH2:-}" ]; then
	echo "Unset SWITCH2 for Switch 1 (use: SWITCH2=1 only for Switch 2 / ounce-devkit)"
	exit 1
fi

export DEVKITPRO=${DEVKITPRO:-/opt/devkitpro}
if [ ! -e "$DEVKITPRO/libnx/switch.specs" ]; then
	echo "devkitPro libnx not found at $DEVKITPRO (install switch-dev)"
	exit 1
fi

if [ ! -e "$PC_OUT/libgxproc.so" ]; then
	echo "Run: NO_TESTS=1 bash gx/build-pc.sh  (PC_OUT=$PC_OUT)"
	exit 1
fi

if [ ! -e "$PC_OUT/profile.ext4.gz" ]; then
	if [ ! -e "$PC_OUT/profile.ext4" ]; then
		echo "Creating empty $PC_OUT/profile.ext4 (256M)"
		mkdir -p "$PC_OUT"
		mke2fs -q -t ext4 -L profile "$PC_OUT/profile.ext4" 256M
	fi
	gzip -9 -k -f "$PC_OUT/profile.ext4"
fi

if [ ! -e "$PC_OUT/egl.list" ] || [ ! -e "$PC_OUT/gles.list" ]; then
	echo "Generating EGL/GLES thunk lists from host headers"
	thunks() { grep -ohE "$1 [a-zA-Z0-9]+" "${@:2}" | awk '{ print $2 }' | sort -u |
		grep -vx eglGetProcAddress | sed 's/.*/GX_THUNK(&)/'; }
	thunks EGLAPIENTRY /usr/include/EGL/egl.h >"$PC_OUT/egl.list"
	thunks GL_APIENTRY /usr/include/GLES2/gl2.h /usr/include/GLES3/gl32.h >"$PC_OUT/gles.list"
fi

export LINUX=${LINUX:-/work/linux}
export PATH=$DEVKITPRO/devkitA64/bin:$DEVKITPRO/tools/bin:$PATH
exec bash "$ROOT/gx/build-nx.sh"