/*****************************************************************************
 *
 * \file test_simplerandom.c
 *
 * \brief Unit Tests for the simplerandom generators
 *
 * Each generator is tested for:
 *     - Known output after 1,000,000 iterations.
 *     - discard() of 1,000,000 giving the same state as 1,000,000 calls to
 *       next().
 *     - discard() of small values matching repeated calls to next().
 *     - discard() of large values being additive.
 *     - seed_array() being equivalent to the explicit seed function.
 *     - seed_array() with mix_extras being equivalent to seed then mix.
 *     - Known output after 1,000,000 calls to mix().
 *
 ****************************************************************************/


/*****************************************************************************
 * Includes
 ****************************************************************************/

#include "simplerandom.h"

#include "unity.h"

#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>


/*****************************************************************************
 * Defines
 ****************************************************************************/

#ifndef dimof
#define dimof(X)    (sizeof(X)/sizeof((X)[0]))
#endif

#define MAX_SEEDS                   4u
#define MAX_MILLION_CASES           2u

#define MILLION                     UINT32_C(1000000)

/* Number of small discard values to check against repeated next() */
#define NUM_SMALL_DISCARD_TESTS     2000u


/*****************************************************************************
 * Typedefs
 ****************************************************************************/

/* Storage large enough for the state of any generator. */
typedef union
{
    SimpleRandomCong_t      cong;
    SimpleRandomSHR3_t      shr3;
    SimpleRandomMWC1_t      mwc1;
    SimpleRandomMWC2_t      mwc2;
    SimpleRandomKISS_t      kiss;
#ifdef UINT64_C
    SimpleRandomMWC64_t     mwc64;
    SimpleRandomKISS2_t     kiss2;
#endif
    SimpleRandomLFSR113_t   lfsr113;
    SimpleRandomLFSR88_t    lfsr88;
} RngState_t;

typedef struct
{
    uint32_t        seeds[MAX_SEEDS];
    uint32_t        result;
} MillionCase_t;

/* Generic interface to one generator, plus its expected test results. */
typedef struct
{
    size_t          state_size;
    size_t          num_seeds;

    /* Seed using the generator's explicit seed function, taking seeds from an array. */
    void            (*seed)(RngState_t * p_state, const uint32_t * p_seeds);
    size_t          (*get_num_seeds)(const RngState_t * p_state);
    size_t          (*seed_array)(RngState_t * p_state, const uint32_t * p_seeds, size_t num_seeds, bool mix_extras);
    void            (*mix)(RngState_t * p_state, const uint32_t * p_data, size_t num_data);
    uint32_t        (*next)(RngState_t * p_state);
    void            (*discard)(RngState_t * p_state, uintmax_t n);

    /* Expected output after 1,000,000 calls to next(), for given seeds. */
    MillionCase_t   million_cases[MAX_MILLION_CASES];
    size_t          num_million_cases;

    /* Seeds for comparing seed_array() to the explicit seed function. */
    uint32_t        seed_array_seeds[MAX_SEEDS];

    /* Expected output after seeding with zeros then mixing in 0..999999. */
    uint32_t        mix_million_result;
} RngInfo_t;


/*****************************************************************************
 * Generator wrappers
 ****************************************************************************/

#define RNG_WRAPPERS(NAME) \
    static size_t NAME##_get_num_seeds(const RngState_t * p_state) \
    { \
        return simplerandom_##NAME##_num_seeds(&p_state->NAME); \
    } \
    static size_t NAME##_seed_array(RngState_t * p_state, const uint32_t * p_seeds, size_t num_seeds, bool mix_extras) \
    { \
        return simplerandom_##NAME##_seed_array(&p_state->NAME, p_seeds, num_seeds, mix_extras); \
    } \
    static void NAME##_mix(RngState_t * p_state, const uint32_t * p_data, size_t num_data) \
    { \
        simplerandom_##NAME##_mix(&p_state->NAME, p_data, num_data); \
    } \
    static uint32_t NAME##_next(RngState_t * p_state) \
    { \
        return simplerandom_##NAME##_next(&p_state->NAME); \
    } \
    static void NAME##_discard(RngState_t * p_state, uintmax_t n) \
    { \
        simplerandom_##NAME##_discard(&p_state->NAME, n); \
    }

#define RNG_INFO_FUNCTIONS(NAME) \
    .state_size     = sizeof(((RngState_t *)0)->NAME), \
    .seed           = NAME##_seed, \
    .get_num_seeds  = NAME##_get_num_seeds, \
    .seed_array     = NAME##_seed_array, \
    .mix            = NAME##_mix, \
    .next           = NAME##_next, \
    .discard        = NAME##_discard

/* Cong */
static void cong_seed(RngState_t * p_state, const uint32_t * p_seeds)
{
    simplerandom_cong_seed(&p_state->cong, p_seeds[0]);
}
RNG_WRAPPERS(cong)
static const RngInfo_t cong_info =
{
    RNG_INFO_FUNCTIONS(cong),
    .num_seeds          = 1,
    .million_cases      = { { { UINT32_C(2051391225) }, UINT32_C(2416584377) } },
    .num_million_cases  = 1,
    .seed_array_seeds   = { UINT32_C(2051391225) },
    .mix_million_result = UINT32_C(2377132217),
};

/* SHR3 */
static void shr3_seed(RngState_t * p_state, const uint32_t * p_seeds)
{
    simplerandom_shr3_seed(&p_state->shr3, p_seeds[0]);
}
RNG_WRAPPERS(shr3)
static const RngInfo_t shr3_info =
{
    RNG_INFO_FUNCTIONS(shr3),
    .num_seeds          = 1,
    .million_cases      = { { { UINT32_C(3360276411) }, UINT32_C(1153302609) } },
    .num_million_cases  = 1,
    .seed_array_seeds   = { UINT32_C(3360276411) },
    .mix_million_result = UINT32_C(2497398786),
};

/* MWC1 */
static void mwc1_seed(RngState_t * p_state, const uint32_t * p_seeds)
{
    simplerandom_mwc1_seed(&p_state->mwc1, p_seeds[0], p_seeds[1]);
}
RNG_WRAPPERS(mwc1)
static const RngInfo_t mwc1_info =
{
    RNG_INFO_FUNCTIONS(mwc1),
    .num_seeds          = 2,
    .million_cases      = { { { UINT32_C(2374144069), UINT32_C(1046675282) }, UINT32_C(904977562) } },
    .num_million_cases  = 1,
    .seed_array_seeds   = { UINT32_C(2374144069), UINT32_C(1046675282) },
    .mix_million_result = UINT32_C(850045851),
};

/* MWC2 */
static void mwc2_seed(RngState_t * p_state, const uint32_t * p_seeds)
{
    simplerandom_mwc2_seed(&p_state->mwc2, p_seeds[0], p_seeds[1]);
}
RNG_WRAPPERS(mwc2)
static const RngInfo_t mwc2_info =
{
    RNG_INFO_FUNCTIONS(mwc2),
    .num_seeds          = 2,
    .million_cases      =
    {
        { { 0, 0 }, UINT32_C(767834450) },
        { { UINT32_C(12345), UINT32_C(65437) }, UINT32_C(55050263) },
    },
    .num_million_cases  = 2,
    .seed_array_seeds   = { UINT32_C(1661913791), UINT32_C(1937402980) },
    .mix_million_result = UINT32_C(2513067739),
};

/* KISS */
static void kiss_seed(RngState_t * p_state, const uint32_t * p_seeds)
{
    simplerandom_kiss_seed(&p_state->kiss, p_seeds[0], p_seeds[1], p_seeds[2], p_seeds[3]);
}
RNG_WRAPPERS(kiss)
static const RngInfo_t kiss_info =
{
    RNG_INFO_FUNCTIONS(kiss),
    .num_seeds          = 4,
    .million_cases      =
    {
        { { UINT32_C(2247183469), UINT32_C(99545079), UINT32_C(3269400377), UINT32_C(3950144837) }, UINT32_C(2100752872) },
    },
    .num_million_cases  = 1,
    .seed_array_seeds   = { UINT32_C(2247183469), UINT32_C(99545079), UINT32_C(3269400377), UINT32_C(3950144837) },
    .mix_million_result = UINT32_C(3522308965),
};

#ifdef UINT64_C

/* MWC64 */
static void mwc64_seed(RngState_t * p_state, const uint32_t * p_seeds)
{
    simplerandom_mwc64_seed(&p_state->mwc64, p_seeds[0], p_seeds[1]);
}
RNG_WRAPPERS(mwc64)
static const RngInfo_t mwc64_info =
{
    RNG_INFO_FUNCTIONS(mwc64),
    .num_seeds          = 2,
    .million_cases      =
    {
        { { 0, 0 }, UINT32_C(2191957470) },
        { { UINT32_C(7654321), UINT32_C(521288629) }, UINT32_C(3377343606) },
    },
    .num_million_cases  = 2,
    .seed_array_seeds   = { UINT32_C(2144782570), UINT32_C(2495795596) },
    .mix_million_result = UINT32_C(3125681944),
};

/* KISS2 */
static void kiss2_seed(RngState_t * p_state, const uint32_t * p_seeds)
{
    simplerandom_kiss2_seed(&p_state->kiss2, p_seeds[0], p_seeds[1], p_seeds[2], p_seeds[3]);
}
RNG_WRAPPERS(kiss2)
static const RngInfo_t kiss2_info =
{
    RNG_INFO_FUNCTIONS(kiss2),
    .num_seeds          = 4,
    .million_cases      =
    {
        { { 0, 0, 0, 0 }, UINT32_C(4044786495) },
        { { UINT32_C(7654321), UINT32_C(521288629), UINT32_C(123456789), UINT32_C(362436000) }, UINT32_C(1010846401) },
    },
    .num_million_cases  = 2,
    .seed_array_seeds   = { UINT32_C(3291055097), UINT32_C(2366213450), UINT32_C(1454267445), UINT32_C(2119750303) },
    .mix_million_result = UINT32_C(73179452),
};

#endif /* defined(UINT64_C) */

/* LFSR113 */
static void lfsr113_seed(RngState_t * p_state, const uint32_t * p_seeds)
{
    simplerandom_lfsr113_seed(&p_state->lfsr113, p_seeds[0], p_seeds[1], p_seeds[2], p_seeds[3]);
}
RNG_WRAPPERS(lfsr113)
static const RngInfo_t lfsr113_info =
{
    RNG_INFO_FUNCTIONS(lfsr113),
    .num_seeds          = 4,
    .million_cases      = { { { 0, 0, 0, 0 }, UINT32_C(300959510) } },
    .num_million_cases  = 1,
    .seed_array_seeds   = { UINT32_C(1978567657), UINT32_C(1566108429), UINT32_C(3559516695), UINT32_C(1376077178) },
    .mix_million_result = UINT32_C(1565144389),
};

/* LFSR88 */
static void lfsr88_seed(RngState_t * p_state, const uint32_t * p_seeds)
{
    simplerandom_lfsr88_seed(&p_state->lfsr88, p_seeds[0], p_seeds[1], p_seeds[2]);
}
RNG_WRAPPERS(lfsr88)
static const RngInfo_t lfsr88_info =
{
    RNG_INFO_FUNCTIONS(lfsr88),
    .num_seeds          = 3,
    .million_cases      = { { { 0, 0, 0 }, UINT32_C(3774296834) } },
    .num_million_cases  = 1,
    .seed_array_seeds   = { UINT32_C(3004756978), UINT32_C(2083959123), UINT32_C(3430364291) },
    .mix_million_result = UINT32_C(284026550),
};


/*****************************************************************************
 * Generic test functions
 ****************************************************************************/

static void assert_state_equal(const RngInfo_t * p_info, const RngState_t * p_expected, const RngState_t * p_actual, const char * p_msg)
{
    TEST_ASSERT_EQUAL_HEX32_ARRAY_MESSAGE((const uint32_t *)p_expected, (const uint32_t *)p_actual,
                                          p_info->state_size / sizeof(uint32_t), p_msg);
}

static void check_num_seeds(const RngInfo_t * p_info)
{
    RngState_t  state;

    memset(&state, 0, sizeof(state));
    p_info->seed(&state, p_info->seed_array_seeds);
    TEST_ASSERT_EQUAL_size_t(p_info->num_seeds, p_info->get_num_seeds(&state));
}

static void check_million(const RngInfo_t * p_info)
{
    RngState_t  state;
    uint32_t    k = 0;
    uint32_t    i;
    size_t      case_idx;

    for (case_idx = 0; case_idx < p_info->num_million_cases; case_idx++)
    {
        const MillionCase_t * p_case = &p_info->million_cases[case_idx];

        memset(&state, 0, sizeof(state));
        p_info->seed(&state, p_case->seeds);
        for (i = 0; i < MILLION; i++)
        {
            k = p_info->next(&state);
        }
        TEST_ASSERT_EQUAL_UINT32(p_case->result, k);
    }
}

static void check_discard_million(const RngInfo_t * p_info)
{
    RngState_t  next_state;
    RngState_t  discard_state;
    uint32_t    i;
    size_t      case_idx;

    for (case_idx = 0; case_idx < p_info->num_million_cases; case_idx++)
    {
        const MillionCase_t * p_case = &p_info->million_cases[case_idx];

        memset(&next_state, 0, sizeof(next_state));
        p_info->seed(&next_state, p_case->seeds);
        for (i = 0; i < MILLION; i++)
        {
            (void)p_info->next(&next_state);
        }

        memset(&discard_state, 0, sizeof(discard_state));
        p_info->seed(&discard_state, p_case->seeds);
        p_info->discard(&discard_state, MILLION);

        assert_state_equal(p_info, &next_state, &discard_state, "discard(1000000)");
        TEST_ASSERT_EQUAL_UINT32(p_info->next(&next_state), p_info->next(&discard_state));
    }
}

static void check_discard_small(const RngInfo_t * p_info)
{
    RngState_t  next_state;
    RngState_t  discard_state;
    uint32_t    result_next;
    uint32_t    result_discard;
    uint32_t    n;
    char        msg[40];

    memset(&next_state, 0, sizeof(next_state));
    p_info->seed(&next_state, p_info->million_cases[0].seeds);
    for (n = 0; n < NUM_SMALL_DISCARD_TESTS; n++)
    {
        /* next_state has had next() called n times. */
        memset(&discard_state, 0, sizeof(discard_state));
        p_info->seed(&discard_state, p_info->million_cases[0].seeds);
        p_info->discard(&discard_state, n);

        snprintf(msg, sizeof(msg), "discard(%" PRIu32 ")", n);
        assert_state_equal(p_info, &next_state, &discard_state, msg);

        result_next = p_info->next(&next_state);
        result_discard = p_info->next(&discard_state);
        TEST_ASSERT_EQUAL_UINT32_MESSAGE(result_next, result_discard, msg);
    }
}

static void check_discard_large(const RngInfo_t * p_info)
{
    static const uintmax_t discard_values[] =
    {
        UINTMAX_C(1000000007),
        UINTMAX_C(0xFFFFFFFF),
        UINTMAX_C(0x100000000),
        UINTMAX_C(1000000000000000000),
        UINTMAX_C(0x7FFFFFFFFFFFFFFF),
    };
    RngState_t  split_state;
    RngState_t  whole_state;
    size_t      i;
    size_t      j;
    char        msg[80];

    /* discard(a) followed by discard(b) must equal discard(a + b). */
    for (i = 0; i < dimof(discard_values); i++)
    {
        for (j = 0; j < dimof(discard_values); j++)
        {
            const uintmax_t a = discard_values[i];
            const uintmax_t b = discard_values[j];

            memset(&split_state, 0, sizeof(split_state));
            p_info->seed(&split_state, p_info->seed_array_seeds);
            p_info->discard(&split_state, a);
            p_info->discard(&split_state, b);

            memset(&whole_state, 0, sizeof(whole_state));
            p_info->seed(&whole_state, p_info->seed_array_seeds);
            p_info->discard(&whole_state, a + b);

            snprintf(msg, sizeof(msg), "discard(%ju) + discard(%ju)", a, b);
            assert_state_equal(p_info, &whole_state, &split_state, msg);
        }
    }
}

static void check_seed_array(const RngInfo_t * p_info)
{
    RngState_t  seed_state;
    RngState_t  array_state;
    size_t      num_used;

    memset(&seed_state, 0, sizeof(seed_state));
    p_info->seed(&seed_state, p_info->seed_array_seeds);

    memset(&array_state, 0, sizeof(array_state));
    num_used = p_info->seed_array(&array_state, p_info->seed_array_seeds, p_info->num_seeds, false);

    TEST_ASSERT_EQUAL_size_t(p_info->num_seeds, num_used);
    assert_state_equal(p_info, &seed_state, &array_state, "seed_array()");
    TEST_ASSERT_EQUAL_UINT32(p_info->next(&seed_state), p_info->next(&array_state));
}

static void check_seed_array_extras(const RngInfo_t * p_info)
{
    static const uint32_t extras[] = { UINT32_C(0x12345678), UINT32_C(0x9ABCDEF0), UINT32_C(0xDEADBEEF) };
    uint32_t    seeds[MAX_SEEDS + dimof(extras)];
    RngState_t  expected_state;
    RngState_t  array_state;
    size_t      num_used;

    memcpy(seeds, p_info->seed_array_seeds, p_info->num_seeds * sizeof(seeds[0]));
    memcpy(seeds + p_info->num_seeds, extras, sizeof(extras));

    /* Without mix_extras, only the generator's own seeds are used. */
    memset(&array_state, 0, sizeof(array_state));
    num_used = p_info->seed_array(&array_state, seeds, p_info->num_seeds + dimof(extras), false);
    TEST_ASSERT_EQUAL_size_t(p_info->num_seeds, num_used);

    memset(&expected_state, 0, sizeof(expected_state));
    p_info->seed(&expected_state, p_info->seed_array_seeds);
    assert_state_equal(p_info, &expected_state, &array_state, "seed_array(mix_extras=false)");

    /* With mix_extras, the extra seeds are mixed in. */
    memset(&array_state, 0, sizeof(array_state));
    num_used = p_info->seed_array(&array_state, seeds, p_info->num_seeds + dimof(extras), true);
    TEST_ASSERT_EQUAL_size_t(p_info->num_seeds + dimof(extras), num_used);

    p_info->mix(&expected_state, extras, dimof(extras));
    assert_state_equal(p_info, &expected_state, &array_state, "seed_array(mix_extras=true)");
}

static void check_mix_million(const RngInfo_t * p_info)
{
    static const uint32_t zero_seeds[32] = { 0 };
    RngState_t  state;
    uint32_t    i;

    memset(&state, 0, sizeof(state));
    (void)p_info->seed_array(&state, zero_seeds, dimof(zero_seeds), false);
    for (i = 0; i < MILLION; i++)
    {
        p_info->mix(&state, &i, 1);
    }
    TEST_ASSERT_EQUAL_UINT32(p_info->mix_million_result, p_info->next(&state));
}


/*****************************************************************************
 * Test cases
 ****************************************************************************/

#define GENERATOR_TESTS(NAME) \
    static void test_##NAME##_num_seeds(void)           { check_num_seeds(&NAME##_info); } \
    static void test_##NAME##_million(void)             { check_million(&NAME##_info); } \
    static void test_##NAME##_discard_million(void)     { check_discard_million(&NAME##_info); } \
    static void test_##NAME##_discard_small(void)       { check_discard_small(&NAME##_info); } \
    static void test_##NAME##_discard_large(void)       { check_discard_large(&NAME##_info); } \
    static void test_##NAME##_seed_array(void)          { check_seed_array(&NAME##_info); } \
    static void test_##NAME##_seed_array_extras(void)   { check_seed_array_extras(&NAME##_info); } \
    static void test_##NAME##_mix_million(void)         { check_mix_million(&NAME##_info); }

#define RUN_GENERATOR_TESTS(NAME) \
    do { \
        RUN_TEST(test_##NAME##_num_seeds); \
        RUN_TEST(test_##NAME##_million); \
        RUN_TEST(test_##NAME##_discard_million); \
        RUN_TEST(test_##NAME##_discard_small); \
        RUN_TEST(test_##NAME##_discard_large); \
        RUN_TEST(test_##NAME##_seed_array); \
        RUN_TEST(test_##NAME##_seed_array_extras); \
        RUN_TEST(test_##NAME##_mix_million); \
    } while (0)

GENERATOR_TESTS(cong)
GENERATOR_TESTS(shr3)
GENERATOR_TESTS(mwc1)
GENERATOR_TESTS(mwc2)
GENERATOR_TESTS(kiss)
#ifdef UINT64_C
GENERATOR_TESTS(mwc64)
GENERATOR_TESTS(kiss2)
#endif
GENERATOR_TESTS(lfsr113)
GENERATOR_TESTS(lfsr88)

/* SHR3 never outputs 0, even when seeded with 0. */
static void test_shr3_zero_seed(void)
{
    SimpleRandomSHR3_t  shr3;
    uint32_t            i;

    simplerandom_shr3_seed(&shr3, 0);
    for (i = 0; i < 10000u; i++)
    {
        TEST_ASSERT_NOT_EQUAL_UINT32(0, simplerandom_shr3_next(&shr3));
    }
}


/**
 * \brief Common set up code for each unit test
 */
void setUp(void)
{
}

/**
 * \brief Common take-down code for the end of each unit test
 */
void tearDown(void)
{
}

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    UNITY_BEGIN();

    RUN_GENERATOR_TESTS(cong);
    RUN_GENERATOR_TESTS(shr3);
    RUN_TEST(test_shr3_zero_seed);
    RUN_GENERATOR_TESTS(mwc1);
    RUN_GENERATOR_TESTS(mwc2);
    RUN_GENERATOR_TESTS(kiss);
#ifdef UINT64_C
    RUN_GENERATOR_TESTS(mwc64);
    RUN_GENERATOR_TESTS(kiss2);
#endif
    RUN_GENERATOR_TESTS(lfsr113);
    RUN_GENERATOR_TESTS(lfsr88);

    return UNITY_END();
}
