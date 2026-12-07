#!/bin/bash
# Builds libborealis.a for Nintendo Switch (GLFW + Mesa GLES2 + EGL).
set -eu
export DEVKITPRO=${DEVKITPRO:-/opt/devkitpro}
export PATH=$DEVKITPRO/devkitA64/bin:$DEVKITPRO/portlibs/switch/bin:$DEVKITPRO/tools/bin:$PATH

ROOT=$(cd "$(dirname "$0")/.." && pwd)
BUILD=${BOREALIS_BUILD:-$ROOT/gx/out/borealis-build}
# Same path as gx/build-nx.sh ($SRC/out/borealis-build when SRC is gx/).

if [ ! -f "$DEVKITPRO/cmake/Switch.cmake" ] && [ -f "$DEVKITPRO/opt/devkitpro/cmake/Switch.cmake" ]; then
	ln -sfn "$DEVKITPRO/opt/devkitpro/cmake" "$DEVKITPRO/cmake"
fi

cmake -S "$ROOT/gx/borealis" -B "$BUILD" \
	-DPLATFORM_SWITCH=ON \
	-DUSE_GLFW=ON \
	-DUSE_GLES2=ON \
	-DUSE_EGL=ON \
	-DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD" --target borealis -j"$(nproc)"
echo "Built $BUILD/borealis/libborealis.a"