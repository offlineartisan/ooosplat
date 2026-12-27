# Target Sheet — `ooolabdev/ooosplat`

## Integration & Policy Rules
- **Upstream repository:** `https://github.com/ooolabdev/ooosplat` (local checkout: `/home/offlineartisan/code/rattle-scratchpad/ooosplat`)
- **PR base branch:** `main`
- **Root license:** `Apache-2.0` (`LICENSE`, `NOTICE`)
- **Target file licenses:** `Apache-2.0` (`src-tauri/Cargo.toml`, `src-tauri/inference-worker/Cargo.toml`)
- **Copyleft status:** Permissive (`Apache-2.0`). `rattle-opt` may be pushed to fork after sanitization (`sanitize_rattle_opt.py`).
- **CLA / DCO:** None required in `CONTRIBUTING.md`.
- **AI policy:** No AI ban in `CONTRIBUTING.md` (bilingual zh/en). Small focused PRs may go directly to PR; larger refactors require an issue first. Keep our native diff small, surgical, and strictly focused on `free_pair` invariant hoisting & exact back-projection guard.
- **Formatter / lint / toolchain:** `rust-toolchain.toml` pins Rust `1.100.0` with `rustfmt` and `clippy`. CI / `CONTRIBUTING.md` gates:
  - `cargo test --manifest-path src-tauri/Cargo.toml -j3 -p ooo-splat-inference --features geometry-core --lib`
  - `cargo clippy --manifest-path src-tauri/Cargo.toml -j3 -p ooo-splat-inference --features geometry-core --all-targets -- -D warnings`
  - `cargo fmt --manifest-path src-tauri/Cargo.toml --check`
- **Open overlapping PRs (checked 2026-12-27):** `#105` (dual-GPU Dawn enumeration in `worker/webgpu.rs` & `capability.rs`), `#102` (COLMAP sub-models), `#86` (file size UI), `#48/#47/#46` (frame extraction/Brush/mapper), `#31` (updater). **None** touch `geometry_core.rs` or `geometry_schedule.rs`.

## Execution Targets & Shipped Impact Map
- **Primary target:** `src-tauri/inference-worker/src/geometry_core.rs:318-384` (`free_pair`)
- **Shipped callers:**
  1. `src-tauri/inference-worker/src/geometry_schedule.rs:700` (`Cpu::free`), reached by `src-tauri/src/pipeline/geometry_compute.rs:956` (`inference::geometry_schedule::free(..., &mut Cpu, ...)`) — **main shipped CPU free-space computation path**.
  2. `src-tauri/inference-worker/src/geometry_core.rs:446` (`free_space_maps`), public exhaustive CPU reference used in tests and direct callers.
  3. `src-tauri/inference-worker/src/geometry_gpu.rs:517` (`Gpu::free`), CPU fallback correction for uncertain WGSL interval classifications.
- **Platforms:** Windows 10/11 x64 (primary supported), macOS Apple Silicon Alpha, Ubuntu 24.04 Alpha. No platform-specific intrinsics are needed in the native Rust patch — pure portable safe Rust, preserving exact `f64` operation order.
- **Default FP contraction:** Rust/LLVM does not contract scalar `a * b + c` to FMA by default (`-ffp-contract=off` semantics). The `within_back_projection` squared-distance guard uses `[6.24, 6.26]` around `2.5^2 = 6.25` (0.01 slack, >10^12 f64 ULPs), so it is also sound under FMA contraction.

## Numerical Contract
- **Regime:** `Regime B` (0-ULP bit-identical IEEE-754 `f64` operation order and exact integer/enum `FreeVote` output contract; file header of `geometry_core.rs` mandates: *"Keep the f64 operation order and the integer output contracts unchanged"*).
- **Exact operation-order invariants preserved:**
  - `z = raw[idx] as f64 * source_cal.scale / 65535.0` (left-to-right preserved!)
  - `observed = nraw[index] as f64 * (other_cal.scale / 65535.0)` (already parenthesized upstream; hoisted once per pair)
  - `ray_world = mat_vec(transpose(view.rotation), ray)` (computed once instead of twice; identical inputs & ops)
  - `dot(a, b) = a[0] * b[0] + a[1] * b[1] + a[2] * b[2]` (non-FMA, left-to-right preserved!)
  - `within_back_projection(dx, dy)`: compares `d2 = dx * dx + dy * dy` against `6.24` / `6.26` around exact `2.5^2 = 6.25`, falling back to libm `dx.hypot(dy) <= FREE_BACK_PROJECTION` on `[6.24, 6.26]` and `NaN`.
- **Stack budget:** No large stack allocations (small `FreeNeighbor` struct / `Vec` allocated once per `Cpu::free` call, zero hot-loop allocations).

## Verification Coverage
- **Native host:** AMD Ryzen 9 7900X3D (x86-64 Linux), Rust `1.100.0`, default release profile (`opt-level = 3`).
- **Rattle proofs:** x86-64 Linux (`#![targets("x86_64-linux")]`, `#![total]`, `proved = True`, 0 axioms, 0 `unsafe`, 0 `dsp_core` duplicates).
- **Cross-arch / Windows / macOS / GPU:** Not tested natively on this Linux host (will be clearly noted in PR).
