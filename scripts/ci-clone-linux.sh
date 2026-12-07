#!/usr/bin/env bash
# Shallow clone of a stable Linux tree for gx/build-lkl.sh and gx/build-nx.sh.
set -eu
LINUX_TAG=${LINUX_TAG:-v6.6.68}
LINUX_DIR=${LINUX_DIR:-/work/linux}
if [ -d "$LINUX_DIR/.git" ]; then
	echo "Using existing $LINUX_DIR"
	exit 0
fi
mkdir -p "$(dirname "$LINUX_DIR")"
git clone --depth 1 --branch "$LINUX_TAG" \
	https://github.com/gregkh/linux.git "$LINUX_DIR"
echo "Cloned $LINUX_TAG into $LINUX_DIR"
