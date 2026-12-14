#!/bin/bash
# usage: ./run_tests.sh [name-filter]
BIN=${BIN:-./cease}
filter=${1:-}
pass=0; fail=0; failed=()

for f in tests/*.cz; do
  name=$(basename "$f" .cz)
  [[ -n "$filter" && "$name" != *"$filter"* ]] && continue

  expected=$(grep '^// expect: ' "$f" | sed 's#^// expect: ##')
  err=$(grep -m1 '^// expect-error: ' "$f" | sed 's#^// expect-error: ##')
  want=$(grep -m1 '^// expect-exit: ' "$f" | sed 's#^// expect-exit: ##')
  if [[ -z "$want" ]]; then
    if [[ -n "$err" ]]; then want=1; else want=0; fi
  fi

  out=$(timeout 30 "$BIN" "$f" 2>&1)
  code=$?

  ok=1; reason=""
  if [[ -n "$err" ]]; then
    [[ "$out" == *"$err"* ]] || { ok=0; reason="expected an error containing: $err"; }
  else
    [[ "$out" == "$expected" ]] || { ok=0; reason="output differs"; }
  fi
  if [[ $code -ne $want ]]; then
    ok=0
    case $code in
      124) reason="$reason; TIMEOUT (infinite loop?)" ;;
      139) reason="$reason; SEGFAULT" ;;
      134) reason="$reason; ABORT (uncaught exception?)" ;;
      *)   reason="$reason; exit code $code, wanted $want" ;;
    esac
  fi

  if [[ $ok -eq 1 ]]; then
    pass=$((pass+1))
  else
    fail=$((fail+1)); failed+=("$name")
    echo "FAIL  $name  ($reason)"
    if [[ -z "$err" ]]; then diff <(echo "$expected") <(echo "$out") | head -10 | sed 's/^/        /'
    else echo "        got: $out" | head -3; fi
  fi
done

echo "-----"
echo "$pass passed, $fail failed"
[[ $fail -eq 0 ]]    # non-zero exit status if anything failed (useful for CI)
