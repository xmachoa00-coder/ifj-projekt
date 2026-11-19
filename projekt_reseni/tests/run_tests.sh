#!/bin/bash
# Runs all mini tests: tests/<category>/NAME.<expected code>.scala
# Optional (when the generator works): NAME.in = stdin, NAME.out = expected stdout
# Usage (from projekt_reseni): bash tests/run_tests.sh [category]

cd "$(dirname "$0")/.." || exit 99
make -s || { echo "BUILD FAILED"; exit 1; }

TMP=$(mktemp -d /tmp/ifj_tests.XXXXXX)
trap 'rm -rf "$TMP"' EXIT

cat="${1:-*}"
pass=0; fail=0

for f in tests/$cat/*.[0-9]*.scala; do
    [ -f "$f" ] || continue
    base="${f%.scala}"
    expected="${base##*.}"
    in="${base%.*}.in"

    if [ -f "$in" ]; then
        ./ifj26 < "$f" > "$TMP/code.out" 2> "$TMP/err.txt"
    else
        ./ifj26 < "$f" > "$TMP/code.out" 2> "$TMP/err.txt"
    fi
    rc=$?

    if [ "$rc" -ne "$expected" ]; then
        fail=$((fail+1))
        echo "FAIL $f: expected $expected, got $rc"
        head -2 "$TMP/err.txt" | sed 's/^/     /'
    else
        pass=$((pass+1))
    fi
done

echo "passed: $pass, failed: $fail"
[ "$fail" -eq 0 ]