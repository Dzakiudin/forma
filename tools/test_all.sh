#!/usr/bin/env bash
# Build, then run every test. Usage: tools/test_all.sh [release|debug|sanitizer|wasm|lab]
set -u; cd "$(dirname "$0")/.."; P=${1:-release}
if [ "$P" = lab ]; then  # needs the wasm build; assembles the page and tests it in Node and in a browser
  node --no-warnings lab/build.mjs || exit 1
  node --no-warnings --test --test-reporter=dot lab/tests/lab.test.ts & A=$!
  node lab/tests/browser.mjs; B=$?
  wait $A && [ $B = 0 ] && echo 'LAB PASSED' && exit 0; echo 'LAB FAILED'; exit 1
fi
[ "$P" = sanitizer ] && PATH="$(dirname "$(command -v clang++)")/../x86_64-w64-mingw32/bin:$PATH"
[ "$P" = wasm ] && { : "${EMSDK:?set EMSDK to your emsdk folder}"; export EMSDK EM_CONFIG="${EM_CONFIG:-$EMSDK/.emscripten}"; }
cmake --preset "$P" >/dev/null && cmake --build --preset "$P" 2>&1 | grep -E "error|warning|FAILED|REJECTED" -A4 | cut -c1-280 | head -40
[ "${PIPESTATUS[0]}" = 0 ] || { echo 'BUILD FAILED, tests were not run'; exit 1; }
ctest --preset "$P" ${2:+-R "$2"} 2>&1 | grep -vE "^(Test project|    Start|$)"
