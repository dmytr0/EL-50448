#!/bin/sh
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -f "$tmp/controller"; rmdir "$tmp"' EXIT
c++ -std=c++17 -DPWM_INVERTING_STAGE -Itests -fsanitize=address,undefined tests/controller.cpp -o "$tmp/controller"
"$tmp/controller"
python3 -B tests/cli.py
