# Flow Ledger — `ooolabdev/ooosplat` (`free_pair`)

## Environment & Baseline
- **Repo:** `ooolabdev/ooosplat` (Apache-2.0), base branch `main`
- **Host:** AMD Ryzen 9 7900X3D, x86-64 Linux, Rust `1.100.0` (Cargo default release `opt-level = 3`)
- **Rattle toolchain:** `/home/offlineartisan/rattle/rattle/build/rattle`, disk cache `~/.cache/rattle-bazel-disk-cache`
- **Baseline test suite:**
  - `cargo test --manifest-path src-tauri/Cargo.toml -j3 -p ooo-splat-inference --features geometry-core --lib`
  - **15 passed, 0 failed** in 1.05s (includes `geometry_schedule::tests::small_and_legacy_jobs_are_bit_identical_to_exhaustive_reference`).

## Initial Probe Benchmark (Release, Pinned CPU 0, 32 views × 640×480 -> 160×120 grid = 19,200 cells, 30 rounds after 5 warmup)
- `mode=plane` (31 active neighbors, 100% support):
  - `baseline` (`core::free_pair`): `37.355 ms`
  - `hoist` (view-pair + source-pixel invariants + early `cam_z`/`bz` + no `% w`/`/ w`): `24.984 ms` (**1.495x**)
  - `hoist+hypot` (+ exact `d2 < 6.24` / `d2 > 6.26` guard around `hypot <= 2.5`): `21.872 ms` (**1.708x**)
- `mode=mixed` (yawed cameras + conflict patches, ~14.1k support / 5.0k conflict):
  - `baseline`: `40.240 ms`
  - `hoist`: `30.124 ms` (**1.336x**)
  - `hoist+hypot`: `20.519 ms` (**1.961x**)
- Parity: 100% identical `state: Vec<u8>` between `baseline`, `hoist`, and `hoist+hypot`.

## Rattle Proofs (`rattle_opt/`)
- **Crates:** `//base:ooosplat_base`, `//opt:ooosplat_opt`, `//:ooosplat_bridge`, `//:libooosplat_rattle.so`
- **Flags:** `#![targets("x86_64-linux")]`, `#![total]`, `proved = True` (default), **0 axioms**, **0 `unsafe`**, **0 `dsp_core` duplicates** (`dup_scan.py --min 2 --extra rattle_opt`).
- **Reused from `@rattle_dsp_proofs//dsp_core`:** `add64`, `sub64`, `mul64`, `div64`, `sqrt64_total`, `load_f64x4`, `store_f64x4`, `store_u32x8`, `Lanes`, `Canon`, `SimdLanes64`, `IntSimdLanes`.
- **Proved kernel pairs (Regime B, 0 ULP bit-exact):**
  - `free_source_world_batch_{base,opt}` (`f64x4` AVX2; hoists `transpose(R)` and reuses `ray_world` for both `world` and `ray_norm`).
  - `free_depth_err_batch_{base,opt}` (`f64x4` AVX2; hoists `other_scale / 65535.0`).
  - `back_proj_guard_batch_{base,opt}` (`2 x f64x4 -> u32x8`; exact squared-distance guard around `hypot <= 2.5`).
- **Verdicts:**
  - `bazel test --jobs=2 //base:ooosplat_base_test`: **PASSED** (0.0s).
  - `bazel test --jobs=2 //opt:ooosplat_opt_test`: **PASSED** (0.0s).
  - `bazel build --jobs=2 //:ooosplat_bridge //:libooosplat_rattle.so`: **PASSED** (9.66s).
- **Planted-bug check (Rattle):** Changed `6.24_f64` -> `6.25_f64` in `opt/src/lib.rt` -> `bazel test --nocache_test_results //opt:ooosplat_opt_test` **FAILED** (caught mismatch against `bp_lo64`); restored -> **PASSED**.
- **Codegen audit (`objdump -d bazel-bin/libooosplat_rattle.so`):**
  - `free_source_world_batch_opt`: 337 lines, 241 `%ymm`, 133 `%xmm`, **0 `ud2`**.
  - `free_depth_err_batch_opt`: 286 lines, 134 `%ymm`, 240 `%xmm`, **0 `ud2`**.
  - `back_proj_guard_batch_opt`: 391 lines, 177 `%ymm`, 188 `%xmm`, **0 `ud2`**.
- **C ABI parity harness (`rattle_opt/harness/test_rattle_ffi.c`):** `cc -O3 -std=c11 -fno-fast-math -ffp-contract=off -Wall -Wextra` -> **PASS** (0 ULP across sizes `0,1,3,4,5,7,8,9,17,257`, `NaN`/`Inf`/`-0.0`, boundary `2.4979..2.5021`, `1e-300`, `1e200`, and length-mismatch `-1` return).

## Native Backport & Verification
_Pending implementation & verification._

## Cleanroom `dsp_core` Proof Candidates (MIT-compatible, Apache-2.0 source)
- `dot3_nofma64` / `dot3_nofma_f64x4`: non-FMA left-associated 3D binary64 dot product (`(ax*bx + ay*by) + az*bz`), complementary to `dsp_core::dot3_fma64` / `dot3_fma_f64x4`.
- `within_radius_sq_guard64`: sound squared-distance fast-path guard around `hypot(dx, dy) <= R` with NaN/boundary fallback.
