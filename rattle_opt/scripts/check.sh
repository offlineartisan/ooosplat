#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
RATTLE_DSP="${RATTLE_DSP:-$HOME/rattle}"
DISK_CACHE="${RATTLE_BAZEL_DISK_CACHE:-$HOME/.cache/rattle-bazel-disk-cache}"

cd "$ROOT"
bazel test --disk_cache="$DISK_CACHE" --jobs=2 //base:ooosplat_base_test //opt:ooosplat_opt_test
bazel build --disk_cache="$DISK_CACHE" --jobs=2 //:ooosplat_bridge //:libooosplat_rattle.so

python3 "$RATTLE_DSP/docs/dsp/tools/dup_scan.py" --min 2 --extra "$ROOT"

mkdir -p "$ROOT/build"
cp bazel-bin/libooosplat_rattle.so "$ROOT/build/"
cc -O3 -std=c11 -fno-fast-math -ffp-contract=off -Wall -Wextra \
  -I"$ROOT/include" "$ROOT/harness/test_rattle_ffi.c" \
  -L"$ROOT/build" -Wl,-rpath,"$ROOT/build" -looosplat_rattle -lm \
  -o "$ROOT/build/test_rattle_ffi"
"$ROOT/build/test_rattle_ffi"
