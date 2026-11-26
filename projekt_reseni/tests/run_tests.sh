#!/usr/bin/env bash
# spusti se bash tests/run_tests.sh a nazev slozky napr semantic -> bash tests/run_tests.sh syntax
set -u

TARGET="${1:-tests}"
[ -d "$TARGET" ] || TARGET="tests/$TARGET"

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

INT=""
if [ -x "./ic26int" ]; then
  INT="./ic26int"
elif command -v ic26int >/dev/null 2>&1; then
  INT=$(command -v ic26int)
fi

pass=0
fail=0

while IFS= read -r -d '' f; do
  no_ext="${f%.scala}"
  exp="${no_ext##*.}"
  if [[ "$no_ext" == *.* ]] && [[ "$exp" =~ ^[0-9]+$ ]]; then
    base="${f%.*.scala}"
  else
    exp=0
    base="$no_ext"
  fi

  ./ifj26 < "$f" > "$TMP/code.out" 2> "$TMP/err.txt"
  rc=$?

  if [ "$rc" -ne "$exp" ]; then
    fail=$((fail+1))
    echo "FAIL $f: expected $exp, got $rc"
    [ -s "$TMP/err.txt" ] && sed 's/^/     /' "$TMP/err.txt"
    continue
  fi

  

  if [ "$rc" -eq 0 ] && [ -f "$base.out" ]; then
    if [ -n "$INT" ]; then
      in_file="/dev/null"
      [ -f "$base.in" ] && in_file="$base.in"
      "$INT" "$TMP/code.out" < "$in_file" > "$TMP/prog.out" 2> "$TMP/int_err.txt"
      irc=$?
      if [ "$irc" -ne 0 ] || ! diff -u "$base.out" "$TMP/prog.out" > "$TMP/diff.txt"; then
        fail=$((fail+1))
        echo "FAIL $f: runtime/output mismatch (ic26int exit $irc)"
        [ -s "$TMP/int_err.txt" ] && sed 's/^/     /' "$TMP/int_err.txt"
        [ -s "$TMP/diff.txt" ] && sed 's/^/     /' "$TMP/diff.txt"
        continue
      fi
      pass=$((pass+1))
      echo "PASS $f (code 0, ic26int OK)"
    else
      if grep -q '^\.IFJcode26' "$TMP/code.out"; then
        pass=$((pass+1))
        echo "PASS $f (code 0, bez ic26int)"
      else
        fail=$((fail+1))
        echo "FAIL $f: missing .IFJcode26 header"
      fi
    fi
  else
    pass=$((pass+1))
    echo "PASS $f (code $rc)"
  fi
done < <(find "$TARGET" -name '*.scala' -print0 | sort -z)

echo "passed: $pass, failed: $fail"
[ "$fail" -eq 0 ]
