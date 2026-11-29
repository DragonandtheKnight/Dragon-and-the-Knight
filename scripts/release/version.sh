#!/usr/bin/env bash
set -euo pipefail

if [[ "$GITHUB_EVENT_NAME" == workflow_dispatch ]]; then
  version="snapshot-${GITHUB_SHA:0:12}"
else
  version="$GITHUB_REF_NAME"
fi
printf 'version=%s\nprerelease=false\n' "$version"
