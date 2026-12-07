#!/usr/bin/env bash
# Runs every test for the Order Dispatcher.  Usage:  bash tests/run_tests.sh
cd "$(dirname "$0")/.." || exit 1
status=0
tmp=$(mktemp -d)

echo "== Build =="
g++ -std=c++11 -Wall -Wextra -pedantic -o dispatcher dispatcher.cpp || exit 1
echo "build OK"

echo "== Scripted menu runs (compared with expected output) =="
for t in demo edge; do
  ./dispatcher --echo < tests/${t}_input.txt > "$tmp/${t}_actual.txt"
  if diff -q tests/${t}_expected.txt "$tmp/${t}_actual.txt" > /dev/null; then
    echo "PASS  ${t}"
  else
    echo "FAIL  ${t}  (diff tests/${t}_expected.txt <actual output>)"
    status=1
  fi
done

echo "== Randomised stress test (200000 operations) =="
g++ -std=c++11 -O2 -o "$tmp/stress" tests/stress_test.cpp || exit 1
"$tmp/stress" || status=1

rm -rf "$tmp"
[ $status -eq 0 ] && echo "ALL TESTS PASSED" || echo "SOME TESTS FAILED"
exit $status
