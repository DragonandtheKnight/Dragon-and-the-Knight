#!/usr/bin/env bash
set -euo pipefail

prerelease=false
if [[ "$GITHUB_EVENT_NAME" == workflow_dispatch ]]; then
  version="snapshot-${GITHUB_SHA:0:12}"
elif [[ "$GITHUB_EVENT_NAME" == push && "$GITHUB_REF_TYPE" == tag ]]; then
  version="$GITHUB_REF_NAME"
  pattern='^v(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(-[0-9A-Za-z-]+(\.[0-9A-Za-z-]+)*)?$'
  if [[ ! "$version" =~ $pattern ]]; then
    echo '::error::Expected a release tag like v1.2.3 or v1.2.3-rc.1.' >&2
    exit 1
  fi
  if [[ "$version" == *-* ]]; then
    prerelease=true
  fi
else
  echo '::error::Release builds must come from a tag push or a manual run.' >&2
  exit 1
fi
printf 'version=%s\nprerelease=%s\n' "$version" "$prerelease"
