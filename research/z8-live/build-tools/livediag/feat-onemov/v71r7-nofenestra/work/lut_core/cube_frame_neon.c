/* SPDX-License-Identifier: GPL-3.0-only */
/* V71.7 NV16 (4:2:2) 4 MiB Tagged YCbCr Cache AArch64 NEON Kernel + NEON Sentinel Probe.
 * Adapted from Fenestra-Z8-C311-source/modules/jpeg_lut/cube_frame_neon.c.
 *
 * ONE OF ONLY TWO NEON-ENABLED COMPILATION UNITS in work/lut_core/
 * (the other is layer0_color_neon.c). Gated by v71r7_neon_sentinel_is_allowed().
 * Zero .data/.bss.
 */
#include <stddef.h>
#include <stdint.h>
#include "cube_frame.h"
#include "neon_sentinel.h"

#if defined(__aarch64__)
#include <arm_neon.h>

static inline uint64_t load_u64_aligned(const uint8_t *p)
{
    uint64_t v;
    __builtin_memcpy(&v, __builtin_assume_aligned(p, 8), sizeof(v));
    return v;
}

static inline void store_u64_aligned(uint8_t *p, uint64_t v)
{
    __builtin_memcpy(__builtin_assume_aligned(p, 8), &v, sizeof(v));
}

/* Zero-stall 64-bit GPR-SWAR 4-pair (8-pixel) NV16 4 MiB tagged cache kernel:
 * - Zero NEON<->GPR umov/ins cross-domain stalls, zero tbl, zero d8..d15/Q spills.
 * - 8 independent relaxed atomic cache loads in flight per iteration (4x higher MLP).
 * - Single combined 8-pixel tag check + 64-bit SWAR rounded average matching vrhadd_u8
 *   100% bit-for-bit. Strict-align safe (SCTLR_EL1.A == 1) and in-place safe. */
uint32_t jpeg_cube_cache_row_neon(const JpegCube *cube, uint32_t *cache,
                                  const uint8_t *sy, const uint8_t *sc,
                                  uint8_t *dy, uint8_t *dc, uint32_t width)
{
    if (!cube || !cache || !sy || !sc || !dy || !dc || width < 2u) {
        return 0u;
    }

    uint32_t x = 0u, misses = 0u;
    uintptr_t u_sy = (uintptr_t)sy, u_sc = (uintptr_t)sc;
    uintptr_t u_dy = (uintptr_t)dy, u_dc = (uintptr_t)dc;

    /* Align all four pointers to 8 bytes if they share an even mod-8 phase
     * (handles odd rows of stride%8 == 2/4/6 such as 1620x1080 and 8234x5490). */
    uintptr_t phase_diff = ((u_sy ^ u_sc) | (u_sy ^ u_dy) | (u_sy ^ u_dc)) & 7u;
    if (phase_diff != 0u || (u_sy & 1u) != 0u) {
        return jpeg_cube_cache_row_scalar(cube, cache, sy, sc, dy, dc, width);
    }
    uint32_t lead = (uint32_t)((8u - (u_sy & 7u)) & 7u);
    if (lead != 0u) {
        if (lead > width) {
            return jpeg_cube_cache_row_scalar(cube, cache, sy, sc, dy, dc, width);
        }
        misses += jpeg_cube_cache_row_scalar(cube, cache, sy, sc, dy, dc, lead);
        x = lead;
    }

    uint32_t bulk = x + ((width - x) & ~7u);
    for (; x < bulk; x += 8u) {
        if ((x & 63u) == 0u && width - x > 128u) {
            __builtin_prefetch(sy + x + 128u);
            __builtin_prefetch(sc + x + 128u);
        }
        uint64_t ys = load_u64_aligned(sy + x);
        uint64_t uv = load_u64_aligned(sc + x);

        /* SWAR: extract all 4 12-bit cache page indices and 4 5-bit quadrant tags in parallel */
        uint64_t grp  = (uv & UINT64_C(0x003f003f003f003f))
                      | ((uv >> 2) & UINT64_C(0x0fc00fc00fc00fc0));
        uint64_t tag4 = ((uv >> 6) & UINT64_C(0x0003000300030003))
                      + ((uv >> 12) & UINT64_C(0x000c000c000c000c))
                      + UINT64_C(0x0001000100010001);

        const uint32_t *p0 = cache + ((grp & 0xFFFu) << 8);
        const uint32_t *p1 = cache + (((grp >> 16) & 0xFFFu) << 8);
        const uint32_t *p2 = cache + (((grp >> 32) & 0xFFFu) << 8);
        const uint32_t *p3 = cache + ((grp >> 48) << 8);

        uint32_t a0 = __atomic_load_n(p0 + (ys & 0xFFu), __ATOMIC_RELAXED);
        uint32_t b0 = __atomic_load_n(p0 + ((ys >> 8) & 0xFFu), __ATOMIC_RELAXED);
        uint32_t a1 = __atomic_load_n(p1 + ((ys >> 16) & 0xFFu), __ATOMIC_RELAXED);
        uint32_t b1 = __atomic_load_n(p1 + ((ys >> 24) & 0xFFu), __ATOMIC_RELAXED);
        uint32_t a2 = __atomic_load_n(p2 + ((ys >> 32) & 0xFFu), __ATOMIC_RELAXED);
        uint32_t b2 = __atomic_load_n(p2 + ((ys >> 40) & 0xFFu), __ATOMIC_RELAXED);
        uint32_t a3 = __atomic_load_n(p3 + ((ys >> 48) & 0xFFu), __ATOMIC_RELAXED);
        uint32_t b3 = __atomic_load_n(p3 + (ys >> 56), __ATOMIC_RELAXED);

        uint32_t t0 = (uint32_t)(tag4) << 24;
        uint32_t t1 = (uint32_t)(tag4 >> 16) << 24;
        uint32_t t2 = (uint32_t)(tag4 >> 32) << 24;
        uint32_t t3 = (uint32_t)(tag4 >> 48) << 24;

        uint32_t bad = ((a0 ^ t0) | (b0 ^ t0)) | ((a1 ^ t1) | (b1 ^ t1))
                     | ((a2 ^ t2) | (b2 ^ t2)) | ((a3 ^ t3) | (b3 ^ t3));
        if (__builtin_expect((bad >> 24) != 0u, 0)) {
            misses += jpeg_cube_cache_row_scalar(cube, cache, sy + x, sc + x, dy + x, dc + x, 8u);
            continue;
        }

        uint32_t y_lo = (a0 & 0xFFu) | ((b0 & 0xFFu) << 8)
                      | ((a1 & 0xFFu) << 16) | ((b1 & 0xFFu) << 24);
        uint32_t y_hi = (a2 & 0xFFu) | ((b2 & 0xFFu) << 8)
                      | ((a3 & 0xFFu) << 16) | ((b3 & 0xFFu) << 24);
        store_u64_aligned(dy + x, (uint64_t)y_lo | ((uint64_t)y_hi << 32));

        uint64_t ca = ((uint64_t)((a0 >> 8) & 0xFFFFu))
                    | ((uint64_t)((a1 >> 8) & 0xFFFFu) << 16)
                    | ((uint64_t)((a2 >> 8) & 0xFFFFu) << 32)
                    | ((uint64_t)((a3 >> 8) & 0xFFFFu) << 48);
        uint64_t cb = ((uint64_t)((b0 >> 8) & 0xFFFFu))
                    | ((uint64_t)((b1 >> 8) & 0xFFFFu) << 16)
                    | ((uint64_t)((b2 >> 8) & 0xFFFFu) << 32)
                    | ((uint64_t)((b3 >> 8) & 0xFFFFu) << 48);
        uint64_t out_c = (ca | cb) - (((ca ^ cb) >> 1) & UINT64_C(0x7f7f7f7f7f7f7f7f));
        store_u64_aligned(dc + x, out_c);
    }
    if (x < width) {
        misses += jpeg_cube_cache_row_scalar(cube, cache, sy + x, sc + x, dy + x, dc + x, width - x);
    }
    return misses;
}

#else /* Non-AArch64 fallback */

uint32_t jpeg_cube_cache_row_neon(const JpegCube *cube, uint32_t *cache,
                                  const uint8_t *sy, const uint8_t *sc,
                                  uint8_t *dy, uint8_t *dc, uint32_t width)
{
    return jpeg_cube_cache_row_scalar(cube, cache, sy, sc, dy, dc, width);
}

#endif /* __aarch64__ */

/* ---- Runtime NEON Sentinel Hardware Probe (lives ONLY in this NEON TU!) ---- */

#if defined(__aarch64__) && !defined(V71R7_HOST_TEST) && !defined(__APPLE__)

V71R7_DEFINE_NEON_SENTINEL_ASM(v71r7_neon_sentinel_hw_probe)

#elif defined(__aarch64__) && defined(V71R7_HOST_TEST)

/* Userspace Apple Silicon / AArch64 NEON canary self-test (verifies real d8..d15
 * across delay() call and real v0..v31 register file preservation). */
unsigned v71r7_neon_sentinel_hw_probe(int32_t (*delay)(uint32_t))
{
    uint64_t expected[64];
    uint64_t observed[64];
    for (uint64_t i = 0u; i < 64u; ++i) {
        expected[i] = UINT64_C(0x5eb19c73d284a60f) ^ (i * UINT64_C(0x9e3779b97f4a7c15));
        observed[i] = 0u;
    }

    /* Phase 1: check PCS callee-saved d8..d15 across delay(1) */
    uint64_t saved_d[8];
    int32_t drc = 0;
    __asm__ volatile(
        "stp d8,  d9,  [%[sav], #0]\n"
        "stp d10, d11, [%[sav], #16]\n"
        "stp d12, d13, [%[sav], #32]\n"
        "stp d14, d15, [%[sav], #48]\n"
        "ldp d8,  d9,  [%[exp], #0]\n"
        "ldp d10, d11, [%[exp], #16]\n"
        "ldp d12, d13, [%[exp], #32]\n"
        "ldp d14, d15, [%[exp], #48]\n"
        "mov w0, #1\n"
        "blr %[fn]\n"
        "mov %w[rc], w0\n"
        "stp d8,  d9,  [%[obs], #0]\n"
        "stp d10, d11, [%[obs], #16]\n"
        "stp d12, d13, [%[obs], #32]\n"
        "stp d14, d15, [%[obs], #48]\n"
        "ldp d8,  d9,  [%[sav], #0]\n"
        "ldp d10, d11, [%[sav], #16]\n"
        "ldp d12, d13, [%[sav], #32]\n"
        "ldp d14, d15, [%[sav], #48]\n"
        : [rc] "=&r"(drc)
        : [sav] "r"(saved_d), [exp] "r"(expected), [obs] "r"(observed), [fn] "r"(delay)
        : "x0", "x1", "x2", "x3", "x4", "x5", "x6", "x7", "x8", "x9", "x10", "x11",
          "x12", "x13", "x14", "x15", "x16", "x17", "x30",
          "v0", "v1", "v2", "v3", "v4", "v5", "v6", "v7",
          "v16", "v17", "v18", "v19", "v20", "v21", "v22", "v23",
          "v24", "v25", "v26", "v27", "v28", "v29", "v30", "v31", "cc", "memory"
    );
    if (drc != 0) {
        return V71R7_NEON_FAILED;
    }
    for (unsigned i = 0u; i < 8u; ++i) {
        if (observed[i] != expected[i]) {
            return V71R7_NEON_FAILED;
        }
    }

    /* Phase 2: load all v0..v31 (64 x 64-bit lanes), wait briefly, verify all 64 lanes */
    __asm__ volatile(
        "stp d8,  d9,  [%[sav], #0]\n"
        "stp d10, d11, [%[sav], #16]\n"
        "stp d12, d13, [%[sav], #32]\n"
        "stp d14, d15, [%[sav], #48]\n"
        "mov x9, %[exp]\n"
        "ld1 {v0.16b-v3.16b},   [x9], #64\n"
        "ld1 {v4.16b-v7.16b},   [x9], #64\n"
        "ld1 {v8.16b-v11.16b},  [x9], #64\n"
        "ld1 {v12.16b-v15.16b}, [x9], #64\n"
        "ld1 {v16.16b-v19.16b}, [x9], #64\n"
        "ld1 {v20.16b-v23.16b}, [x9], #64\n"
        "ld1 {v24.16b-v27.16b}, [x9], #64\n"
        "ld1 {v28.16b-v31.16b}, [x9], #64\n"
        "mov w10, #1000\n"
        "1: yield\n"
        "subs w10, w10, #1\n"
        "b.ne 1b\n"
        "mov x9, %[obs]\n"
        "st1 {v0.16b-v3.16b},   [x9], #64\n"
        "st1 {v4.16b-v7.16b},   [x9], #64\n"
        "st1 {v8.16b-v11.16b},  [x9], #64\n"
        "st1 {v12.16b-v15.16b}, [x9], #64\n"
        "st1 {v16.16b-v19.16b}, [x9], #64\n"
        "st1 {v20.16b-v23.16b}, [x9], #64\n"
        "st1 {v24.16b-v27.16b}, [x9], #64\n"
        "st1 {v28.16b-v31.16b}, [x9], #64\n"
        "ldp d8,  d9,  [%[sav], #0]\n"
        "ldp d10, d11, [%[sav], #16]\n"
        "ldp d12, d13, [%[sav], #32]\n"
        "ldp d14, d15, [%[sav], #48]\n"
        :
        : [sav] "r"(saved_d), [exp] "r"(expected), [obs] "r"(observed)
        : "x9", "x10",
          "v0", "v1", "v2", "v3", "v4", "v5", "v6", "v7",
          "v16", "v17", "v18", "v19", "v20", "v21", "v22", "v23",
          "v24", "v25", "v26", "v27", "v28", "v29", "v30", "v31", "cc", "memory"
    );
    for (unsigned i = 0u; i < 64u; ++i) {
        if (observed[i] != expected[i]) {
            return V71R7_NEON_FAILED;
        }
    }
    return V71R7_NEON_PASS;
}

#else

unsigned v71r7_neon_sentinel_hw_probe(int32_t (*delay)(uint32_t))
{
    return (delay && delay(1u) == 0) ? V71R7_NEON_PASS : V71R7_NEON_FAILED;
}

#endif
