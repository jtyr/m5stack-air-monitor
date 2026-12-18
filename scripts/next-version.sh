#!/usr/bin/env bash
# Prints the next release tag (vX.Y.Z) worked out from the Conventional
# Commits since the last tag, or nothing when no release is due.
#
#   feat:                         minor
#   fix:, perf:                   patch
#   type!: or BREAKING CHANGE:    major (minor while the version is 0.x)
#   anything else (ci:, docs:...) no release

set -euo pipefail

last=$(git describe --tags --abbrev=0 --match 'v[0-9]*.[0-9]*.[0-9]*' 2>/dev/null || true)
range=HEAD
if [[ -n $last ]]; then
  range="$last..HEAD"
fi

# 0 = none, 1 = patch, 2 = minor, 3 = major
bump=0
while IFS= read -r -d '' msg; do
  subject=${msg%%$'\n'*}
  level=0
  if [[ $subject =~ ^[a-z]+(\([^\)]*\))?!: ]] || [[ $msg =~ (^|$'\n')BREAKING[\ -]CHANGE: ]]; then
    level=3
  elif [[ $subject =~ ^feat(\([^\)]*\))?: ]]; then
    level=2
  elif [[ $subject =~ ^(fix|perf)(\([^\)]*\))?: ]]; then
    level=1
  fi
  if ((level > bump)); then
    bump=$level
  fi
done < <(git log -z --format=%B "$range")

if ((bump == 0)); then
  exit 0
fi

version=${last#v}
version=${version:-0.0.0}
IFS=. read -r major minor patch <<<"$version"

if ((bump == 3 && major == 0)); then
  bump=2
fi

case $bump in
  3) major=$((major + 1)); minor=0; patch=0 ;;
  2) minor=$((minor + 1)); patch=0 ;;
  1) patch=$((patch + 1)) ;;
esac

echo "v$major.$minor.$patch"
