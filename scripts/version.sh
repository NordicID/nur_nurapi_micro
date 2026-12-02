#!/usr/bin/env bash
# Version helpers for NurMicroApi.
#
#   scripts/version.sh get              Print the version defined in source/NurMicroApi.h
#   scripts/version.sh check [TAG]      Verify header, CHANGELOG.md (and TAG, e.g. v0.9.0) agree
#   scripts/version.sh notes [VERSION]  Print the CHANGELOG.md section for VERSION (default: header version);
#                                       fails if the section is missing or empty
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
HEADER="$ROOT/source/NurMicroApi.h"
CHANGELOG="$ROOT/CHANGELOG.md"

header_part() {
	sed -nE "s/^#define[[:space:]]+NUR_MICRO_API_VERSION_$1[[:space:]]+([0-9]+)[[:space:]]*$/\1/p" "$HEADER"
}

get_version() {
	local major minor patch
	major="$(header_part MAJOR)"
	minor="$(header_part MINOR)"
	patch="$(header_part PATCH)"
	if [[ -z "$major" || -z "$minor" || -z "$patch" ]]; then
		echo "error: version macros not found in $HEADER" >&2
		exit 1
	fi
	echo "$major.$minor.$patch"
}

notes() {
	local version="$1" text
	# Section body between "## [VERSION]" and the next "## [" heading or link reference,
	# with leading and trailing blank lines removed.
	text="$(awk -v head="## [$version]" '
		index($0, head) == 1 { found = 1; next }
		found && (/^## \[/ || /^\[[^]]+\]: /) { exit }
		found { sub(/\r$/, ""); print }
	' "$CHANGELOG" | sed -e '/./,$!d')"
	if [[ -z "${text//[[:space:]]/}" ]]; then
		echo "error: CHANGELOG.md has no non-empty '## [$version]' section" >&2
		exit 1
	fi
	printf '%s\n' "$text"
}

cmd="${1:-get}"
case "$cmd" in
	get)
		get_version
		;;
	check)
		version="$(get_version)"
		notes "$version" >/dev/null
		if [[ $# -ge 2 && "$2" != "v$version" ]]; then
			echo "error: tag '$2' does not match header version 'v$version'" >&2
			exit 1
		fi
		echo "version $version OK"
		;;
	notes)
		notes "${2:-$(get_version)}"
		;;
	*)
		echo "usage: $0 {get|check [TAG]|notes [VERSION]}" >&2
		exit 2
		;;
esac
