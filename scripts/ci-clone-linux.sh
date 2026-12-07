#!/usr/bin/env bash
# Shallow clone of the Linux Kernel Library tree for gx/build-lkl.sh / build-nx.sh.
# Must be https://github.com/lkl/linux — mainline kernels (torvalds/gregkh) have no arch/lkl.
set -eu
LINUX_REPO=${LINUX_REPO:-https://github.com/lkl/linux.git}
LINUX_REF=${LINUX_REF:-${LINUX_TAG:-master}}
LINUX_DIR=${LINUX_DIR:-/work/linux}
if [ -d "$LINUX_DIR/.git" ]; then
	echo "Using existing $LINUX_DIR"
	exit 0
fi
mkdir -p "$(dirname "$LINUX_DIR")"
if [ "$LINUX_REF" = "master" ] || [ "$LINUX_REF" = "main" ]; then
	git clone --depth 1 "$LINUX_REPO" "$LINUX_DIR"
else
	git clone --depth 1 --branch "$LINUX_REF" "$LINUX_REPO" "$LINUX_DIR"
fi
test -d "$LINUX_DIR/arch/lkl/kernel" || {
	echo "LKL tree missing arch/lkl/kernel (wrong LINUX_REPO? use $LINUX_REPO)"
	exit 1
}
echo "Cloned $LINUX_REF from $LINUX_REPO into $LINUX_DIR"
