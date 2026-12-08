#!/bin/bash
# gx patches to LKL's host library sources and exported headers (warnings on
# -Wall builds). Sourced from build-lkl.sh / build-nx.sh with LKL set.
#
#   patch_lkl_virtio "$LKL/lib/virtio.c"
#   patch_lkl_icmp_header "$OUT/include/lkl/linux/icmp.h"

patch_lkl_virtio() {
	local f=$1

	[ -n "$f" ] && [ -f "$f" ] || return 0
	grep -q 'gx: strict-aliasing' "$f" && return 0
	perl -0pi -e 's/static inline void virtio_set_avail_event\(struct virtio_queue \*q, uint16_t val\)\n\{\n\t\*\(\(uint16_t \*\)&q->used->ring\[q->num\]\) = val;\n\}/static inline void virtio_set_avail_event(struct virtio_queue *q, uint16_t val)\n{\n\t\/\* gx: strict-aliasing: used->ring[num] doubles as avail event *\/\n\tmemcpy((void *)&q->used->ring[q->num], \&val, sizeof(val));\n\}/s' "$f" ||
		{ echo "patch-lkl-host.sh: virtio_set_avail_event not found in $f"; return 1; }
}

patch_lkl_icmp_header() {
	local f=$1

	[ -n "$f" ] && [ -f "$f" ] || return 0
	grep -q __icmp_pad "$f" && return 0
	perl -pi -e 's/(\s+__lkl__be16\s+)__unused;/$1__icmp_pad;/' "$f"
	grep -q __icmp_pad "$f" || perl -pi -e 's/(\s+__be16\s+)__unused;/$1__icmp_pad;/' "$f"
	grep -q __icmp_pad "$f" ||
		{ echo "patch-lkl-host.sh: icmp frag __unused field not found in $f"; return 1; }
}