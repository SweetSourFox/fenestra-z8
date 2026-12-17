# Fork Changelog (`SweetSourFox/fenestra-z8` — `feat/red-halation-per-np3`)

Native fork of [`YCX81/fenestra-z8`](https://github.com/YCX81/fenestra-z8) (`z8-c311` at [`ee81d18`](https://github.com/YCX81/fenestra-z8/commit/ee81d1801940205261907556d4a2089361e65a97)), adding Pre-LUT optical Red Halation, per-NP3 `hdf_style` slot persistence, EVF routing fixes, RTOS watchdog/AF priority hardening, and full physical Nikon Z8 HIL + QEMU 11.1.1 + 45.7 MP ARM64 NEON verification.

> **Honesty & Verification Status (`V6.7 StabPerf: physical_camera_verified = true`)**: The latest **V6.7 StabPerf build (`Build ID 0x99196148` integrated / `0x47cba1b1` light; Mode 2 HIL overlay `0xa53add0d`)** is **verified both across all 6 automated emulation/static gates AND on physical Nikon Z8 camera hardware** (`58+ min` continuous operation with `0` watchdog reboots & `0` stock errors, Round 3 `selftest-ro` `9/9 PASS`, `v67-stabperf-gate` `10/10 PASS`, 9× 45.7 MP RAW+JPEG bursts with `quarantine_cnt = 0` and `smp_helpers_online = 2`, and post-burst dual-core `RedHalation L2 + 3D LUT + Grain 3` AF soak `8/8 AF PASS`).

---

## [`v71.7-r31-halation-v6.7`] - 2026-12-17

### Physical Nikon Z8 HIL Sign-Off, RTOS AF/Watchdog Root-Cause Fix & V6.6/V6.7 Performance (`Build ID 0x99196148` integrated / `0x47cba1b1` light; HIL `0xa53add0d`)
- **Physical Nikon Z8 Hardware-in-the-Loop Sign-Off (`physical_camera_verified = true`, `main.main` SHA-256 `5a494ad3881021013d063738a1e2fc9de9c9ba37bab17d8504f0a2a621b2ecbb`)**:
  - **58+ Minutes (`3,473+ s`) Continuous Zero-Reboot Stability**: Confirmed `CPU2` `photo_worker_task_entry` and `CPU1` `smp_el1_worker_task` running cleanly at `TCB prio = 41` (`tskpri = 42 > WTDG 40`), with `0` watchdog reboots, `stock_errors.err_nz = False`, `watchdog.stalled_slots = 0`, `FXCRASH = CLEAN`, and `XM6 = 4/4 (0x0F)`.
  - **Round 3 Full HIL Regression (`0xa53add0d`, SAPP `370/370` sectors, `page_errors = 0`)**: `selftest-ro` **`9/9 PASS`**, `v67-stabperf-gate` **`10/10 PASS`** (3 full cycles / 9× 45.7 MP RAW+JPEG captures & bursts, `06_af_under_grading` `3/3 PASS` `p50 = 75.7 ms`, `12_ext_menu_walk` `7/7` views), **`lut_core.smp.quarantine_cnt = 0`**, **`layer0.smp_helpers_online = 2`** (`CPU1` `119,575` stripes, `CPU0` `3,918` stripes), and post-burst `45.44 s` dual-core `RedHalation L2 + CineStill_800T.cube + Grain 3` AF soak **`PASS (8/8 AF, 7.49–9.99 Hz)`**.
- **Phase 1 — RTOS Watchdog & Autofocus Starvation Root-Cause Resolution (`photo_worker.c`, `layer0_provider.c`, `filmsim_runtime.c`, `lut_runtime.c`, `smp.c`, `photo_flight.c`, `ext_cfg.c`)**:
  - **Dual-Core Priority Demotion Strictly Below Watchdog (`tskpri = 42 / 43`, TCB `prio = 41 / 42 > WTDG_C2/C3 40`)**:
    - `CPU2` `photo_worker` spawns at default `tskpri = 30` and dynamically drops via `chg_pri (0x401861B0)` to **`tskpri = 42`** only during pure pixel compute (`Halation V6 + 3D LUT + Grain + D-Cache Clean`) and inter-frame waits — yielding with `0 µs` hardware latency to `CVSTLV/SUBSEL (32)`, `AFLENS (36)`, and `WTDG_C3 (40)`. Holds `tskpri = 30` across `display_claim`, `POOL_MUTEX` (`copy_source_frame`, `layer0_verify_lag0_respot`), and SD card menu I/O, backed by Dekker `seq_cst` pre-store + cross-core `chg_pri(tid, 0)` emergency drain boost in `power_off_sync`, `pool_suspend`, `lifecycle_stop`, and `cache_invalidate_before_swap` (with `TPIDR_EL1` DRAM PCB validation for bare Unicorn safety).
    - `CPU2` `filmsim_live_worker` set to **`tskpri = 42`** and `filmsim_photo_worker` set to **`tskpri = 43`**, with temporary reader-lock PI boost (`42/43 -> 30`) on contended `Layer0Ctx->cache_readers`, `LutCoreCtx->rw_lock`, `pool_suspend`, and `on_stop`.
    - `CPU1` (`helpers[0]`) and `CPU0` (`helpers[1]`) SMP workers set to **`tskpri = 42 > 40`** (below `SCN_ANLZ/SCN_DTCT 30`, `USB/PTP 32`, `TEMPSRV 34`, and `WTDG_C2 40`).
  - **Recoverable SMP & Burst Capture Hardening (`smp.c`)**: Widened `is_jpeg` join timeout to **`1500 ms`** (keeping Rear LiveView `250 ms`) with `>= 500 µs -> dly_tsk(1)` sleep backoff; unified `pool->local_lock` across `epoch == 0 -> fx_z8_lut_io_reopen()` (ThreadSanitizer `0` races); changed `QUAR_DRAINED (phase=5)` from permanent task exit to live `SEM_WAIT` re-parking with automatic `QUAR_DRAINED -> PARKED` CAS recovery and immediate `online_helpers == 2` reporting (eliminating permanent `CPU1` helper loss under `> 250 ms` stock `tcb_prio = 15` RAW/DCF burst preemption).
  - **Full-Chain `0x7FFF0000` Missing-File Sentinel Guard**: Normalized Nikon's positive missing-file return sentinel `0x7FFF0000u` across `photo_worker.c:555` (`file_open_cb -> FX_EMPTY`), `photo_flight.c` (`FXCRASH.LOG` `io_card_open`), and `ext_cfg.c:617` (`slotcard` `SC_IO_OPEN_READ -> SC_R_MISSING`).
  - **Bounded Cooperative Slicing, Adaptive Pacing & Live Photo Deduplication**: Sub-batched LiveView Halation S1 (`<=24` rows) & S3 (`<=64` row-pairs) for `10 ms` intra-frame `dly_tsk(1)` yields (`FX_Z8_LUT_HELPER_REAR` only, eliminating `HELPER_JPEG` priority inversion) + `>= 8 ms` post-frame `dly_tsk` floor; locked 30 fps on LCD (`33 ms`), 60 Hz EVF (`need_vsync = 2`), and 120 Hz EVF (`need_vsync = 4`) with 120 Hz AF (`evf_src_is_120hz`) adaptive step-down to ~20 fps (`50 ms`); persisted `evf_slice_start` across LCD `REAR_STREAMING`; suppressed duplicate concurrent `filmsim_live_worker` Red Halation (`1200 ms` grace + `v71r7_layer0_viewfinder_active()`) and unified Pre-LUT optical ordering; fixed `cfg_sig` 3-bit `hdf_style` truncation (`style = 4`).
- **Phase 2 — V6.6 Physical 3-Tier Recalibration & High-ISO / EVF LiveView NV12 Speedup (`z8_hdf_v6_halation.h`, `z8_hdf_v6_halation_kernels.h`)**:
  - **V6.6 Physical Recalibration**: `L1` unchanged (`+0 EV`), new `L2` inserted at `~1.80×` `L1` for realistic full-frame night streetlamps/neon, new `L3` carrying former `L2`.
  - **Zero-Build LiveView Threshold Table + EVF `b = 6` + High-ISO `y_span <= 56`**: Replaced per-frame runtime LiveView LUT build (`0.00 ms` `S3prep`) with compile-time `1.6 KiB` L1-resident `g_v6_lv_dhu_dark`; aligned EVF `1280×852..856` to even `b = 6` (`214×143`, `-30%` grid, zero split quads / odd-row fallbacks); relaxed smooth `2×2` quad `y_span` threshold to `56` (preserving `ΔY > 56` edge 4-subpixel path & odd-height tail-row single-write guard); eliminated `3,840 B` Stage 2 stack buffer in `hz6_box_blur_3pass_v6` (`32%–42%` high-ISO noisy LiveView speedup; LCD `26.40 / 24.63 ms`, EVF `32.21 / 37.87 ms` 1T TCG; `PSNR 51.33–57.45 dB`).
- **Phase 3 — 45.7 MP Still NV16 `100% 0-Diff` Speedup & Zero-Q-Spill Audit (`z8_hdf_v6_halation_kernels.h`, `build.py`, `stage1_build_nofenestra.py`)**:
  - Stage 1 8-px dark pruning + RGB memo, Stage 2 NEON `hz6_mix_2scale_g_row_v6`, Stage 3 100%-leaf 8-wide NEON `dark + dir` (dual cyan-shadow `B > G` & `B > R + 60` `veil_tab` guard) + linear midtones, `HZ6_COLD_PA` (`preserve_all`) on scalar cold helpers, and upgraded Q-spill static audit regex (`str|stp|stur|ldr|ldp|ldur` & `[sp|x29`): **`elf_q_spills = 0`**, **`FP_insns = 0`**, `.data/.bss = 0`, `HdfV6Workspace = 500,336 B` unchanged; 3-core Still TCG **`893.78 ms` Strict (`5.38×` vs V6.1)** / **`1,008.44 ms` Aura (`5.58×` vs V6.1)** / **`872.38 ms` Tainan** (`11/11` Still golden planes & `45,705,600` 14-bit NEF Bayer samples `100% 0-diff`).
  - Balanced Stage 1 RX headroom (`unattributed = 0`, `unauthorized_overlap = 0`): `.filmsim +1,088 B`, `.ext_menu +928 B`, `.primary +928 B`, `.v71r7_lut_menu +792 B`, `.v71r7_lut_core +660 B`.
- **Updated Bilingual Docs & Companion Release**: Synced with [`SweetSourFox/open-camera-color-studio` `v3.5.0`](https://github.com/SweetSourFox/open-camera-color-studio/releases/tag/v3.5.0) (`CC BY-NC-SA 4.0 + EXCEPTIONS.md`).

## [`v71.7-r31-halation-v6.5`] - 2026-12-14

### Added, Accelerated & Verified (`Build ID 0x012bdc34` integrated / `0x43970c27` light)
- **Combined `4.23×` Zero-Diff 45.7 MP Still Pipeline Acceleration (`5487.44 → 1298.43 ms` TCG, 17/17 Reference Buffers Bit-Exact `0-Diff` vs V6.1/V6.2)**:
  - **Halation V6 Still NV16 (`work/filmsim/src/hdf/z8_hdf_v6_halation.h`, `z8_hdf_v6_halation_kernels.h`, `z8_hdf.c`)**:
    - Added 3-core JPEG SMP dispatch (`use_smp=2U`, `FX_Z8_LUT_HELPER_JPEG`, atomic `units_done` partial-suspend guard + hung-helper quarantine), inline Stage 1 NEON dark-chunk skip + active bitmask (`hz6_s1_accum_row_v6`), vectorized 8-px `hz6_hlerp_tile_v6`, 100%-leaf `hz6_comp_dark_nodir_run_neon`, exact `int16x8_t` NV16 writeback, and compact **`22.4 KiB` (`22,960 B`) `Hz6ExpLut`** (exact monotone exp→sRGB + zero-`udiv` `cw0`/`fb`/`fg` DIR tables + 1-byte `dh_unch` skip) with `preserve_all` `exp_lut == NULL` scalar fallback.
    - **Cross-Compiler AArch64 Soundness Fix**: Upgraded all `hz6_ld1_*` and `zf_ld1_*` inline-asm wrappers to `__asm__ volatile` (preventing AArch64 GCC `-O2` RTL LICM hoisting across stack buffers — verified 60/60 `0-diff` on both `clang-21 -Os` and `aarch64-gcc -O2`).
    - **`qemu-aarch64` 45.7 MP Still TCG (`0-diff`)**: *Veggie Galaxy* `8256×5504` Strict **`4808.65 → 1007.95 ms` (`4.77×`, 1T `2702.29 ms`)**; Aura **`5627.24 → 1211.41 ms` (`4.65×`, 1T `3215.01 ms`)**; 3-plane Main+Prev+Thumb **`4890.55 → 1048.52 ms` (`4.66×`)**; *Tainan* `8232×5490` (stride `8236`) **`4554.12 → 1039.42 ms` (`4.38×`)**; LiveView `1024/1280` unchanged (`21.06 / 30.11 ms` 2-core SMP).
  - **3D `.cube` LUT Still NV16 (`work/lut_core/cube_frame_neon.c`)**:
    - Zero-stall 64-bit GPR-SWAR interpolation cuts 45.7 MP LUT execution cold **`189.11 → 67.03 ms` (`2.82×`)** and warm **`146.09 → 55.21 ms` (`2.65×`)** (`0-diff`).
  - **NegGrain V2 Still (`work/filmsim/src/zf_grain/z8_zf_grain.c`, `z8_zf_grain.h`, `z8_zf_grain_kernels.c`, `z8_filmsim_stage_grain.c`)**:
    - `vqtbl4q_u8`/`vqtbx2q_u8` NEON gather + 3-core SMP 512-row macro-bands + relocating 7 still-only scalar grain helpers into `.v71r7_lut_menu.zf_still` (restoring `.filmsim` headroom to **`5,920 B`**): `sharp_i3_s2` **`489.68 → 223.45 ms` (`2.19×`)**, `sharp_i6_s3` **`800.47 → 379.50 ms` (`2.11×`)**, `exact_i3_s2` **`382.20 → 160.77 ms` (`2.38×`)** (`0-diff`).
  - **Photo Pipeline Coordinator & Plane Copy (`work/filmsim/src/photo/z8_native_filmsim_photo.c`)**:
    - Split Y/UV dirty tracking eliminates **`47.25–94.5 MiB` (`-33% to -40%`)** redundant D-Cache cleans per 45.7 MP CS800T shot; `ld1`+`stp q0,q1` plane copy `14.64 → 12.76–13.53 ms`.
- **Clean Section Budgets & Zero-Hazard ELF Audit (Core `0x796aa9fe` → Integrated `0x012bdc34` / Light `0x43970c27`)**:
  - All 4 major RX banks maintain **`> 4 KiB`** headroom simultaneously: `.filmsim` `157,920/163,840 B` (**`5,920 B` free**), `.ext_menu` `200,720/204,800 B` (**`4,080 B` free**), `.v71r7_lut_menu` `57,416/61,440 B` (**`4,024 B` free**), `.v71r7_lut_core` `65,580/69,632 B` (**`4,052 B` free**); `0` stack Q-spills, `0` FP ops, `0` stray SIMD, `0` `.data`/`.bss`.
- **All 6 Real-Camera Safety & Emulation Gates PASSED (`main SHA-256 27765b9e...`, `Build ID 0x012bdc34`)**:
  - Gate 1 (`audit_z8_full_attribution.py` with `spaf` + 5 IPU PCNNP model manifests): `AUDIT_VERDICT: PASS` (`0` unattributed bytes, `0` overlaps, `.filmsim` free `5,920 B >= 4,096 B`).
  - Gate 2 (Host GCC ASan+UBSan): 4/4 suites PASS (`test_np3_abi_v6_host`, `test_halation_v6_hdf_host`, `test_ext_cfg_host`, `test_sq_r31_host` 9/9) + OPT-1..9 ASan/UBSan/TSan adversarial stress suites.
  - Gate 3 (ARM64 Unicorn R-X + Strict Alignment): `test_rom_ro_unicorn.py` (Still & Live `style=3/4/5`) + `test_spaf_and_chain_unicorn.py` 3/3 + `test_sq_r31_unicorn.py` 9/9 + `test_nf_ptp_unicorn.py` 4/4 + real opcode-decoding `SCTLR_EL1.A=1` strict alignment & `exp_lut=NULL` 0-diff suites (`9/9` PASS).
  - Gate 4 (`run_safety_gate.py`): `617/617` settings table, `hidden_bytes=0`, `z8_unknown=0`, `panics=0`.
  - Gate 5 (`z8-qemu` full-system): 5/5 LiveView sessions (`layer0_grades 10–12`, `z8_unk=0`, `panics=0`), Native S&Q E2E (`15` config saves `0` errors), `sp-af` + `SAFE.FLAG` (`safe_bypass=1`, `c64_limit=9`, `csm_a_count=96`), and 14-bit Lossless NEF **`0-diff` (`45,705,600` Bayer samples, `max_abs_diff=0`, `raw_side_0diff=True`)**.
- **Updated Bilingual Docs & Companion Release**: Synced with [`SweetSourFox/open-camera-color-studio` `v3.4.0`](https://github.com/SweetSourFox/open-camera-color-studio/releases/tag/v3.4.0) (`CC BY-NC-SA 4.0 + EXCEPTIONS.md`).

## [`v71.7-r31-halation-v6.2`] - 2026-12-13

### Added, Fixed & Verified (`Build ID 0xbd3bc8c5` integrated / `0xb1f947f3` light)
- **Halation V6.1 + V6.2 LiveView Performance Optimization (`work/filmsim/src/hdf/z8_hdf_v6_halation.h`, `z8_hdf_v6_halation_kernels.h`)**:
  - **Dual Explicitly Labeled CS800T Profiles + $C^\infty$ Smooth DIR**: `style=3` (`CS800T Strict Photoreal` / `"红晕·写实"`) and `style=4` (`CS800T Cinematic Aura` / `"红晕·电影"`) eliminate V6.0 binary iso-contours with smooth rational quadratic multiplicative DIR (`dh2 / (dh2 + 1200)`).
  - **V6.2 LiveView NV12 Fast Path (`is_nv12 && width <= 1280`)**: Placed in `.v71r7_lut_core.halv6*` (`0x00ff7c <= 0x11000`), preserving **`.ext_menu = 0x2fec0 <= 0x32000`** (`8,512 B` free) and **`.filmsim = 0x26e00` (`4,608 B` free >= `4,096 B`)**, with `0` `.data`/`.bss`, `0` Q-spills, `0` FP ops, and zero UB (`bayer_val * 8` fix compiled to byte-identical `.o`).
  - **Still NV16 Bit-Exact Parity + `3.31×–3.52×` LiveView TCG Speedup**: 45.7 MP Still remains `0-diff` vs V6.1 via Barrett `53000` multiply-shift & early skips; `1024×682` LCD TCG improves **`105.80 → 31.25 ms` (`3.39×` Strict)** and **`123.24 → 35.01 ms` (`3.52×` Aura)**; `1280×856` EVF TCG improves **`170.66 → 50.96 ms` (`3.35×`)** and **`193.23 → 58.35 ms` (`3.31×`)** (`Host == ARM64 Scalar == ARM64 NEON` bit-exact; `dY <= 0.227 / dUV <= 0.165` ADU vs V6.1).
- **EVF Pre-LUT Aura & Wasted-XM6 Fix (`work/lut_preview/layer0_provider.c`)**:
  - Replaced `& 0x3U == 3U` mask (which truncated `style=4` `0x42` to `0`) with `((wstate->hdf_level >> 4U) & 0x0FU) >= 3U`, gated `evf_async_capable` with `< 3U`, and passed `try_xm6_hdf = 0` when `hdf_style >= 3` to skip wasted XM6 invocations. Verified with GCC ASan+UBSan (`25/25` Layer 0 suites) and `0` SIMD/FP registers.
- **All 6 Real-Camera Safety & Emulation Gates PASSED (`main SHA-256 a545d5d3...`, `Build ID 0xbd3bc8c5`)**:
  - Gate 1 (`audit_z8_full_attribution.py`): `0` unattributed bytes, `.filmsim` free = `4,608 B`.
  - Gate 2 (Host ASan+UBSan): 4/4 suites PASS (`test_np3_abi_v6_host`, `test_halation_v6_hdf_host`, `test_ext_cfg_host`, `test_sq_r31_host` 9/9).
  - Gate 3 (ARM64 Unicorn R-X): `test_rom_ro_unicorn.py` (1024 Still+Live) + `1280×856` EVF NV12 `style=3/4` + `test_spaf_and_chain_unicorn.py` 3/3 + `test_sq_r31_unicorn.py` 9/9 + `test_nf_ptp_unicorn.py` 4/4.
  - Gate 4 (`run_safety_gate.py`): `617/617` settings table, `hidden_bytes=0`, `z8_unknown=0`, `panics=0`.
  - Gate 5 (`z8-qemu` full-system): 5/5 LiveView sessions (`layer0_grades` up **`3–4 → 10–12`**, `2.5×–3.33×` full-system cadence), Native S&Q E2E (`15` config saves `0` errors), `sp-af` + `SAFE.FLAG`, and 14-bit NEF **`0-diff` (`45,705,600` Bayer samples, `max_abs_diff=0`, `raw_side_0diff=True`)**.
- **Updated Bilingual Docs & Companion Release**: Synced with [`SweetSourFox/open-camera-color-studio` `v3.3.0`](https://github.com/SweetSourFox/open-camera-color-studio/releases/tag/v3.3.0).

## [`v71.7-r31-halation-v5.2`] - 2026-12-13

### Added & Compiled Directly into `v71r7-nofenestra` (`Build ID 0x4f732c06`)
- **Halation V5.2 Real-Film 35mm Multi-Scale PSF Kernel (`work/filmsim/src/hdf/z8_hdf_v52_halation.h`, `.ext_menu.halv5`)**:
  - Empirical 35mm CineStill 800T PSF fit (`4K PSF 50% @ 0.90%W`, `10% @ 2.70%W`, `6%W = 0.00 ADU`) with cobalt-blue protection (`B_shift=+0.18`), continuous driver + quadratic boost + cubic bright-highlight knee, and `z8_hdf.c` dispatch for NV16 still (`z8_hdf_apply_styled`) and NV12 LiveView (`z8_hdf_live_nv12_1024_ex`, `z8_hdf_live_nv12_1280_ex`).
  - Zero `.data`/`.bss` (`Stage 0 EXACT MATCH`, `.ext_menu = 0x2c3e8 <= 0x32000`, `.filmsim = 0x27ce0 <= 0x28000`).
  - Bit-exact ARM64 vs Host verification (`z8_arm64_sooc_runner_v5` @ `0x409b0000` vs `z8_halation_v5_host` → `Y=True, UV=True`; `1024×682` in `0.221 s` on `qemu-aarch64`).
- **Shadow-Weighted Negative Film Grain V2 (`z8_zf_grain.c` + `live_scale_neon.c`)**:
  - Replaces highlight-heavy grain bias with a negative-print shadow-weighted luminance envelope peaking in shadows/midtones (~12% luma) and tapering softly over clipped highlights across both 45.7 MP SOOC JPEG and EXPEED 7 LiveView.
- **Full-System `z8-qemu` (QEMU 11.1.1) 4-Session Real-Machine Verification (`z8_unk=0`, `panics=0`, `err_nz=false`)**:
  - Verified `veggie_v62_hal_off` (`grades=18, disp_sub=16`), `veggie_v62_hal_v52` (`grades=4, disp_sub=3`, `max_dR=+196.0 ADU`, `p995_dR=+51.0 ADU`, `deep_sky_mean_abs_dR=3.51 ADU`), `tainan_v62_hal_v52` (`grades=3, disp_sub=3`, cobalt blue preserved), and `veggie_v62_2383_hal_v52` (`grades=4, disp_sub=3`, official Kodak `LAD=1.09` 2383 Print LUT).
- **Updated Bilingual Docs & Visual Proofs**:
  - Refreshed [`README.md`](README.md), [`README.zh-CN.md`](README.zh-CN.md), and `docs/images/fork-v52-*` screenshots + 45.7 MP comparison plates (including [`fork-v52-2383-lad-fix-compare.jpg`](docs/images/fork-v52-2383-lad-fix-compare.jpg)), synced with [`SweetSourFox/open-camera-color-studio` `v3.2.4`](https://github.com/SweetSourFox/open-camera-color-studio).

## [`v71.7-r31-halation-v3`] - 2026-12-12

### Added & Verified
- **V3 Dual-Channel Spectral Red Halation Reference Patch (`docs/patches/z8_hdf_v3_halation.patch`)**:
  - Splits single-channel driver into independent Red-Emulsion (`0.922*R + 0.078*G`, knee `36000`) and Green-Emulsion (`0.180*R + 0.820*G`, knee `46000`) back-reflection drivers, restoring `+33.68 ADU` crimson halation on pure red neon (`15.5×` over V2) while maintaining `100%` blue false-halo suppression (`[0.00, 0.00, 0.00]`) and `99.77%` cyan red-channel suppression.
  - Center-aligned bilinear X/Y upsampling eliminating block-height banding at 45.7 MP, plus photographic log-exposure highlight shoulder compression.
  - Bit-exact x86_64 vs AArch64 (`qemu-aarch64`) parity verified (`profile0=true`, `profile1=true`).
- **45.7 MP Open-Access Nikon Z 8 Night Neon SOOC & Full-System `z8-qemu` Live Verification**:
  - Verified on Wikimedia Commons **CC BY 4.0** full-res Nikon Z 8 night neon frames (`Veggie Galaxy` `8256×5504` & `Tainan Street` `8234×5490` by `4300streetcar`).
  - Full-system `z8-qemu` live view verified with V3 36-band spectral presets (`CS800T_Night_V3_33.cube`, `CS800T_Night_V3_Cinema_33.cube`) + `ZF_GRAIN_CINEMA_500T.BIN`: `booted=true`, `ready=true`, `lut_active=true`, `layer0_disp_sub=16`, `z8_unk=0`, `panics=0`, `err_nz=false`.
- **Visual Bilingual Fork Documentation**:
  - Updated English homepage [`README.md`](README.md) & Simplified Chinese [`README.zh-CN.md`](README.zh-CN.md) with fork showcase, live-view captures, 45.7 MP 1:1 neon crops, virtual SD/CFexpress card layout examples, and companion link to [`SweetSourFox/open-camera-color-studio`](https://github.com/SweetSourFox/open-camera-color-studio).

## [`v71.7-r31-halation-v1`] - 2026-12-11 (`63e6934`)

### Added
- [`63e6934`](../../commit/63e6934f94046a19edfcea9cfbbf0abbf42ffd29): `Z8_HDF_STYLE_HALATION_RED = 3U` (`z8_hdf.c`, `z8_hdf_kernels.c`), routing around closed-source XM6 DSP onto ARM64 C/NEON and executing optically **before** 3D/1D `.cube` LUTs across LCD LiveView, EVF (`layer0_provider.c`), and 45.4 MP Still JPEG (`z8_native_filmsim_photo.c`).
- [`1026427`](../../commit/10264278f499e9309bf7b877f5eeb87a97828552): Per-NP3 `hdf_style` slot persistence (`FLMREC0/1.CFG`) and `ExtCfgCtx.dma_buf` enlargement from `128 B` to `832 B` (`ext_cfg.c`, `ext_menu_ui.c`, `filmsim_runtime.c`).

## Upstream Baseline - `ee81d18` (`z8-c311`)
- Upstream `YCX81/fenestra-z8` `V71.7-r31` (`C 4.16`) No-Fenestra Pure EL1 + Fenestra 5-Plugin SDK baseline.
