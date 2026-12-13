/* SPDX-License-Identifier: MIT
 * Clean-Room V6 Physical Optical Halation — Scalar & AArch64 NEON Bit-Exact Kernels.
 * Freestanding C11, zero floating-point instructions, zero .data/.bss,
 * SCTLR_EL1.A (-mstrict-align) safe via ld1/st1 helpers.
 *
 * Compilation modes:
 *   - HZ6_STANDALONE : single-TU standalone host/ARM64 binary (static defs + tables)
 *   - HZ6_KERNELS_IMPL (inside z8_hdf_kernels.c): emits .ext_menu.halv6* NEON defs + LUTs
 *   - header-only (inside z8_hdf.c): extern declarations only (-mgeneral-regs-only safe)
 */
#ifndef Z8_HALATION_V6_KERNELS_H
#define Z8_HALATION_V6_KERNELS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef signed char        hz6_s8;
typedef unsigned char      hz6_u8;
typedef signed short       hz6_s16;
typedef unsigned short     hz6_u16;
typedef signed int         hz6_s32;
typedef unsigned int       hz6_u32;
typedef unsigned long long hz6_u64;
typedef unsigned long      hz6_usize;

#define HZ6_FN    __attribute__((section(".ext_menu.halv6")))
#define HZ6_NOINL __attribute__((noinline, section(".ext_menu.halv6")))
#define HZ6_RO    __attribute__((section(".ext_menu.halv6_ro")))

#if defined(__aarch64__) && defined(__ARM_NEON) && !defined(HDF_SCALAR)
#define HZ6_NEON 1
#else
#define HZ6_NEON 0
#endif

#if defined(HZ6_STANDALONE)
#define HZ6_LINK static
#define HZ6_RO_LINK static const
#else
#define HZ6_LINK
#define HZ6_RO_LINK const
#endif

typedef struct {
    hz6_u32 knee_lo_r;
    hz6_u32 slope_cont_r;
    hz6_u32 knee_hi_r;
    hz6_u32 inv_span_hi_r;
    hz6_u32 bquad_hi_r;
    hz6_u32 knee_sup_r;
    hz6_u32 sup_boost_r;
    hz6_u32 knee_lo_g;
    hz6_u32 slope_cont_g;
    hz6_u32 knee_hi_g;
    hz6_u32 inv_span_hi_g;
    hz6_u32 bquad_hi_g;
} Hz6S1Cfg;

typedef struct {
    hz6_u32 comp_gain_q8;
    hz6_u32 g_ratio_q8;
    hz6_u32 spill_thr;
    hz6_u32 spill_q8;
    hz6_u32 dir_b_q8;
    hz6_u32 dir_g_q8;
    hz6_u32 rg_bleed_q8;
    hz6_u32 k_r_q12;
    hz6_u32 k_g_q12;
    hz6_u32 dither_en;
    Hz6S1Cfg s1;
} Hz6CompCfg;

#if !defined(HZ6_STANDALONE) && !defined(HZ6_KERNELS_IMPL)
extern const hz6_u16 g_v6_srgb_to_lin_q16[256] HZ6_RO;
extern const hz6_u16 g_v6_srgb_to_exp_q16[256] HZ6_RO;
extern const hz6_u16 g_v6_exp_to_lin_pwl[66] HZ6_RO;
extern const hz6_u8  g_v6_lin_toe_lo[64] HZ6_RO;
extern const hz6_u8  g_v6_lin_hi_lo[1024] HZ6_RO;
extern const hz6_s8  g_v6_bayer4[4][4] HZ6_RO;
#endif

HZ6_LINK void HZ6_NOINL hz6_s1_accum_row_v6(
    const hz6_u8 *y_row, const hz6_u8 *c_row,
    hz6_u32 width, hz6_u32 block_size, hz6_u32 gw, hz6_u32 gw1,
    const Hz6S1Cfg *cfg,
    hz6_u32 *acc_r, hz6_u16 *max_r, hz6_u16 *hicnt_r,
    hz6_u32 *acc_sup, hz6_u32 *acc_g, hz6_u32 *acc_y);

HZ6_LINK void HZ6_NOINL hz6_ds2x_u16_v6(
    const hz6_u16 *src, hz6_u32 sw, hz6_u32 sh, hz6_u32 sstride,
    hz6_u16 *dst, hz6_u32 dw, hz6_u32 dh, hz6_u32 dstride);

HZ6_LINK void HZ6_NOINL hz6_box_blur_3pass_v6(
    hz6_u16 *grid, hz6_u16 *tmp_row,
    hz6_u32 w, hz6_u32 h, hz6_u32 stride, hz6_u32 rad);

HZ6_LINK void HZ6_NOINL hz6_box_blur_u8_1pass_v6(
    hz6_u8 *grid, hz6_u16 *tmp_row,
    hz6_u32 w, hz6_u32 h, hz6_u32 stride, hz6_u32 rad);

HZ6_LINK void HZ6_NOINL hz6_mix_4scale_tir_row_v6(
    hz6_u16 *row0,
    const hz6_u16 *r1a, const hz6_u16 *r1b, hz6_u32 fy1,
    const hz6_u16 *r2a, const hz6_u16 *r2b, hz6_u32 fy2,
    const hz6_u16 *r3a, const hz6_u16 *r3b, hz6_u32 fy3,
    const hz6_u16 *gx1, const hz6_u8 *fx1, hz6_u32 gw1,
    const hz6_u16 *gx2, const hz6_u8 *fx2, hz6_u32 gw2,
    const hz6_u16 *gx3, const hz6_u8 *fx3, hz6_u32 gw3,
    hz6_u32 gw, const hz6_u8 w_scales[4], hz6_u32 w_tir_q8, hz6_u32 kg_q12);

HZ6_LINK void HZ6_NOINL hz6_mix_2scale_g_row_v6(
    hz6_u16 *row1,
    const hz6_u16 *r2a, const hz6_u16 *r2b, hz6_u32 fy2,
    const hz6_u16 *gx2, const hz6_u8 *fx2, hz6_u32 gw2,
    hz6_u32 gw1, const hz6_u8 w_scales[2], hz6_u32 kg_q12);

HZ6_LINK void HZ6_NOINL hz6_composite_row_v6(
    hz6_u8 *y_row, hz6_u8 *c_row,
    const hz6_u16 *vr_q15, const hz6_u16 *vg_q15,
    const hz6_u16 *gx_r, const hz6_u8 *fx_r,
    const hz6_u16 *gx_g, const hz6_u8 *fx_g,
    hz6_u16 *tile_sr, hz6_u16 *tile_sg,
    hz6_s8 *dcb_stash, hz6_s8 *dcr_stash,
    hz6_u32 width, hz6_u32 y_idx,
    hz6_u32 chroma_mode, const Hz6CompCfg *cfg);

#if defined(HZ6_KERNELS_IMPL) || defined(HZ6_STANDALONE)

#if HZ6_NEON
#include <arm_neon.h>

static inline uint8x16_t HZ6_FN hz6_ld1_u8(const hz6_u8 *p) {
    uint8x16_t v;
    __asm__("ld1 {%0.16b}, [%1]" : "=w"(v) : "r"(p) : "memory");
    return v;
}
static inline void HZ6_FN hz6_st1_u8(hz6_u8 *p, uint8x16_t v) {
    __asm__ volatile("st1 {%0.16b}, [%1]" : : "w"(v), "r"(p) : "memory");
}
static inline uint16x8_t HZ6_FN hz6_ld1_u16(const hz6_u16 *p) {
    uint16x8_t v;
    __asm__("ld1 {%0.8h}, [%1]" : "=w"(v) : "r"(p) : "memory");
    return v;
}
static inline void HZ6_FN hz6_st1_u16(hz6_u16 *p, uint16x8_t v) {
    __asm__ volatile("st1 {%0.8h}, [%1]" : : "w"(v), "r"(p) : "memory");
}
static inline uint16x4_t HZ6_FN hz6_ld1_4h(const hz6_u16 *p) {
    uint16x4_t v;
    __asm__("ld1 {%0.4h}, [%1]" : "=w"(v) : "r"(p) : "memory");
    return v;
}
static inline void HZ6_FN hz6_st1_4h(hz6_u16 *p, uint16x4_t v) {
    __asm__ volatile("st1 {%0.4h}, [%1]" : : "w"(v), "r"(p) : "memory");
}
#endif /* HZ6_NEON */

HZ6_RO_LINK hz6_u16 _Alignas(16) g_v6_srgb_to_lin_q16[256] HZ6_RO = {
        0U,    20U,    40U,    60U,    80U,    99U,   119U,   139U,   159U,   179U,   199U,   219U,   241U,   264U,   288U,   313U,
      340U,   367U,   396U,   427U,   458U,   491U,   526U,   562U,   599U,   637U,   677U,   718U,   761U,   805U,   851U,   898U,
      947U,   997U,  1048U,  1101U,  1156U,  1212U,  1270U,  1330U,  1391U,  1453U,  1517U,  1583U,  1651U,  1720U,  1790U,  1863U,
     1937U,  2013U,  2090U,  2170U,  2250U,  2333U,  2418U,  2504U,  2592U,  2681U,  2773U,  2866U,  2961U,  3058U,  3157U,  3258U,
     3360U,  3464U,  3570U,  3678U,  3788U,  3900U,  4014U,  4129U,  4247U,  4366U,  4488U,  4611U,  4736U,  4864U,  4993U,  5124U,
     5257U,  5392U,  5530U,  5669U,  5810U,  5953U,  6099U,  6246U,  6395U,  6547U,  6700U,  6856U,  7014U,  7174U,  7335U,  7500U,
     7666U,  7834U,  8004U,  8177U,  8352U,  8528U,  8708U,  8889U,  9072U,  9258U,  9445U,  9635U,  9828U, 10022U, 10219U, 10417U,
    10619U, 10822U, 11028U, 11235U, 11446U, 11658U, 11873U, 12090U, 12309U, 12530U, 12754U, 12980U, 13209U, 13440U, 13673U, 13909U,
    14146U, 14387U, 14629U, 14874U, 15122U, 15371U, 15623U, 15878U, 16135U, 16394U, 16656U, 16920U, 17187U, 17456U, 17727U, 18001U,
    18277U, 18556U, 18837U, 19121U, 19407U, 19696U, 19987U, 20281U, 20577U, 20876U, 21177U, 21481U, 21787U, 22096U, 22407U, 22721U,
    23038U, 23357U, 23678U, 24002U, 24329U, 24658U, 24990U, 25325U, 25662U, 26001U, 26344U, 26688U, 27036U, 27386U, 27739U, 28094U,
    28452U, 28813U, 29176U, 29542U, 29911U, 30282U, 30656U, 31033U, 31412U, 31794U, 32179U, 32567U, 32957U, 33350U, 33745U, 34143U,
    34544U, 34948U, 35355U, 35764U, 36176U, 36591U, 37008U, 37429U, 37852U, 38278U, 38706U, 39138U, 39572U, 40009U, 40449U, 40891U,
    41337U, 41785U, 42236U, 42690U, 43147U, 43606U, 44069U, 44534U, 45002U, 45473U, 45947U, 46423U, 46903U, 47385U, 47871U, 48359U,
    48850U, 49344U, 49841U, 50341U, 50844U, 51349U, 51858U, 52369U, 52884U, 53401U, 53921U, 54445U, 54971U, 55500U, 56032U, 56567U,
    57105U, 57646U, 58190U, 58737U, 59287U, 59840U, 60396U, 60955U, 61517U, 62082U, 62650U, 63221U, 63795U, 64372U, 64952U, 65535U,
};

HZ6_RO_LINK hz6_u16 _Alignas(16) g_v6_srgb_to_exp_q16[256] HZ6_RO = {
        0U,     8U,    15U,    23U,    30U,    37U,    45U,    52U,    60U,    67U,    75U,    82U,    91U,    99U,   108U,   118U,
      128U,   138U,   149U,   161U,   173U,   185U,   198U,   212U,   226U,   240U,   256U,   271U,   287U,   304U,   322U,   340U,
      358U,   377U,   397U,   417U,   438U,   460U,   482U,   505U,   529U,   553U,   577U,   603U,   629U,   656U,   683U,   711U,
      740U,   770U,   800U,   831U,   862U,   895U,   928U,   962U,   997U,  1032U,  1068U,  1105U,  1143U,  1181U,  1221U,  1261U,
     1302U,  1343U,  1386U,  1429U,  1474U,  1519U,  1565U,  1612U,  1660U,  1708U,  1758U,  1809U,  1860U,  1913U,  1966U,  2020U,
     2075U,  2132U,  2189U,  2247U,  2307U,  2367U,  2428U,  2491U,  2554U,  2619U,  2684U,  2751U,  2819U,  2888U,  2958U,  3029U,
     3101U,  3175U,  3250U,  3326U,  3403U,  3481U,  3561U,  3642U,  3724U,  3808U,  3892U,  3979U,  4067U,  4155U,  4246U,  4337U,
     4431U,  4525U,  4622U,  4719U,  4818U,  4919U,  5021U,  5125U,  5230U,  5336U,  5445U,  5555U,  5667U,  5781U,  5896U,  6014U,
     6132U,  6253U,  6375U,  6500U,  6626U,  6754U,  6884U,  7017U,  7151U,  7287U,  7425U,  7566U,  7709U,  7853U,  8000U,  8149U,
     8301U,  8455U,  8611U,  8770U,  8930U,  9094U,  9260U,  9429U,  9600U,  9774U,  9951U, 10131U, 10313U, 10498U, 10686U, 10877U,
    11072U, 11269U, 11469U, 11673U, 11880U, 12090U, 12303U, 12521U, 12742U, 12965U, 13194U, 13425U, 13661U, 13900U, 14144U, 14391U,
    14643U, 14899U, 15159U, 15424U, 15693U, 15967U, 16246U, 16529U, 16817U, 17111U, 17410U, 17714U, 18024U, 18339U, 18659U, 18986U,
    19318U, 19657U, 20002U, 20354U, 20711U, 21076U, 21448U, 21827U, 22213U, 22607U, 23007U, 23417U, 23834U, 24260U, 24694U, 25137U,
    25589U, 26050U, 26521U, 27002U, 27493U, 27994U, 28506U, 29029U, 29564U, 30110U, 30669U, 31239U, 31823U, 32420U, 33032U, 33657U,
    34296U, 34952U, 35622U, 36310U, 37014U, 37735U, 38475U, 39232U, 40010U, 40807U, 41625U, 42467U, 43329U, 44215U, 45125U, 46061U,
    47023U, 48012U, 49030U, 50078U, 51157U, 52269U, 53414U, 54595U, 55812U, 57069U, 58366U, 59706U, 61090U, 62521U, 64001U, 65533U,
};

HZ6_RO_LINK hz6_u16 _Alignas(16) g_v6_exp_to_lin_pwl[66] HZ6_RO = {
        0U,  2661U,  5191U,  7598U,  9892U, 12080U, 14170U, 16167U, 18079U, 19910U, 21665U,
    23349U, 24966U, 26520U, 28015U, 29454U, 30840U, 32177U, 33465U, 34709U, 35910U, 37071U,
    38193U, 39279U, 40330U, 41348U, 42334U, 43290U, 44217U, 45117U, 45990U, 46838U, 47663U,
    48464U, 49243U, 50000U, 50738U, 51455U, 52154U, 52835U, 53499U, 54146U, 54776U, 55392U,
    55992U, 56578U, 57150U, 57709U, 58254U, 58787U, 59309U, 59818U, 60316U, 60804U, 61280U,
    61747U, 62204U, 62651U, 63089U, 63517U, 63938U, 64349U, 64753U, 65148U, 65535U, 65535U,
};

HZ6_RO_LINK hz6_u8 _Alignas(16) g_v6_lin_toe_lo[64] HZ6_RO = {
        0U,     1U,     2U,     2U,     3U,     4U,     5U,     6U,     6U,     7U,     8U,     9U,    10U,    10U,    11U,    12U,
       13U,    13U,    14U,    15U,    15U,    16U,    16U,    17U,    18U,    18U,    19U,    19U,    20U,    20U,    21U,    21U,
       22U,    22U,    23U,    23U,    23U,    24U,    24U,    25U,    25U,    25U,    26U,    26U,    27U,    27U,    27U,    28U,
       28U,    29U,    29U,    29U,    30U,    30U,    30U,    31U,    31U,    31U,    32U,    32U,    32U,    33U,    33U,    33U,
};

HZ6_RO_LINK hz6_u8 _Alignas(16) g_v6_lin_hi_lo[1024] HZ6_RO = {
        0U,     3U,     6U,    10U,    13U,    15U,    18U,    20U,    22U,    23U,    25U,    27U,    28U,    30U,    31U,    32U,
       34U,    35U,    36U,    37U,    38U,    39U,    40U,    41U,    42U,    43U,    44U,    45U,    46U,    47U,    48U,    49U,
       49U,    50U,    51U,    52U,    53U,    53U,    54U,    55U,    56U,    56U,    57U,    58U,    58U,    59U,    60U,    60U,
       61U,    62U,    62U,    63U,    64U,    64U,    65U,    66U,    66U,    67U,    67U,    68U,    68U,    69U,    70U,    70U,
       71U,    71U,    72U,    72U,    73U,    73U,    74U,    74U,    75U,    75U,    76U,    77U,    77U,    77U,    78U,    78U,
       79U,    79U,    80U,    80U,    81U,    81U,    82U,    82U,    83U,    83U,    84U,    84U,    85U,    85U,    85U,    86U,
       86U,    87U,    87U,    88U,    88U,    88U,    89U,    89U,    90U,    90U,    91U,    91U,    91U,    92U,    92U,    93U,
       93U,    93U,    94U,    94U,    95U,    95U,    95U,    96U,    96U,    96U,    97U,    97U,    98U,    98U,    98U,    99U,
       99U,    99U,   100U,   100U,   101U,   101U,   101U,   102U,   102U,   102U,   103U,   103U,   103U,   104U,   104U,   104U,
      105U,   105U,   105U,   106U,   106U,   106U,   107U,   107U,   107U,   108U,   108U,   108U,   109U,   109U,   109U,   110U,
      110U,   110U,   111U,   111U,   111U,   112U,   112U,   112U,   113U,   113U,   113U,   114U,   114U,   114U,   115U,   115U,
      115U,   115U,   116U,   116U,   116U,   117U,   117U,   117U,   118U,   118U,   118U,   118U,   119U,   119U,   119U,   120U,
      120U,   120U,   120U,   121U,   121U,   121U,   122U,   122U,   122U,   122U,   123U,   123U,   123U,   124U,   124U,   124U,
      124U,   125U,   125U,   125U,   126U,   126U,   126U,   126U,   127U,   127U,   127U,   127U,   128U,   128U,   128U,   129U,
      129U,   129U,   129U,   130U,   130U,   130U,   130U,   131U,   131U,   131U,   131U,   132U,   132U,   132U,   132U,   133U,
      133U,   133U,   133U,   134U,   134U,   134U,   134U,   135U,   135U,   135U,   135U,   136U,   136U,   136U,   136U,   137U,
      137U,   137U,   137U,   138U,   138U,   138U,   138U,   139U,   139U,   139U,   139U,   140U,   140U,   140U,   140U,   141U,
      141U,   141U,   141U,   142U,   142U,   142U,   142U,   142U,   143U,   143U,   143U,   143U,   144U,   144U,   144U,   144U,
      145U,   145U,   145U,   145U,   145U,   146U,   146U,   146U,   146U,   147U,   147U,   147U,   147U,   148U,   148U,   148U,
      148U,   148U,   149U,   149U,   149U,   149U,   149U,   150U,   150U,   150U,   150U,   151U,   151U,   151U,   151U,   151U,
      152U,   152U,   152U,   152U,   153U,   153U,   153U,   153U,   153U,   154U,   154U,   154U,   154U,   154U,   155U,   155U,
      155U,   155U,   155U,   156U,   156U,   156U,   156U,   157U,   157U,   157U,   157U,   157U,   158U,   158U,   158U,   158U,
      158U,   159U,   159U,   159U,   159U,   159U,   160U,   160U,   160U,   160U,   160U,   161U,   161U,   161U,   161U,   161U,
      162U,   162U,   162U,   162U,   162U,   163U,   163U,   163U,   163U,   163U,   164U,   164U,   164U,   164U,   164U,   165U,
      165U,   165U,   165U,   165U,   166U,   166U,   166U,   166U,   166U,   166U,   167U,   167U,   167U,   167U,   167U,   168U,
      168U,   168U,   168U,   168U,   169U,   169U,   169U,   169U,   169U,   170U,   170U,   170U,   170U,   170U,   170U,   171U,
      171U,   171U,   171U,   171U,   172U,   172U,   172U,   172U,   172U,   172U,   173U,   173U,   173U,   173U,   173U,   174U,
      174U,   174U,   174U,   174U,   174U,   175U,   175U,   175U,   175U,   175U,   176U,   176U,   176U,   176U,   176U,   176U,
      177U,   177U,   177U,   177U,   177U,   177U,   178U,   178U,   178U,   178U,   178U,   179U,   179U,   179U,   179U,   179U,
      179U,   180U,   180U,   180U,   180U,   180U,   180U,   181U,   181U,   181U,   181U,   181U,   181U,   182U,   182U,   182U,
      182U,   182U,   183U,   183U,   183U,   183U,   183U,   183U,   184U,   184U,   184U,   184U,   184U,   184U,   185U,   185U,
      185U,   185U,   185U,   185U,   186U,   186U,   186U,   186U,   186U,   186U,   187U,   187U,   187U,   187U,   187U,   187U,
      188U,   188U,   188U,   188U,   188U,   188U,   188U,   189U,   189U,   189U,   189U,   189U,   189U,   190U,   190U,   190U,
      190U,   190U,   190U,   191U,   191U,   191U,   191U,   191U,   191U,   192U,   192U,   192U,   192U,   192U,   192U,   193U,
      193U,   193U,   193U,   193U,   193U,   193U,   194U,   194U,   194U,   194U,   194U,   194U,   195U,   195U,   195U,   195U,
      195U,   195U,   195U,   196U,   196U,   196U,   196U,   196U,   196U,   197U,   197U,   197U,   197U,   197U,   197U,   198U,
      198U,   198U,   198U,   198U,   198U,   198U,   199U,   199U,   199U,   199U,   199U,   199U,   199U,   200U,   200U,   200U,
      200U,   200U,   200U,   201U,   201U,   201U,   201U,   201U,   201U,   201U,   202U,   202U,   202U,   202U,   202U,   202U,
      202U,   203U,   203U,   203U,   203U,   203U,   203U,   204U,   204U,   204U,   204U,   204U,   204U,   204U,   205U,   205U,
      205U,   205U,   205U,   205U,   205U,   206U,   206U,   206U,   206U,   206U,   206U,   206U,   207U,   207U,   207U,   207U,
      207U,   207U,   207U,   208U,   208U,   208U,   208U,   208U,   208U,   208U,   209U,   209U,   209U,   209U,   209U,   209U,
      209U,   210U,   210U,   210U,   210U,   210U,   210U,   210U,   211U,   211U,   211U,   211U,   211U,   211U,   211U,   212U,
      212U,   212U,   212U,   212U,   212U,   212U,   213U,   213U,   213U,   213U,   213U,   213U,   213U,   214U,   214U,   214U,
      214U,   214U,   214U,   214U,   214U,   215U,   215U,   215U,   215U,   215U,   215U,   215U,   216U,   216U,   216U,   216U,
      216U,   216U,   216U,   217U,   217U,   217U,   217U,   217U,   217U,   217U,   217U,   218U,   218U,   218U,   218U,   218U,
      218U,   218U,   219U,   219U,   219U,   219U,   219U,   219U,   219U,   219U,   220U,   220U,   220U,   220U,   220U,   220U,
      220U,   221U,   221U,   221U,   221U,   221U,   221U,   221U,   221U,   222U,   222U,   222U,   222U,   222U,   222U,   222U,
      223U,   223U,   223U,   223U,   223U,   223U,   223U,   223U,   224U,   224U,   224U,   224U,   224U,   224U,   224U,   224U,
      225U,   225U,   225U,   225U,   225U,   225U,   225U,   226U,   226U,   226U,   226U,   226U,   226U,   226U,   226U,   227U,
      227U,   227U,   227U,   227U,   227U,   227U,   227U,   228U,   228U,   228U,   228U,   228U,   228U,   228U,   228U,   229U,
      229U,   229U,   229U,   229U,   229U,   229U,   229U,   230U,   230U,   230U,   230U,   230U,   230U,   230U,   230U,   231U,
      231U,   231U,   231U,   231U,   231U,   231U,   231U,   232U,   232U,   232U,   232U,   232U,   232U,   232U,   232U,   233U,
      233U,   233U,   233U,   233U,   233U,   233U,   233U,   234U,   234U,   234U,   234U,   234U,   234U,   234U,   234U,   235U,
      235U,   235U,   235U,   235U,   235U,   235U,   235U,   236U,   236U,   236U,   236U,   236U,   236U,   236U,   236U,   236U,
      237U,   237U,   237U,   237U,   237U,   237U,   237U,   237U,   238U,   238U,   238U,   238U,   238U,   238U,   238U,   238U,
      239U,   239U,   239U,   239U,   239U,   239U,   239U,   239U,   239U,   240U,   240U,   240U,   240U,   240U,   240U,   240U,
      240U,   241U,   241U,   241U,   241U,   241U,   241U,   241U,   241U,   242U,   242U,   242U,   242U,   242U,   242U,   242U,
      242U,   242U,   243U,   243U,   243U,   243U,   243U,   243U,   243U,   243U,   243U,   244U,   244U,   244U,   244U,   244U,
      244U,   244U,   244U,   245U,   245U,   245U,   245U,   245U,   245U,   245U,   245U,   245U,   246U,   246U,   246U,   246U,
      246U,   246U,   246U,   246U,   246U,   247U,   247U,   247U,   247U,   247U,   247U,   247U,   247U,   248U,   248U,   248U,
      248U,   248U,   248U,   248U,   248U,   248U,   249U,   249U,   249U,   249U,   249U,   249U,   249U,   249U,   249U,   250U,
      250U,   250U,   250U,   250U,   250U,   250U,   250U,   250U,   251U,   251U,   251U,   251U,   251U,   251U,   251U,   251U,
      251U,   252U,   252U,   252U,   252U,   252U,   252U,   252U,   252U,   252U,   253U,   253U,   253U,   253U,   253U,   253U,
      253U,   253U,   253U,   254U,   254U,   254U,   254U,   254U,   254U,   254U,   254U,   254U,   255U,   255U,   255U,   255U,
};

HZ6_RO_LINK hz6_s8 _Alignas(16) g_v6_bayer4[4][4] HZ6_RO = {
    { -15,   1, -11,   5 },
    {   9,  -7,  13,  -3 },
    {  -9,   7, -13,   3 },
    {  15,  -1,  11,  -5 }
};

static inline hz6_u8 HZ6_FN hz6_clamp_u8(hz6_s32 v) {
    return (hz6_u8)(v < 0 ? 0 : (v > 255 ? 255 : v));
}

static inline hz6_s8 HZ6_FN hz6_clamp_s8(hz6_s32 v) {
    return (hz6_s8)(v < -128 ? -128 : (v > 127 ? 127 : v));
}

static inline hz6_u16 HZ6_FN hz6_exp_to_lin_q16(hz6_u32 hq) {
    if (hq >= 65536U) return 65535U;
    hz6_u32 idx = hq >> 10;
    hz6_u32 frac = hq & 1023U;
    hz6_u32 v0 = g_v6_exp_to_lin_pwl[idx];
    hz6_u32 v1 = g_v6_exp_to_lin_pwl[idx + 1U];
    hz6_u32 out = v0 + ((frac * (v1 - v0) + 512U) >> 10);
    return (hz6_u16)(out > 65535U ? 65535U : out);
}

static inline hz6_u8 HZ6_FN hz6_srgb_u8_dither(hz6_u32 lq16, hz6_s32 bayer_val, hz6_u32 dither_en) {
    if (lq16 == 0U) return 0U;
    if (lq16 >= 65535U) return 255U;

    hz6_u32 lo = (lq16 < 1024U) ? (hz6_u32)g_v6_lin_toe_lo[lq16 >> 4]
                                : (hz6_u32)g_v6_lin_hi_lo[lq16 >> 6];
    if (lo < 255U) {
        hz6_u32 thresh = ((hz6_u32)g_v6_srgb_to_lin_q16[lo] +
                          (hz6_u32)g_v6_srgb_to_lin_q16[lo + 1U] + 1U) >> 1;
        if (lq16 >= thresh) lo += 1U;
    }

    if (dither_en && lo < 255U) {
        hz6_s32 bin_lo = (hz6_s32)g_v6_srgb_to_lin_q16[lo];
        hz6_s32 bin_hi = (hz6_s32)g_v6_srgb_to_lin_q16[lo + 1U];
        hz6_s32 step = bin_hi - bin_lo;
        hz6_s32 l_adj = (hz6_s32)lq16 + ((step * bayer_val) >> 5);
        hz6_s32 thresh_hi = (bin_lo + bin_hi + 1) >> 1;
        if (l_adj >= thresh_hi) return (hz6_u8)(lo + 1U);
        if (lo > 0U) {
            hz6_s32 thresh_lo = ((hz6_s32)g_v6_srgb_to_lin_q16[lo - 1U] + bin_lo + 1) >> 1;
            if (l_adj < thresh_lo) return (hz6_u8)(lo - 1U);
        }
    }
    return (hz6_u8)lo;
}

static inline hz6_u32 HZ6_FN hz6_eval_driver(
    hz6_u32 drv_q16, hz6_u32 knee_lo, hz6_u32 slope_cont,
    hz6_u32 knee_hi, hz6_u32 inv_span_hi, hz6_u32 bquad_hi,
    hz6_u32 knee_sup, hz6_u32 sup_boost, hz6_u32 *sup_out)
{
    hz6_u32 cont = (drv_q16 > knee_lo) ? (((drv_q16 - knee_lo) * slope_cont + 32768U) >> 16) : 0U;
    hz6_u32 extra = 0U;
    if (drv_q16 > knee_hi) {
        hz6_u32 t = ((drv_q16 - knee_hi) * inv_span_hi) >> 16;
        hz6_u32 quad = (t * t) >> 10;
        hz6_u32 boost = (quad * bquad_hi) >> 10;
        if (boost > 65535U) boost = 65535U;
        extra = (boost * drv_q16 + 32768U) >> 16;
    }
    hz6_u32 sup = 0U;
    if (sup_out && drv_q16 > knee_sup && sup_boost > 0U) {
        hz6_u32 u = ((drv_q16 - knee_sup) * 256U) / (65535U - knee_sup + 1U);
        if (u > 256U) u = 256U;
        hz6_u32 u3 = (u * u * u) >> 16;
        sup = (u3 * sup_boost) >> 8;
        if (sup > 520000U) sup = 520000U;
    }
    if (sup_out) *sup_out = sup;
    hz6_u32 base = cont + extra;
    return (base > 520000U) ? 520000U : base;
}

#if HZ6_NEON
static void HZ6_NOINL hz6_s1_ycc16_neon(
    const hz6_u8 *y_row, const hz6_u8 *c_row,
    hz6_u8 *yb, hz6_u8 *rb, hz6_u8 *gb, hz6_u8 *bb, hz6_u8 *max_rg_out)
{
    int16x4_t v359 = vdup_n_s16(359);
    int16x4_t v88  = vdup_n_s16(88);
    int16x4_t v183 = vdup_n_s16(183);
    int16x4_t v454 = vdup_n_s16(454);
    int32x4_t v128_32 = vdupq_n_s32(128);
    int16x8_t v128 = vdupq_n_s16(128);

    uint8x16_t vy8 = hz6_ld1_u8(y_row);
    uint8x16_t vc8 = hz6_ld1_u8(c_row);
    uint8x16x2_t vcc = vuzpq_u8(vc8, vc8);
    int16x8_t cb = vsubq_s16(vreinterpretq_s16_u16(vmovl_u8(vget_low_u8(vcc.val[0]))), v128);
    int16x8_t cr = vsubq_s16(vreinterpretq_s16_u16(vmovl_u8(vget_low_u8(vcc.val[1]))), v128);

    int16x8_t dr8 = vcombine_s16(
        vshrn_n_s32(vmlal_s16(v128_32, vget_low_s16(cr), v359), 8),
        vshrn_n_s32(vmlal_s16(v128_32, vget_high_s16(cr), v359), 8));
    int16x8_t dg8 = vnegq_s16(vcombine_s16(
        vshrn_n_s32(vmlal_s16(vmlal_s16(v128_32, vget_low_s16(cb), v88), vget_low_s16(cr), v183), 8),
        vshrn_n_s32(vmlal_s16(vmlal_s16(v128_32, vget_high_s16(cb), v88), vget_high_s16(cr), v183), 8)));
    int16x8_t db8 = vcombine_s16(
        vshrn_n_s32(vmlal_s16(v128_32, vget_low_s16(cb), v454), 8),
        vshrn_n_s32(vmlal_s16(v128_32, vget_high_s16(cb), v454), 8));

    int16x8x2_t drp = vzipq_s16(dr8, dr8);
    int16x8x2_t dgp = vzipq_s16(dg8, dg8);
    int16x8x2_t dbp = vzipq_s16(db8, db8);
    int16x8_t ylo = vreinterpretq_s16_u16(vmovl_u8(vget_low_u8(vy8)));
    int16x8_t yhi = vreinterpretq_s16_u16(vmovl_u8(vget_high_u8(vy8)));

    uint8x16_t vr = vcombine_u8(vqmovun_s16(vaddq_s16(ylo, drp.val[0])),
                                vqmovun_s16(vaddq_s16(yhi, drp.val[1])));
    uint8x16_t vg = vcombine_u8(vqmovun_s16(vaddq_s16(ylo, dgp.val[0])),
                                vqmovun_s16(vaddq_s16(yhi, dgp.val[1])));
    uint8x16_t vb = vcombine_u8(vqmovun_s16(vaddq_s16(ylo, dbp.val[0])),
                                vqmovun_s16(vaddq_s16(yhi, dbp.val[1])));

    hz6_st1_u8(yb, vy8);
    hz6_st1_u8(rb, vr);
    hz6_st1_u8(gb, vg);
    hz6_st1_u8(bb, vb);
    *max_rg_out = vmaxvq_u8(vmaxq_u8(vr, vg));
}
#endif

HZ6_LINK void HZ6_NOINL hz6_s1_accum_row_v6(
    const hz6_u8 *y_row, const hz6_u8 *c_row,
    hz6_u32 width, hz6_u32 block_size, hz6_u32 gw, hz6_u32 gw1,
    const Hz6S1Cfg *cfg,
    hz6_u32 *acc_r, hz6_u16 *max_r, hz6_u16 *hicnt_r,
    hz6_u32 *acc_sup, hz6_u32 *acc_g, hz6_u32 *acc_y)
{
    hz6_u32 gx = 0U, b_rem = block_size;
    hz6_u32 x = 0U;

#if HZ6_NEON
    for (; x + 16U <= width; x += 16U) {
        hz6_u8 _Alignas(16) yb[16], rb[16], gb[16], bb[16];
        hz6_u8 max_rg = 0U;
        hz6_s1_ycc16_neon(y_row + x, c_row + x, yb, rb, gb, bb, &max_rg);
        if (max_rg < 82U) {
            for (hz6_u32 k = 0U; k < 16U; ++k) {
                hz6_u32 gx1 = gx >> 1;
                if (gx1 < gw1) acc_y[gx1] += yb[k];
                if (--b_rem == 0U) {
                    ++gx;
                    b_rem = block_size;
                }
            }
            continue;
        }

        for (hz6_u32 k = 0U; k < 16U; ++k) {
            hz6_u32 gx1 = gx >> 1;
            if (gx1 < gw1) acc_y[gx1] += yb[k];
            if (rb[k] >= 82U || gb[k] >= 82U) {
                hz6_u32 lr = g_v6_srgb_to_lin_q16[rb[k]];
                hz6_u32 lg = g_v6_srgb_to_lin_q16[gb[k]];
                hz6_u32 lb = g_v6_srgb_to_lin_q16[bb[k]];
                hz6_u32 warm_q8 = 256U;
                if (lr * 4U < lb * 3U) {
                    if (lb > 0U) {
                        hz6_u32 t = (lr * 256U) / lb;
                        warm_q8 = (t * t + 128U) >> 8;
                    } else {
                        warm_q8 = 0U;
                    }
                }
                if (warm_q8 > 0U) {
                    hz6_u32 l_red_drv = (232U * lr + 24U * lg + 128U) >> 8;
                    hz6_u32 l_grn_drv = (54U * lr + 202U * lg + 128U) >> 8;
                    hz6_u32 sup_r = 0U;
                    hz6_u32 fr = hz6_eval_driver(l_red_drv, cfg->knee_lo_r, cfg->slope_cont_r,
                                                 cfg->knee_hi_r, cfg->inv_span_hi_r, cfg->bquad_hi_r,
                                                 cfg->knee_sup_r, cfg->sup_boost_r, &sup_r);
                    hz6_u32 fg = hz6_eval_driver(l_grn_drv, cfg->knee_lo_g, cfg->slope_cont_g,
                                                 cfg->knee_hi_g, cfg->inv_span_hi_g, cfg->bquad_hi_g,
                                                 65535U, 0U, (hz6_u32 *)0);
                    if (warm_q8 < 256U) {
                        fr = (fr * warm_q8 + 128U) >> 8;
                        sup_r = (sup_r * warm_q8 + 128U) >> 8;
                        fg = (fg * warm_q8 + 128U) >> 8;
                    }
                    if (gx < gw) {
                        acc_r[gx] += fr;
                        hz6_u32 tot_q12 = (fr + sup_r) >> 4;
                        if (tot_q12 > 65535U) tot_q12 = 65535U;
                        if ((hz6_u16)tot_q12 > max_r[gx]) max_r[gx] = (hz6_u16)tot_q12;
                        if (l_red_drv >= 48000U) hicnt_r[gx]++;
                    }
                    if (gx1 < gw1) {
                        acc_sup[gx1] += sup_r;
                        acc_g[gx1] += fg;
                    }
                }
            }
            if (--b_rem == 0U) {
                ++gx;
                b_rem = block_size;
            }
        }
    }
#endif

    for (; x < width; x += 2U) {
        hz6_s32 cb = (hz6_s32)c_row[x] - 128;
        hz6_s32 cr = (hz6_s32)c_row[x + 1U] - 128;
        hz6_s32 dr = (359 * cr + 128) >> 8;
        hz6_s32 dg = -((88 * cb + 183 * cr + 128) >> 8);
        hz6_s32 db = (454 * cb + 128) >> 8;

        for (hz6_u32 k = 0U; k < 2U; ++k) {
            hz6_s32 Y = (hz6_s32)y_row[x + k];
            hz6_u8 r8 = hz6_clamp_u8(Y + dr);
            hz6_u8 g8 = hz6_clamp_u8(Y + dg);
            hz6_u8 b8 = hz6_clamp_u8(Y + db);
            hz6_u32 gx1 = gx >> 1;
            if (gx1 < gw1) acc_y[gx1] += (hz6_u32)Y;
            if (r8 >= 82U || g8 >= 82U) {
                hz6_u32 lr = g_v6_srgb_to_lin_q16[r8];
                hz6_u32 lg = g_v6_srgb_to_lin_q16[g8];
                hz6_u32 lb = g_v6_srgb_to_lin_q16[b8];
                hz6_u32 warm_q8 = 256U;
                if (lr * 4U < lb * 3U) {
                    if (lb > 0U) {
                        hz6_u32 t = (lr * 256U) / lb;
                        warm_q8 = (t * t + 128U) >> 8;
                    } else {
                        warm_q8 = 0U;
                    }
                }
                if (warm_q8 > 0U) {
                    hz6_u32 l_red_drv = (232U * lr + 24U * lg + 128U) >> 8;
                    hz6_u32 l_grn_drv = (54U * lr + 202U * lg + 128U) >> 8;
                    hz6_u32 sup_r = 0U;
                    hz6_u32 fr = hz6_eval_driver(l_red_drv, cfg->knee_lo_r, cfg->slope_cont_r,
                                                 cfg->knee_hi_r, cfg->inv_span_hi_r, cfg->bquad_hi_r,
                                                 cfg->knee_sup_r, cfg->sup_boost_r, &sup_r);
                    hz6_u32 fg = hz6_eval_driver(l_grn_drv, cfg->knee_lo_g, cfg->slope_cont_g,
                                                 cfg->knee_hi_g, cfg->inv_span_hi_g, cfg->bquad_hi_g,
                                                 65535U, 0U, (hz6_u32 *)0);
                    if (warm_q8 < 256U) {
                        fr = (fr * warm_q8 + 128U) >> 8;
                        sup_r = (sup_r * warm_q8 + 128U) >> 8;
                        fg = (fg * warm_q8 + 128U) >> 8;
                    }
                    if (gx < gw) {
                        acc_r[gx] += fr;
                        hz6_u32 tot_q12 = (fr + sup_r) >> 4;
                        if (tot_q12 > 65535U) tot_q12 = 65535U;
                        if ((hz6_u16)tot_q12 > max_r[gx]) max_r[gx] = (hz6_u16)tot_q12;
                        if (l_red_drv >= 48000U) hicnt_r[gx]++;
                    }
                    if (gx1 < gw1) {
                        acc_sup[gx1] += sup_r;
                        acc_g[gx1] += fg;
                    }
                }
            }
            if (--b_rem == 0U) {
                ++gx;
                b_rem = block_size;
            }
        }
    }
}

HZ6_LINK void HZ6_NOINL hz6_ds2x_u16_v6(
    const hz6_u16 *src, hz6_u32 sw, hz6_u32 sh, hz6_u32 sstride,
    hz6_u16 *dst, hz6_u32 dw, hz6_u32 dh, hz6_u32 dstride)
{
    for (hz6_u32 y = 0U; y < dh; ++y) {
        hz6_u32 y0 = y * 2U;
        hz6_u32 y1 = (y0 + 1U < sh) ? (y0 + 1U) : y0;
        const hz6_u16 *r0 = src + (hz6_usize)y0 * sstride;
        const hz6_u16 *r1 = src + (hz6_usize)y1 * sstride;
        hz6_u16 *dr = dst + (hz6_usize)y * dstride;
        hz6_u32 x = 0U;
#if HZ6_NEON
        for (; x + 8U <= dw && (x * 2U + 16U) <= sw; x += 8U) {
            uint16x8x2_t a = vuzpq_u16(hz6_ld1_u16(r0 + x * 2U), hz6_ld1_u16(r0 + x * 2U + 8U));
            uint16x8x2_t b = vuzpq_u16(hz6_ld1_u16(r1 + x * 2U), hz6_ld1_u16(r1 + x * 2U + 8U));
            uint32x4_t lo = vaddq_u32(vaddl_u16(vget_low_u16(a.val[0]), vget_low_u16(a.val[1])),
                                      vaddl_u16(vget_low_u16(b.val[0]), vget_low_u16(b.val[1])));
            uint32x4_t hi = vaddq_u32(vaddl_u16(vget_high_u16(a.val[0]), vget_high_u16(a.val[1])),
                                      vaddl_u16(vget_high_u16(b.val[0]), vget_high_u16(b.val[1])));
            uint16x8_t avg = vcombine_u16(vrshrn_n_u32(lo, 2), vrshrn_n_u32(hi, 2));
            hz6_st1_u16(dr + x, avg);
        }
#endif
        for (; x < dw; ++x) {
            hz6_u32 x0 = x * 2U;
            hz6_u32 x1 = (x0 + 1U < sw) ? (x0 + 1U) : x0;
            dr[x] = (hz6_u16)(((hz6_u32)r0[x0] + r0[x1] + r1[x0] + r1[x1] + 2U) >> 2);
        }
        for (hz6_u32 p = dw; p < dstride; ++p) dr[p] = dr[dw - 1U];
    }
}

HZ6_LINK void HZ6_NOINL hz6_box_blur_3pass_v6(
    hz6_u16 *grid, hz6_u16 *tmp_row,
    hz6_u32 w, hz6_u32 h, hz6_u32 stride, hz6_u32 rad)
{
    if (rad == 0U || w == 0U || h == 0U) return;
    hz6_u32 win = 2U * rad + 1U;
    hz6_u64 inv_q16 = (65536ULL + (win >> 1)) / win;

    for (int pass = 0; pass < 3; ++pass) {
        for (hz6_u32 y = 0U; y < h; ++y) {
            hz6_u16 *row = grid + (hz6_usize)y * stride;
            hz6_u32 acc = 0U;
            for (hz6_s32 dx = -(hz6_s32)rad; dx <= (hz6_s32)rad; ++dx) {
                hz6_s32 sx = dx < 0 ? 0 : (dx >= (hz6_s32)w ? (hz6_s32)w - 1 : dx);
                acc += row[sx];
            }
            tmp_row[0] = (hz6_u16)(((hz6_u64)acc * inv_q16 + 32768ULL) >> 16);
            for (hz6_u32 x = 1U; x < w; ++x) {
                hz6_s32 x_sub = (hz6_s32)x - 1 - (hz6_s32)rad;
                hz6_s32 x_add = (hz6_s32)x + (hz6_s32)rad;
                if (x_sub < 0) x_sub = 0;
                if (x_add >= (hz6_s32)w) x_add = (hz6_s32)w - 1;
                acc = acc + row[x_add] - row[x_sub];
                tmp_row[x] = (hz6_u16)(((hz6_u64)acc * inv_q16 + 32768ULL) >> 16);
            }
            for (hz6_u32 x = 0U; x < w; ++x) row[x] = tmp_row[x];
        }

        hz6_u32 x = 0U;
#if HZ6_NEON
        /* Process 8 columns in parallel while storing transposed into grid?
         * Keep temporary strip [h * 8] inside a single column-strip? Instead accumulate
         * 4 columns per iteration using u64 exact multiply-shift when h <= 480.
         */
        uint32x2_t vinv2 = vdup_n_u32((hz6_u32)inv_q16);
        for (; x + 4U <= w; x += 4U) {
            uint32x4_t acc4 = vdupq_n_u32(0U);
            hz6_u16 _Alignas(16) vout[480 * 4];
            if (h <= 480U) {
                for (hz6_s32 dy = -(hz6_s32)rad; dy <= (hz6_s32)rad; ++dy) {
                    hz6_s32 sy = dy < 0 ? 0 : (dy >= (hz6_s32)h ? (hz6_s32)h - 1 : dy);
                    uint16x4_t v0 = hz6_ld1_4h(grid + (hz6_usize)sy * stride + x);
                    acc4 = vaddq_u32(acc4, vmovl_u16(v0));
                }
                uint64x2_t p0 = vaddq_u64(vmull_u32(vget_low_u32(acc4), vinv2), vdupq_n_u64(32768ULL));
                uint64x2_t p1 = vaddq_u64(vmull_u32(vget_high_u32(acc4), vinv2), vdupq_n_u64(32768ULL));
                uint16x4_t r0 = vmovn_u32(vcombine_u32(vshrn_n_u64(p0, 16), vshrn_n_u64(p1, 16)));
                vst1_u16(vout, r0);
                for (hz6_u32 y = 1U; y < h; ++y) {
                    hz6_s32 y_sub = (hz6_s32)y - 1 - (hz6_s32)rad;
                    hz6_s32 y_add = (hz6_s32)y + (hz6_s32)rad;
                    if (y_sub < 0) y_sub = 0;
                    if (y_add >= (hz6_s32)h) y_add = (hz6_s32)h - 1;
                    uint16x4_t va = hz6_ld1_4h(grid + (hz6_usize)y_add * stride + x);
                    uint16x4_t vs = hz6_ld1_4h(grid + (hz6_usize)y_sub * stride + x);
                    acc4 = vsubq_u32(vaddq_u32(acc4, vmovl_u16(va)), vmovl_u16(vs));
                    p0 = vaddq_u64(vmull_u32(vget_low_u32(acc4), vinv2), vdupq_n_u64(32768ULL));
                    p1 = vaddq_u64(vmull_u32(vget_high_u32(acc4), vinv2), vdupq_n_u64(32768ULL));
                    vst1_u16(vout + (hz6_usize)y * 4U, vmovn_u32(vcombine_u32(vshrn_n_u64(p0, 16), vshrn_n_u64(p1, 16))));
                }
                for (hz6_u32 y = 0U; y < h; ++y) {
                    hz6_st1_4h(grid + (hz6_usize)y * stride + x, vld1_u16(vout + (hz6_usize)y * 4U));
                }
            } else {
                break;
            }
        }
#endif
        for (; x < w; ++x) {
            hz6_u32 acc = 0U;
            for (hz6_s32 dy = -(hz6_s32)rad; dy <= (hz6_s32)rad; ++dy) {
                hz6_s32 sy = dy < 0 ? 0 : (dy >= (hz6_s32)h ? (hz6_s32)h - 1 : dy);
                acc += grid[(hz6_usize)sy * stride + x];
            }
            tmp_row[0] = (hz6_u16)(((hz6_u64)acc * inv_q16 + 32768ULL) >> 16);
            for (hz6_u32 y = 1U; y < h; ++y) {
                hz6_s32 y_sub = (hz6_s32)y - 1 - (hz6_s32)rad;
                hz6_s32 y_add = (hz6_s32)y + (hz6_s32)rad;
                if (y_sub < 0) y_sub = 0;
                if (y_add >= (hz6_s32)h) y_add = (hz6_s32)h - 1;
                acc = acc + grid[(hz6_usize)y_add * stride + x] - grid[(hz6_usize)y_sub * stride + x];
                tmp_row[y] = (hz6_u16)(((hz6_u64)acc * inv_q16 + 32768ULL) >> 16);
            }
            for (hz6_u32 y = 0U; y < h; ++y) {
                grid[(hz6_usize)y * stride + x] = tmp_row[y];
            }
        }
    }
}

HZ6_LINK void HZ6_NOINL hz6_box_blur_u8_1pass_v6(
    hz6_u8 *grid, hz6_u16 *tmp_row,
    hz6_u32 w, hz6_u32 h, hz6_u32 stride, hz6_u32 rad)
{
    if (rad == 0U || w == 0U || h == 0U) return;
    hz6_u32 win = 2U * rad + 1U;
    hz6_u32 inv_q16 = (65536U + (win >> 1)) / win;
    for (hz6_u32 y = 0U; y < h; ++y) {
        hz6_u8 *row = grid + (hz6_usize)y * stride;
        hz6_u32 acc = 0U;
        for (hz6_s32 dx = -(hz6_s32)rad; dx <= (hz6_s32)rad; ++dx) {
            hz6_s32 sx = dx < 0 ? 0 : (dx >= (hz6_s32)w ? (hz6_s32)w - 1 : dx);
            acc += row[sx];
        }
        tmp_row[0] = (hz6_u16)((acc * inv_q16 + 32768U) >> 16);
        for (hz6_u32 x = 1U; x < w; ++x) {
            hz6_s32 x_sub = (hz6_s32)x - 1 - (hz6_s32)rad;
            hz6_s32 x_add = (hz6_s32)x + (hz6_s32)rad;
            if (x_sub < 0) x_sub = 0;
            if (x_add >= (hz6_s32)w) x_add = (hz6_s32)w - 1;
            acc = acc + row[x_add] - row[x_sub];
            tmp_row[x] = (hz6_u16)((acc * inv_q16 + 32768U) >> 16);
        }
        for (hz6_u32 x = 0U; x < w; ++x) row[x] = (hz6_u8)tmp_row[x];
    }
    for (hz6_u32 x = 0U; x < w; ++x) {
        hz6_u32 acc = 0U;
        for (hz6_s32 dy = -(hz6_s32)rad; dy <= (hz6_s32)rad; ++dy) {
            hz6_s32 sy = dy < 0 ? 0 : (dy >= (hz6_s32)h ? (hz6_s32)h - 1 : dy);
            acc += grid[(hz6_usize)sy * stride + x];
        }
        tmp_row[0] = (hz6_u16)((acc * inv_q16 + 32768U) >> 16);
        for (hz6_u32 y = 1U; y < h; ++y) {
            hz6_s32 y_sub = (hz6_s32)y - 1 - (hz6_s32)rad;
            hz6_s32 y_add = (hz6_s32)y + (hz6_s32)rad;
            if (y_sub < 0) y_sub = 0;
            if (y_add >= (hz6_s32)h) y_add = (hz6_s32)h - 1;
            acc = acc + grid[(hz6_usize)y_add * stride + x] - grid[(hz6_usize)y_sub * stride + x];
            tmp_row[y] = (hz6_u16)((acc * inv_q16 + 32768U) >> 16);
        }
        for (hz6_u32 y = 0U; y < h; ++y) {
            grid[(hz6_usize)y * stride + x] = (hz6_u8)tmp_row[y];
        }
    }
}

static inline hz6_u32 HZ6_FN hz6_bilerp_pt(
    const hz6_u16 *ra, const hz6_u16 *rb, hz6_u32 fy,
    hz6_u16 i0, hz6_u32 f0, hz6_u32 gmax)
{
    hz6_u16 i1 = ((hz6_u32)i0 + 1U < gmax) ? (hz6_u16)(i0 + 1U) : i0;
    hz6_u32 sa = ((256U - f0) * (hz6_u32)ra[i0] + f0 * (hz6_u32)ra[i1] + 128U) >> 8;
    hz6_u32 sb = ((256U - f0) * (hz6_u32)rb[i0] + f0 * (hz6_u32)rb[i1] + 128U) >> 8;
    return ((256U - fy) * sa + fy * sb + 128U) >> 8;
}

HZ6_LINK void HZ6_NOINL hz6_mix_4scale_tir_row_v6(
    hz6_u16 *row0,
    const hz6_u16 *r1a, const hz6_u16 *r1b, hz6_u32 fy1,
    const hz6_u16 *r2a, const hz6_u16 *r2b, hz6_u32 fy2,
    const hz6_u16 *r3a, const hz6_u16 *r3b, hz6_u32 fy3,
    const hz6_u16 *gx1, const hz6_u8 *fx1, hz6_u32 gw1,
    const hz6_u16 *gx2, const hz6_u8 *fx2, hz6_u32 gw2,
    const hz6_u16 *gx3, const hz6_u8 *fx3, hz6_u32 gw3,
    hz6_u32 gw, const hz6_u8 w_scales[4], hz6_u32 w_tir_q8, hz6_u32 kg_q12)
{
    hz6_u32 x = 0U;
    hz6_u32 w0 = w_scales[0], w1 = w_scales[1], w2 = w_scales[2], w3 = w_scales[3];
#if HZ6_NEON
    for (; x + 8U <= gw; x += 8U) {
        hz6_u16 _Alignas(16) s1a[8], s2a[8], s3a[8];
        for (hz6_u32 k = 0U; k < 8U; ++k) {
            hz6_u32 xx = x + k;
            s1a[k] = (hz6_u16)hz6_bilerp_pt(r1a, r1b, fy1, gx1[xx], fx1[xx], gw1);
            s2a[k] = (hz6_u16)hz6_bilerp_pt(r2a, r2b, fy2, gx2[xx], fx2[xx], gw2);
            s3a[k] = (hz6_u16)hz6_bilerp_pt(r3a, r3b, fy3, gx3[xx], fx3[xx], gw3);
        }
        uint16x8_t vs0 = hz6_ld1_u16(row0 + x);
        uint16x8_t vs1 = hz6_ld1_u16(s1a);
        uint32x4_t mlo = vaddq_u32(vmulq_n_u32(vmovl_u16(vget_low_u16(vs0)), w0),
                                   vmulq_n_u32(vmovl_u16(vget_low_u16(vs1)), w1));
        uint32x4_t mhi = vaddq_u32(vmulq_n_u32(vmovl_u16(vget_high_u16(vs0)), w0),
                                   vmulq_n_u32(vmovl_u16(vget_high_u16(vs1)), w1));
        uint16x8_t vs2 = hz6_ld1_u16(s2a);
        uint16x8_t vs3 = hz6_ld1_u16(s3a);
        mlo = vmlaq_n_u32(mlo, vmovl_u16(vget_low_u16(vs2)), w2);
        mhi = vmlaq_n_u32(mhi, vmovl_u16(vget_high_u16(vs2)), w2);
        mlo = vmlaq_n_u32(mlo, vmovl_u16(vget_low_u16(vs3)), w3);
        mhi = vmlaq_n_u32(mhi, vmovl_u16(vget_high_u16(vs3)), w3);

        uint32x4_t half8 = vdupq_n_u32(128U);
        mlo = vshrq_n_u32(vaddq_u32(mlo, half8), 8);
        mhi = vshrq_n_u32(vaddq_u32(mhi, half8), 8);

        uint16x8_t vtir = vqsubq_u16(vs1, vs0);
        uint32x4_t tlo = vshrq_n_u32(vaddq_u32(vmulq_n_u32(vmovl_u16(vget_low_u16(vtir)), w_tir_q8), half8), 8);
        uint32x4_t thi = vshrq_n_u32(vaddq_u32(vmulq_n_u32(vmovl_u16(vget_high_u16(vtir)), w_tir_q8), half8), 8);

        uint32x4_t half12 = vdupq_n_u32(2048U);
        uint32x4_t olo = vshrq_n_u32(vaddq_u32(vmulq_n_u32(vaddq_u32(mlo, tlo), kg_q12), half12), 12);
        uint32x4_t ohi = vshrq_n_u32(vaddq_u32(vmulq_n_u32(vaddq_u32(mhi, thi), kg_q12), half12), 12);

        uint16x8_t vout = vcombine_u16(vqmovn_u32(olo), vqmovn_u32(ohi));
        hz6_st1_u16(row0 + x, vout);
    }
#endif
    for (; x < gw; ++x) {
        hz6_u32 s0 = row0[x];
        hz6_u32 s1 = hz6_bilerp_pt(r1a, r1b, fy1, gx1[x], fx1[x], gw1);
        hz6_u32 s2 = hz6_bilerp_pt(r2a, r2b, fy2, gx2[x], fx2[x], gw2);
        hz6_u32 s3 = hz6_bilerp_pt(r3a, r3b, fy3, gx3[x], fx3[x], gw3);
        hz6_u32 mix = (w0 * s0 + w1 * s1 + w2 * s2 + w3 * s3 + 128U) >> 8;
        hz6_u32 tir = (s1 > s0) ? (((s1 - s0) * w_tir_q8 + 128U) >> 8) : 0U;
        hz6_u32 out = ((mix + tir) * kg_q12 + 2048U) >> 12;
        row0[x] = (hz6_u16)(out > 65535U ? 65535U : out);
    }
}

HZ6_LINK void HZ6_NOINL hz6_mix_2scale_g_row_v6(
    hz6_u16 *row1,
    const hz6_u16 *r2a, const hz6_u16 *r2b, hz6_u32 fy2,
    const hz6_u16 *gx2, const hz6_u8 *fx2, hz6_u32 gw2,
    hz6_u32 gw1, const hz6_u8 w_scales[2], hz6_u32 kg_q12)
{
    hz6_u32 w0 = w_scales[0], w1 = w_scales[1];
    for (hz6_u32 x = 0U; x < gw1; ++x) {
        hz6_u32 s2 = hz6_bilerp_pt(r2a, r2b, fy2, gx2[x], fx2[x], gw2);
        hz6_u32 mix = (w0 * (hz6_u32)row1[x] + w1 * s2 + 128U) >> 8;
        hz6_u32 out = (mix * kg_q12 + 2048U) >> 12;
        row1[x] = (hz6_u16)(out > 65535U ? 65535U : out);
    }
}

static inline void HZ6_FN hz6_comp_pair_scalar(
    hz6_u8 *y_row, hz6_u8 *c_row,
    hz6_u32 x, hz6_u32 sr0, hz6_u32 sg0, hz6_u32 sr1, hz6_u32 sg1,
    hz6_s8 *dcb_stash, hz6_s8 *dcr_stash,
    hz6_u32 y_idx, hz6_u32 chroma_mode, const Hz6CompCfg *cfg)
{
    if ((sr0 | sg0 | sr1 | sg1) == 0U) {
        if (chroma_mode == 1U) {
            dcb_stash[x >> 1] = 0;
            dcr_stash[x >> 1] = 0;
        } else if (chroma_mode == 2U) {
            hz6_s32 dcb = dcb_stash[x >> 1];
            hz6_s32 dcr = dcr_stash[x >> 1];
            if (dcb != 0 || dcr != 0) {
                c_row[x]      = hz6_clamp_u8((hz6_s32)c_row[x] + (dcb >> 1));
                c_row[x + 1U] = hz6_clamp_u8((hz6_s32)c_row[x + 1U] + (dcr >> 1));
            }
        }
        return;
    }

    hz6_s32 cbin = (hz6_s32)c_row[x] - 128;
    hz6_s32 crin = (hz6_s32)c_row[x + 1U] - 128;
    hz6_s32 dr = (359 * crin + 128) >> 8;
    hz6_s32 dg = -((88 * cbin + 183 * crin + 128) >> 8);
    hz6_s32 db = (454 * cbin + 128) >> 8;

    hz6_s32 dcb_acc = 0, dcr_acc = 0;
    hz6_u32 sr_p[2] = { sr0, sr1 };
    hz6_u32 sg_p[2] = { sg0, sg1 };

    for (hz6_u32 k = 0U; k < 2U; ++k) {
        hz6_u32 px = x + k;
        hz6_s32 Y0 = (hz6_s32)y_row[px];
        hz6_u8 R = hz6_clamp_u8(Y0 + dr);
        hz6_u8 G = hz6_clamp_u8(Y0 + dg);
        hz6_u8 B = hz6_clamp_u8(Y0 + db);

        /* Scale grid_r back up (exact >>6 rounding eliminates <<2 4-ADU step cliffs) */
        hz6_u32 add_r = (sr_p[k] * cfg->comp_gain_q8 + 32U) >> 6;
        hz6_u32 add_g = (sg_p[k] * cfg->comp_gain_q8 + 128U) >> 8;
        if (add_r == 0U && add_g == 0U) continue;

        /* Flat-field & smooth-gradient self-scatter cancellation (matching Stage 1 warm_q8!) */
        hz6_u32 lr = g_v6_srgb_to_lin_q16[R];
        hz6_u32 lg = g_v6_srgb_to_lin_q16[G];
        hz6_u32 lb = g_v6_srgb_to_lin_q16[B];
        hz6_u32 warm_q8 = 256U;
        if (lr * 4U < lb * 3U) {
            if (lb > 0U) {
                hz6_u32 t = (lr * 256U) / lb;
                warm_q8 = (t * t + 128U) >> 8;
            } else {
                warm_q8 = 0U;
            }
        }
        hz6_u32 amb_r = 0U, amb_g = 0U;
        if (warm_q8 > 0U) {
            hz6_u32 l_red_drv = (232U * lr + 24U * lg + 128U) >> 8;
            hz6_u32 l_grn_drv = (54U * lr + 202U * lg + 128U) >> 8;
            hz6_u32 sup_px = 0U;
            hz6_u32 fr_px = hz6_eval_driver(l_red_drv, cfg->s1.knee_lo_r, cfg->s1.slope_cont_r,
                                            cfg->s1.knee_hi_r, cfg->s1.inv_span_hi_r, cfg->s1.bquad_hi_r,
                                            cfg->s1.knee_sup_r, cfg->s1.sup_boost_r, &sup_px);
            hz6_u32 fg_px = hz6_eval_driver(l_grn_drv, cfg->s1.knee_lo_g, cfg->s1.slope_cont_g,
                                            cfg->s1.knee_hi_g, cfg->s1.inv_span_hi_g, cfg->s1.bquad_hi_g,
                                            65535U, 0U, (hz6_u32 *)0);
            if (warm_q8 < 256U) {
                fr_px  = (fr_px  * warm_q8 + 128U) >> 8;
                sup_px = (sup_px * warm_q8 + 128U) >> 8;
                fg_px  = (fg_px  * warm_q8 + 128U) >> 8;
            }
            /* Note: flat interior has Source Limiter ~28/256 on sup_px */
            hz6_u32 flat_tot_r = ((fr_px + ((sup_px * 28U + 128U) >> 8)) >> 4);
            amb_r = (((hz6_u64)flat_tot_r * cfg->k_r_q12 + 2048ULL) >> 12);
            amb_r = (amb_r * cfg->comp_gain_q8 + 32U) >> 6;
            hz6_u32 flat_tot_g = fg_px >> 4;
            amb_g = (((hz6_u64)flat_tot_g * cfg->k_g_q12 + 2048ULL) >> 12);
            amb_g = (amb_g * cfg->comp_gain_q8 + 128U) >> 8;
        }

        hz6_u32 amb_r_thr = amb_r + (amb_r >> 2);
        hz6_u32 amb_g_thr = amb_g + (amb_g >> 2);
        hz6_u32 ex_r = (add_r > amb_r_thr) ? (add_r - amb_r_thr) : 0U;
        hz6_u32 ex_g = (add_g > amb_g_thr) ? (add_g - amb_g_thr) : 0U;
        if (ex_r == 0U && ex_g == 0U) continue;

        /* Spectral exposure-domain superposition H' = H + dH */
        hz6_u32 hr = g_v6_srgb_to_exp_q16[R];
        hz6_u32 hg = g_v6_srgb_to_exp_q16[G];
        hz6_u32 hb = g_v6_srgb_to_exp_q16[B];

        hz6_u32 dh_r = ex_r >> 1;
        hz6_u32 spill = (dh_r > cfg->spill_thr) ? (((dh_r - cfg->spill_thr) * cfg->spill_q8 + 128U) >> 8) : 0U;
        hz6_u32 dh_g = ((ex_g * cfg->g_ratio_q8 + 128U) >> 8) + ((dh_r * cfg->rg_bleed_q8 + 128U) >> 8) + spill;

        hz6_u32 hr_out = hr + dh_r;
        hz6_u32 hg_out = hg + dh_g;

        /* C-infinity smooth, zero-slope-at-zero, purely multiplicative DIR inhibition:
         * - Zero hard dh_r/add_r step cutoffs (smooth rational contrast & quadratic onset).
         * - Dark-noise-floor-regularized lb/lg gate (immune to 1-ADU dark-sky shot noise).
         * - Purely multiplicative on hb/hg so dark pixels never suffer additive black-crushing cliffs.
         * - Saturated cobalt/pure-blue signs (lb >= 2.5*lg_reg or B-R >= 88) keep zero blue drop. */
        hz6_u32 sub_b = 0U, sub_g = 0U;
        hz6_u8 max_rg = (R > G) ? R : G;
        if (dh_r > 0U && max_rg < 248U) {
            hz6_u32 contrast_w = (hz6_u32)(((hz6_u64)ex_r * 256ULL) /
                                           ((hz6_u64)ex_r + ((hz6_u64)amb_r << 1) + 128ULL));
            hz6_u32 core_w = (max_rg <= 216U) ? 256U : (((248U - (hz6_u32)max_rg) * 256U) >> 5);
            hz6_u32 veil_w = 256U;
            if (lb > lg) {
                hz6_u32 lg_reg = lg + 1536U;
                hz6_u32 lg_lo = lg_reg + ((lg_reg * 3U) >> 2); /* 1.75 * lg_reg */
                hz6_u32 lg_hi = (lg_reg << 1) + (lg_reg >> 1); /* 2.50 * lg_reg */
                if (lb >= lg_hi) {
                    veil_w = 0U;
                } else if (lb > lg_lo) {
                    hz6_u32 span = lg_hi - lg_lo;
                    veil_w = (((lg_hi - lb) * 256U + (span >> 1)) / span);
                }
            }
            if (B > R) {
                hz6_u32 sb = (hz6_u32)(B - R);
                if (sb >= 92U) veil_w = 0U;
                else if (sb > 60U) veil_w = (veil_w * (92U - sb) * 8U + 128U) >> 8;
            }
            hz6_u32 gate_q8 = (((veil_w * contrast_w + 128U) >> 8) * core_w + 128U) >> 8;
            if (gate_q8 > 0U) {
                hz6_u64 dh2 = ((hz6_u64)dh_r * (hz6_u64)dh_r) >> 10;
                hz6_u32 frac_b_q8 = (hz6_u32)((dh2 * (hz6_u64)cfg->dir_b_q8) / (dh2 + 1200ULL));
                frac_b_q8 = (frac_b_q8 * gate_q8 + 128U) >> 8;
                if (frac_b_q8 > 204U) frac_b_q8 = 204U;
                sub_b = (hz6_u32)(((hz6_u64)hb * (hz6_u64)frac_b_q8 + 128ULL) >> 8);

                hz6_u32 frac_g_q8 = (hz6_u32)((dh2 * (hz6_u64)cfg->dir_g_q8) / (dh2 + 1800ULL));
                frac_g_q8 = (frac_g_q8 * gate_q8 + 128U) >> 8;
                if (frac_g_q8 > 96U) frac_g_q8 = 96U;
                sub_g = (hz6_u32)(((hz6_u64)hg * (hz6_u64)frac_g_q8 + 128ULL) >> 8);
            }
        }
        hg_out = (hg_out > sub_g) ? (hg_out - sub_g) : 0U;
        hz6_u32 hb_out = (hb > sub_b) ? (hb - sub_b) : 0U;

        hz6_s32 bv = (hz6_s32)g_v6_bayer4[y_idx & 3U][px & 3U];
        hz6_u8 R_new = (R >= 255U || hr_out == hr) ? R : hz6_srgb_u8_dither(hz6_exp_to_lin_q16(hr_out), bv, cfg->dither_en);
        hz6_u8 G_new = (hg_out == hg) ? G : hz6_srgb_u8_dither(hz6_exp_to_lin_q16(hg_out), bv, cfg->dither_en);
        hz6_u8 B_new = (hb_out == hb) ? B : hz6_srgb_u8_dither(hz6_exp_to_lin_q16(hb_out), bv, cfg->dither_en);
        if (hr_out >= hr && R_new < R) R_new = R;
        if (hg_out >= hg && G_new < G) G_new = G;
        if (hb_out <= hb && B_new > B) B_new = B;

        hz6_s32 dY  = ((77 * (hz6_s32)R_new + 150 * (hz6_s32)G_new + 29 * (hz6_s32)B_new + 128) >> 8)
                    - ((77 * (hz6_s32)R     + 150 * (hz6_s32)G     + 29 * (hz6_s32)B     + 128) >> 8);
        hz6_s32 cb_n = ((-43 * (hz6_s32)R_new - 85 * (hz6_s32)G_new + 128 * (hz6_s32)B_new + 128) >> 8)
                     - ((-43 * (hz6_s32)R     - 85 * (hz6_s32)G     + 128 * (hz6_s32)B     + 128) >> 8);
        hz6_s32 cr_n = ((128 * (hz6_s32)R_new - 107 * (hz6_s32)G_new - 21 * (hz6_s32)B_new + 128) >> 8)
                     - ((128 * (hz6_s32)R     - 107 * (hz6_s32)G     - 21 * (hz6_s32)B     + 128) >> 8);

        y_row[px] = hz6_clamp_u8(Y0 + dY);
        dcb_acc += cb_n;
        dcr_acc += cr_n;
    }

    hz6_s32 dcb = (dcb_acc >= 0) ? ((dcb_acc + 1) >> 1) : -(((-dcb_acc) + 1) >> 1);
    hz6_s32 dcr = (dcr_acc >= 0) ? ((dcr_acc + 1) >> 1) : -(((-dcr_acc) + 1) >> 1);
    if (chroma_mode == 0U) {
        if (dcb != 0 || dcr != 0) {
            c_row[x]      = hz6_clamp_u8((hz6_s32)c_row[x] + dcb);
            c_row[x + 1U] = hz6_clamp_u8((hz6_s32)c_row[x + 1U] + dcr);
        }
    } else if (chroma_mode == 1U) {
        dcb_stash[x >> 1] = hz6_clamp_s8(dcb);
        dcr_stash[x >> 1] = hz6_clamp_s8(dcr);
    } else {
        hz6_s32 avg_cb = ((hz6_s32)dcb_stash[x >> 1] + dcb) >> 1;
        hz6_s32 avg_cr = ((hz6_s32)dcr_stash[x >> 1] + dcr) >> 1;
        if (avg_cb != 0 || avg_cr != 0) {
            c_row[x]      = hz6_clamp_u8((hz6_s32)c_row[x] + avg_cb);
            c_row[x + 1U] = hz6_clamp_u8((hz6_s32)c_row[x + 1U] + avg_cr);
        }
    }
}

HZ6_LINK void HZ6_NOINL hz6_composite_row_v6(
    hz6_u8 *y_row, hz6_u8 *c_row,
    const hz6_u16 *vr_q15, const hz6_u16 *vg_q15,
    const hz6_u16 *gx_r, const hz6_u8 *fx_r,
    const hz6_u16 *gx_g, const hz6_u8 *fx_g,
    hz6_u16 *tile_sr, hz6_u16 *tile_sg,
    hz6_s8 *dcb_stash, hz6_s8 *dcr_stash,
    hz6_u32 width, hz6_u32 y_idx,
    hz6_u32 chroma_mode, const Hz6CompCfg *cfg)
{
    for (hz6_u32 t0 = 0U; t0 < width; t0 += 512U) {
        hz6_u32 tn = (width - t0 < 512U) ? (width - t0) : 512U;
        for (hz6_u32 k = 0U; k < tn; ++k) {
            hz6_u32 x = t0 + k;
            hz6_u16 ir = gx_r[x];
            hz6_u32 fr = fx_r[x];
            tile_sr[k] = (hz6_u16)(((256U - fr) * (hz6_u32)vr_q15[ir] + fr * (hz6_u32)vr_q15[ir + 1U] + 128U) >> 8);
            hz6_u16 ig = gx_g[x];
            hz6_u32 fg = fx_g[x];
            tile_sg[k] = (hz6_u16)(((256U - fg) * (hz6_u32)vg_q15[ig] + fg * (hz6_u32)vg_q15[ig + 1U] + 128U) >> 8);
        }

        hz6_u32 k = 0U;
#if HZ6_NEON
        for (; k + 8U <= tn; k += 8U) {
            uint16x8_t vsr = hz6_ld1_u16(tile_sr + k);
            uint16x8_t vsg = hz6_ld1_u16(tile_sg + k);
            if (vmaxvq_u16(vorrq_u16(vsr, vsg)) == 0U) {
                if (chroma_mode == 1U) {
                    hz6_u32 half = (t0 + k) >> 1;
                    dcb_stash[half] = 0; dcb_stash[half + 1U] = 0; dcb_stash[half + 2U] = 0; dcb_stash[half + 3U] = 0;
                    dcr_stash[half] = 0; dcr_stash[half + 1U] = 0; dcr_stash[half + 2U] = 0; dcr_stash[half + 3U] = 0;
                } else if (chroma_mode == 2U) {
                    for (hz6_u32 p = 0U; p < 8U; p += 2U) {
                        hz6_u32 px = t0 + k + p;
                        hz6_s32 dcb = dcb_stash[px >> 1];
                        hz6_s32 dcr = dcr_stash[px >> 1];
                        if (dcb != 0 || dcr != 0) {
                            c_row[px]      = hz6_clamp_u8((hz6_s32)c_row[px] + (dcb >> 1));
                            c_row[px + 1U] = hz6_clamp_u8((hz6_s32)c_row[px + 1U] + (dcr >> 1));
                        }
                    }
                }
                continue;
            }
            for (hz6_u32 p = 0U; p < 8U; p += 2U) {
                hz6_comp_pair_scalar(y_row, c_row, t0 + k + p,
                                     tile_sr[k + p], tile_sg[k + p],
                                     tile_sr[k + p + 1U], tile_sg[k + p + 1U],
                                     dcb_stash, dcr_stash, y_idx, chroma_mode, cfg);
            }
        }
#endif
        for (; k < tn; k += 2U) {
            hz6_comp_pair_scalar(y_row, c_row, t0 + k,
                                 tile_sr[k], tile_sg[k],
                                 tile_sr[k + 1U], tile_sg[k + 1U],
                                 dcb_stash, dcr_stash, y_idx, chroma_mode, cfg);
        }
    }
}

#endif /* HZ6_KERNELS_IMPL || HZ6_STANDALONE */

#ifdef __cplusplus
}
#endif

#endif /* Z8_HALATION_V6_KERNELS_H */
