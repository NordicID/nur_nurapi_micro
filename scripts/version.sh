#!/usr/bin/env bash
# Version helpers for NurMicroApi.
#
#   scripts/version.sh get              Print the version defined in source/NurMicroApi.h
#   scripts/version.sh check [TAG]      Verify header, CHANGELOG.md (and TAG, e.g. v0.9.0) agree
#   scripts/version.sh notes [VERSION]  Print the CHANGELOG.md section for VERSION (default: header version)
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
HEADER="$ROOT/source/NurMicroApi.h"
CHANGELOG="$ROOT/CHANGELOG.md"

header_part() {
	sed -nE "s/^#define[[:space:]]+NUR_MICRO_API_VERSION_$1[[:space:]]+([0-9]+)[[:space:]]*$/\1/p" "$HEADER"
}

get_version() {
	local major minor patch str
	major="$(header_part MAJOR)"
	minor="$(header_part MINOR)"
	patch="$(header_part PATCH)"
	str="$(sed -nE 's/^#define[[:space:]]+NUR_MICRO_API_VERSION_STR[[:space:]]+"([^"]+)".*/\1/p' "$HEADER")"
	if [[ -z "$major" || -z "$minor" || -z "$patch" ]]; then
		echo "error: version macros not found in $HEADER" >&2
		exit 1
	fi
	if [[ "$str" != "$major.$minor.$patch" ]]; then
		echo "error: NUR_MICRO_API_VERSION_STR \"$str\" does not match $major.$minor.$patch" >&2
		exit 1
	fi
	echo "$major.$minor.$patch"
}

notes() {
	local version="$1"
	awk -v ver="$version" '
		$0 ~ "^## \\[" ver "\\]" { found = 1; next }
		found && /^## \[/ { exit }
		found && /^\[[^]]+\]: / { exit }
		found { print }
	' "$CHANGELOG" | sed -e '/./,$!d' | sed -e ':a' -e '/^\n*$/{$d;N;ba' -e '}'
}

cmd="${1:-get}"
case "$cmd" in
	get)
		get_version
		;;
	check)
		version="$(get_version)"
		if ! grep -qE "^## \[$version\]" "$CHANGELOG"; then
			echo "error: CHANGELOG.md has no '## [$version]' section" >&2
			exit 1
		fi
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
