#!/usr/bin/env bash
#
# mayhem/test.sh — RUNS all of the project's own Unity unit tests (every test/test_*), built by mayhem/build.sh with
# the project's normal flags into out/test/. Each test asserts known-answer values (decoded pixels,
# parsed numbers/colors, RTTTL tone counts, tokenizer output), so a neutered program fails them.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SRC:=/mayhem}"
cd "$SRC"

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

passed=0; failed=0; skipped=0
tests=$(cd "$SRC/test" && ls -d test_* | sed s/^test_//)
[ "$(echo $tests | wc -w)" -gt 0 ] || { echo "no test suites found" >&2; exit 1; }
for t in $tests; do
  bin="$SRC/out/test/test_$t"
  if [ ! -x "$bin" ]; then echo "missing test runner $bin (mayhem/build.sh should have built it)" >&2; failed=$((failed+1)); continue; fi
  # The tests open fixtures relative to the repo root.
  out=$("$bin" 2>&1); rc=$?
  echo "$out" | tail -n 3
  # Unity summary line: "<N> Tests <F> Failures <I> Ignored"
  line=$(echo "$out" | grep -E '^[0-9]+ Tests [0-9]+ Failures [0-9]+ Ignored' | tail -n1)
  if [ -z "$line" ]; then failed=$((failed+1)); continue; fi
  n=$(echo "$line" | awk '{print $1}'); f=$(echo "$line" | awk '{print $3}'); i=$(echo "$line" | awk '{print $5}')
  if [ "$rc" -ne 0 ] && [ "$f" -eq 0 ]; then f=1; fi
  passed=$((passed + n - f - i)); failed=$((failed + f)); skipped=$((skipped + i))
done
emit_ctrf "unity" "$passed" "$failed" "$skipped"
