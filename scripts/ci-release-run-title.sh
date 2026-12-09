#!/usr/bin/env bash
# Title shown in GitHub Actions run list (when run-name is empty) and on releases.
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