#!/usr/bin/env bash
# Rewrite the embedded NACP application name in a homebrew .nro (Format0 titles).
set -eu
NRO=${1:?path to .nro}
TITLE=${2:?menu title}

NAME_SIZE=512 # 0x200 bytes per language name slot
ENTRY=768     # 0x300 bytes per ApplicationTitle entry
LANGS=16

[ -n "$TITLE" ] && [ "${#TITLE}" -lt "$NAME_SIZE" ] || {
	echo "title must be 1..511 bytes"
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
[ "$nacp_size" -ge "$ENTRY" ] || {
	echo "embedded NACP is too small"
	exit 1
}
nacp_base=$((nro_size + nacp_rel))

write_name() {
	local off=$1 pad
	printf '%s' "$TITLE" | dd of="$NRO" bs=1 seek="$off" conv=notrunc status=none
	pad=$((NAME_SIZE - ${#TITLE}))
	if [ "$pad" -gt 0 ]; then
		dd if=/dev/zero of="$NRO" bs=1 seek=$((off + ${#TITLE})) count="$pad" conv=notrunc status=none
	fi
}

for ((i = 0; i < LANGS; i++)); do
	write_name $((nacp_base + i * ENTRY))
done