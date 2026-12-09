#!/usr/bin/env bash
# Actions run list title on push (whitespace run-name → commit subject). CI release notes "Build" line.
set -eu

if [ "${GITHUB_EVENT_NAME}" = workflow_dispatch ]; then
	printf 'Manual release #%s' "${GITHUB_RUN_NUMBER}"
	exit 0
fi

case "${GITHUB_REF}" in
refs/tags/*)
	printf '%s' "${GITHUB_REF_NAME}"
	;;
*)
	git log -1 --format=%s
	;;
esac