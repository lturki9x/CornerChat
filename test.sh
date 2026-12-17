#!/bin/sh
set -eu
for test in check count_test alpha_test popup_test nav_test extras_test; do
    gcc -O2 -fshort-wchar -ffunction-sections -fdata-sections "$test.c" -Wl,--gc-sections -o "$test"
    "./$test"
done
node reader-check.js
node regression.js
gcc -shared -fPIC -O2 harness.c -o harness.so
python3 smoke.py
