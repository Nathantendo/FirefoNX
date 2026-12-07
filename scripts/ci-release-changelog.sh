#!/usr/bin/env bash
# Markdown changelog for GitHub releases (commits since the newest matching tag).
set -eu
TAG_GLOB=${1:?tag glob, e.g. ci-* or v*}
EXCLUDE_TAG=${2:-}

tags=$(git tag -l "$TAG_GLOB" --sort=-v:refname)
if [ -n "$EXCLUDE_TAG" ]; then
	PREV=$(printf '%s\n' $tags | grep -v "^${EXCLUDE_TAG}$" | head -1 || true)
else
	PREV=$(printf '%s\n' $tags | head -1 || true)
fi

echo "### Changelog"
echo ""
if [ -n "$PREV" ]; then
	echo "Since \`${PREV}\`"
	echo ""
	if git log "${PREV}..HEAD" --no-merges --pretty=format:'- %s (`%h`)' | head -200 | grep -q .; then
		git log "${PREV}..HEAD" --no-merges --pretty=format:'- %s (`%h`)' | head -200
	else
		echo "- (no new commits)"
	fi
else
	echo "No prior tag matching \`${TAG_GLOB}\`"
	echo ""
	git log -20 --no-merges --pretty=format:'- %s (`%h`)' | head -20
fi
echo ""