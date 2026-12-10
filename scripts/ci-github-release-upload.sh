#!/bin/bash
# Create or refresh a GitHub release and upload assets. Retries large uploads
# when the API returns 5xx (seen uploading ~550 MB firefox.ext4).
set -eu
TAG=${1:?tag}
TITLE=${2:?title}
TARGET=${3:?target commit}
NOTES=${4:?notes file}
PRERELEASE=${5:-1}
shift 5

upload_file() {
	local f=$1
	local attempts=0

	while [ "$attempts" -lt 6 ]; do
		if gh release upload "$TAG" "$f" --clobber; then
			return 0
		fi
		attempts=$((attempts + 1))
		echo "retry $attempts uploading $(basename "$f")"
		sleep $((attempts * 25))
	done
	echo "failed to upload $f"
	return 1
}

pr_args=()
[ "$PRERELEASE" = 1 ] && pr_args=(--prerelease)

if gh release view "$TAG" >/dev/null 2>&1; then
	gh release edit "$TAG" --title "$TITLE" "${pr_args[@]}" --notes-file "$NOTES"
else
	attempts=0
	while [ "$attempts" -lt 4 ]; do
		if gh release create "$TAG" --title "$TITLE" --target "$TARGET" "${pr_args[@]}" --notes-file "$NOTES"; then
			break
		fi
		attempts=$((attempts + 1))
		echo "retry $attempts creating release $TAG"
		sleep $((attempts * 15))
		[ "$attempts" -ge 4 ] && exit 1
	done
fi

for f in "$@"; do
	[ -e "$f" ] || { echo "missing $f"; exit 1; }
	upload_file "$f"
done