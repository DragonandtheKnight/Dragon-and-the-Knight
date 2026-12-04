#!/usr/bin/env bash
# Runs every test executable once under Valgrind Memcheck and writes one log
# per executable plus a summary. Exits 1 if any executable has a memory error,
# a definite or indirect leak, or a failing test.
#
# Usage: scripts/valgrind_memcheck.sh <build-dir> <report-dir>
set -euo pipefail

build_dir=${1:?usage: valgrind_memcheck.sh <build-dir> <report-dir>}
report_dir=${2:?usage: valgrind_memcheck.sh <build-dir> <report-dir>}
mkdir -p "$report_dir"
report_dir=$(cd "$report_dir" && pwd)

# ctest knows every test executable; each gtest case is its own ctest test, so
# keep one entry per executable to start Valgrind once per binary.
mapfile -t executables < <(
  ctest --test-dir "$build_dir" --show-only=json-v1 |
    python3 -c '
import json, sys
seen = []
for test in json.load(sys.stdin)["tests"]:
    command = test.get("command") or []
    if command and command[0] not in seen:
        seen.append(command[0])
print("\n".join(seen))
'
)

if [ "${#executables[@]}" -eq 0 ]; then
  echo "No test executables found in $build_dir" >&2
  exit 1
fi

summary="$report_dir/summary.md"
{
  echo "## Valgrind Memcheck"
  echo
  echo "| Test executable | Result | Errors | Definitely lost | Indirectly lost |"
  echo "|---|---|---|---|---|"
} > "$summary"

failed=0
for executable in "${executables[@]}"; do
  name=$(basename "$executable")
  log="$report_dir/$name.txt"
  echo "::group::$name"
  status=0
  (cd "$(dirname "$executable")" &&
    valgrind --tool=memcheck --leak-check=full --show-leak-kinds=all \
      --errors-for-leak-kinds=definite,indirect --track-origins=yes \
      --error-exitcode=99 --log-file="$log" \
      "$executable" --gtest_brief=1) || status=$?
  echo "::endgroup::"

  # Valgrind leaves out the leak lines when nothing leaked.
  errors=$(grep -oP 'ERROR SUMMARY: \K[0-9,]+' "$log" | tail -1 || true)
  definite=$(grep -oP 'definitely lost: \K[0-9,]+ bytes' "$log" | tail -1 ||
    true)
  indirect=$(grep -oP 'indirectly lost: \K[0-9,]+ bytes' "$log" | tail -1 ||
    true)
  case $status in
    0) result="pass" ;;
    99) result="memory errors"; failed=1 ;;
    *) result="tests failed (exit $status)"; failed=1 ;;
  esac
  echo "| \`$name\` | $result | ${errors:-?} | ${definite:-0 bytes} |" \
    "${indirect:-0 bytes} |" >> "$summary"
  tail -n 15 "$log"
done

cat "$summary"
exit "$failed"
