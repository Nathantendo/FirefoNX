#!/usr/bin/env bash
# Set the embedded NACP display version in a homebrew .nro (offset 0x3060, 16 bytes).
set -eu
NRO=${1:?path to .nro}
VERSION=${2:?display version}

VERSION_SIZE=16 # 0x10 bytes in NACP
VERSION_OFF=12384 # 0x3060

[ -n "$VERSION" ] && [ "${#VERSION}" -le "$VERSION_SIZE" ] || {
	echo "version must be 1..16 bytes"
	exit 1
}

le32() {
	od -An -tu4 -j "$1" -N 4 "$NRO" | tr -d ' \n'
}

le64() {
	od -An -tu8 -j "$1" -N 8 "$NRO" | tr -d ' \n'
}

bytes_at() {
	dd if="$NRO" bs=1 skip="$1" count="$2" status=none 2>/dev/null
}

[ "$(bytes_at 16 4)" = "NRO0" ] || {
	echo "not an NRO0 file"
	exit 1
}

nro_size=$(le32 24)
aset_off=$nro_size
[ "$(bytes_at "$aset_off" 4)" = "ASET" ] || {
	echo "missing NRO ASET section"
	exit 1
}

nacp_rel=$(le64 $((aset_off + 24)))
nacp_size=$(le64 $((aset_off + 32)))
need=$((VERSION_OFF + VERSION_SIZE))
[ "$nacp_size" -ge "$need" ] || {
	echo "embedded NACP is too small for display version"
	exit 1
}

off=$((nro_size + nacp_rel + VERSION_OFF))
printf '%s' "$VERSION" | dd of="$NRO" bs=1 seek="$off" conv=notrunc status=none
pad=$((VERSION_SIZE - ${#VERSION}))
if [ "$pad" -gt 0 ]; then
	dd if=/dev/zero of="$NRO" bs=1 seek=$((off + ${#VERSION})) count="$pad" conv=notrunc status=none
fi