# Fork Changelog (`SweetSourFox/fenestra-z8` — `feat/red-halation-per-np3`)

Native fork of [`YCX81/fenestra-z8`](https://github.com/YCX81/fenestra-z8) (`z8-c311` at [`ee81d18`](https://github.com/YCX81/fenestra-z8/commit/ee81d1801940205261907556d4a2089361e65a97)), adding Pre-LUT optical Red Halation, per-NP3 `hdf_style` slot persistence, and full QEMU 11.1.1 + 45.7 MP ARM64 NEON verification.

> **Honesty & Verification Disclaimer**: All fork additions below are **verified exclusively in QEMU 11.1.1 (full-system `z8-qemu` & AArch64 `qemu-aarch64`), Host ASan+UBSan, and Unicorn R-X** (`physical_camera_verified = false`). Not yet flashed on physical Nikon Z8 hardware.

---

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
