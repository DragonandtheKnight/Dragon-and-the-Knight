#!/usr/bin/env bash
set -euo pipefail

script="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)/scripts/release/version.sh"

check() {
  local expected=$1 actual
  shift
  actual=$(env "$@" bash "$script")
  if [[ "$actual" != "$expected" ]]; then
    printf 'Expected:\n%s\nGot:\n%s\n' "$expected" "$actual" >&2
    return 1
  fi
}

check $'version=v1.2.3\nprerelease=false' \
  GITHUB_EVENT_NAME=push GITHUB_REF_TYPE=tag GITHUB_REF_NAME=v1.2.3
check $'version=v1.2.3-rc.1\nprerelease=true' \
  GITHUB_EVENT_NAME=push GITHUB_REF_TYPE=tag GITHUB_REF_NAME=v1.2.3-rc.1
check $'version=snapshot-0123456789ab\nprerelease=false' \
  GITHUB_EVENT_NAME=workflow_dispatch GITHUB_REF_TYPE=branch \
  GITHUB_REF_NAME=main GITHUB_SHA=0123456789abcdef0123456789abcdef01234567

for tag in v1.2 v01.2.3 v1.2.3- v1.2.3-rc..1 v1.2.3+build v1.2.3/path; do
  if output=$(GITHUB_EVENT_NAME=push GITHUB_REF_TYPE=tag GITHUB_REF_NAME="$tag" bash "$script" 2>/dev/null); then
    printf 'Invalid tag accepted: %s\n' "$tag" >&2
    exit 1
  fi
  if [[ -n "$output" ]]; then
    printf 'Invalid tag produced build metadata: %s\n' "$tag" >&2
    exit 1
  fi
done

if GITHUB_EVENT_NAME=push GITHUB_REF_TYPE=branch GITHUB_REF_NAME=v1.2.3 bash "$script" >/dev/null 2>&1; then
  printf 'Branch push accepted as a release tag\n' >&2
  exit 1
fi

echo 'Release version tests passed.'
