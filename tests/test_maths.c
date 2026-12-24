/*****************************************************************************
 *
 * \file test_maths.c
 *
 * \brief Unit Tests for the simplerandom integer maths functions
 *
 ****************************************************************************/


/*****************************************************************************
 * Includes
 ****************************************************************************/

#include "maths.h"

#include "unity.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>


/*****************************************************************************
 * Defines
 ****************************************************************************/

#ifndef dimof
#define dimof(X)    (sizeof(X)/sizeof((X)[0]))
#endif


/*****************************************************************************
 * Typedefs
 ****************************************************************************/

typedef struct
{
    uint32_t    a;
    uint32_t    b;
    uint32_t    mod;
    uint32_t    result;
} MulMod32Case_t;

typedef struct
{
    uint32_t    base;
    uintmax_t   n;
    uint32_t    mod;
    uint32_t    result;
} PowMod32Case_t;

typedef struct
{
    uint32_t    r;
    uintmax_t   n;
    uint32_t    result;
} GeomSeries32Case_t;

#ifdef UINT64_C

typedef struct
{
    uint64_t    a;
    uint64_t    b;
    uint64_t    mod;
    uint64_t    result;
} MulMod64Case_t;

typedef struct
{
    uint64_t    base;
    uintmax_t   n;
    uint64_t    mod;
    uint64_t    result;
} PowMod64Case_t;

#endif /* defined(UINT64_C) */


/*****************************************************************************
 * Tables
 ****************************************************************************/

static const MulMod32Case_t mul_mod_32_cases[] =
{
    { 129u,                     35u,                        251u,                       248u },
    { 12785u,                   35067u,                     36969u,                     8532u },
    { 0xFFFEu,                  0xFFFEu,                    0xFFFFu,                    1u },
    { 1u,                       1u,                         UINT32_C(0x9068FFFF),       1u },
    { 2u,                       UINT32_C(0x40000000),       UINT32_C(0x9068FFFF),       UINT32_C(0x80000000) },
    { 4u,                       UINT32_C(0x40000000),       UINT32_C(0x9068FFFF),       UINT32_C(0x6F970001) },
    { UINT32_C(123456789),      UINT32_C(3111222333),       UINT32_C(0x9068FFFF),       UINT32_C(1473911797) },
    { UINT32_C(0xFFFFFFFE),     UINT32_C(0xFFFFFFFE),       UINT32_C(0xFFFFFFFF),       1u },
};

static const PowMod32Case_t pow_mod_32_cases[] =
{
    { 87u,                      12345u,                     251u,                       188u },
    { 252u,                     255u,                       255u,                       198u },
    { 10235u,                   12345u,                     63644u,                     45795u },
    { UINT32_C(648518821),      12345u,                     UINT32_C(3288555137),       UINT32_C(2953876344) },
    { UINT32_C(0xFFFFFFFC),     UINT32_C(0xFFFFFFFF),       UINT32_C(0xFFFFFFFF),       UINT32_C(0x71C71C71) },
};

static const GeomSeries32Case_t geom_series_32_cases[] =
{
    { 21345u,                   12345u,                             UINT32_C(2573576889) },
    { UINT32_C(0xFFFFFFFD),     12345u,                             UINT32_C(0xB7068D89) },
    { UINT32_C(0xFFFFFFFD),     UINTMAX_C(123456789),               UINT32_C(0xBA21CFAD) },
    { 69069u,                   UINTMAX_C(1000000000000000000),     UINT32_C(629932032) },
};

#ifdef UINT64_C

static const MulMod64Case_t mul_mod_64_cases[] =
{
    { 129u,                             35u,                                251u,                               248u },
    { 12785u,                           35067u,                             36969u,                             8532u },
    { UINT64_C(0xFFFFFFFE),             UINT64_C(0xFFFFFFFE),               UINT64_C(0xFFFFFFFF),               1u },
    { 1u,                               1u,                                 UINT64_C(0x29A65EACFFFFFFFF),       1u },
    { UINT64_C(12345678901234567890),   UINT64_C(10888777666555444333),     UINT64_C(0x29A65EACFFFFFFFF),       UINT64_C(1426802886101663366) },
    { UINT64_C(0xFFFFFFFFFFFFFFFE),     UINT64_C(0xFFFFFFFFFFFFFFFE),       UINT64_C(0xFFFFFFFFFFFFFFFF),       1u },
};

static const PowMod64Case_t pow_mod_64_cases[] =
{
    { 87u,                              12345u,                             251u,                               188u },
    { 252u,                             255u,                               255u,                               198u },
    { 10235u,                           12345u,                             63644u,                             45795u },
    { UINT64_C(648518821),              12345u,                             UINT64_C(3288555137),               UINT64_C(2953876344) },
    { UINT64_C(0xFFFFFFFFFFFFFFFC),     UINTMAX_C(0xFFFFFFFFFFFFFFFF),      UINT64_C(0xFFFFFFFFFFFFFFFF),       UINT64_C(0x7C4A71C0F57CAAB0) },
};

#endif /* defined(UINT64_C) */

/* Base values for comparing against simple iterative calculations */
static const uint32_t iterative_bases_32[] =
{
    0u, 1u, 2u, 3u, 69069u, UINT32_C(0x12345678), UINT32_C(0xFFFFFFFD), UINT32_C(0xFFFFFFFF),
};


/*****************************************************************************
 * Test cases
 ****************************************************************************/

static void test_mul_mod_uint32(void)
{
    size_t      i;
    char        msg[40];

    for (i = 0; i < dimof(mul_mod_32_cases); i++)
    {
        const MulMod32Case_t * p_case = &mul_mod_32_cases[i];

        snprintf(msg, sizeof(msg), "case %zu", i);
        TEST_ASSERT_EQUAL_UINT32_MESSAGE(p_case->result, mul_mod_uint32(p_case->a, p_case->b, p_case->mod), msg);
        /* Multiplication is commutative */
        TEST_ASSERT_EQUAL_UINT32_MESSAGE(p_case->result, mul_mod_uint32(p_case->b, p_case->a, p_case->mod), msg);
    }
}

static void test_pow_uint32(void)
{
    uint32_t    expected;
    uint32_t    n;
    size_t      i;
    char        msg[60];

    TEST_ASSERT_EQUAL_HEX32(UINT32_C(0x55555555), pow_uint32(UINT32_C(0xFFFFFFFD), UINT32_C(0xFFFFFFFF)));

    /* Compare against simple iterative multiplication */
    for (i = 0; i < dimof(iterative_bases_32); i++)
    {
        const uint32_t base = iterative_bases_32[i];

        expected = 1u;
        for (n = 0; n < 1000u; n++)
        {
            snprintf(msg, sizeof(msg), "base %" PRIu32 ", n %" PRIu32, base, n);
            TEST_ASSERT_EQUAL_UINT32_MESSAGE(expected, pow_uint32(base, n), msg);
            expected *= base;
        }
    }
}

static void test_pow_mod_uint32(void)
{
    size_t      i;
    char        msg[40];

    for (i = 0; i < dimof(pow_mod_32_cases); i++)
    {
        const PowMod32Case_t * p_case = &pow_mod_32_cases[i];

        snprintf(msg, sizeof(msg), "case %zu", i);
        TEST_ASSERT_EQUAL_UINT32_MESSAGE(p_case->result, pow_mod_uint32(p_case->base, p_case->n, p_case->mod), msg);
    }
}

static void test_geom_series_uint32(void)
{
    uint32_t    expected;
    uint32_t    term;
    uint32_t    n;
    size_t      i;
    char        msg[60];

    for (i = 0; i < dimof(geom_series_32_cases); i++)
    {
        const GeomSeries32Case_t * p_case = &geom_series_32_cases[i];

        snprintf(msg, sizeof(msg), "case %zu", i);
        TEST_ASSERT_EQUAL_UINT32_MESSAGE(p_case->result, geom_series_uint32(p_case->r, p_case->n), msg);
    }

    /* Compare against simple iterative summation: 1 + r + r^2 + ... + r^(n-1) */
    for (i = 0; i < dimof(iterative_bases_32); i++)
    {
        const uint32_t r = iterative_bases_32[i];

        expected = 0;
        term = 1u;
        for (n = 0; n < 1000u; n++)
        {
            snprintf(msg, sizeof(msg), "r %" PRIu32 ", n %" PRIu32, r, n);
            TEST_ASSERT_EQUAL_UINT32_MESSAGE(expected, geom_series_uint32(r, n), msg);
            expected += term;
            term *= r;
        }
    }
}

#ifdef UINT64_C

static void test_mul_mod_uint64(void)
{
    size_t      i;
    char        msg[40];

    for (i = 0; i < dimof(mul_mod_64_cases); i++)
    {
        const MulMod64Case_t * p_case = &mul_mod_64_cases[i];

        snprintf(msg, sizeof(msg), "case %zu", i);
        TEST_ASSERT_EQUAL_UINT64_MESSAGE(p_case->result, mul_mod_uint64(p_case->a, p_case->b, p_case->mod), msg);
        /* Multiplication is commutative */
        TEST_ASSERT_EQUAL_UINT64_MESSAGE(p_case->result, mul_mod_uint64(p_case->b, p_case->a, p_case->mod), msg);
    }

    /* Results must match the 32-bit implementation for 32-bit values */
    for (i = 0; i < dimof(mul_mod_32_cases); i++)
    {
        const MulMod32Case_t * p_case = &mul_mod_32_cases[i];

        snprintf(msg, sizeof(msg), "32-bit case %zu", i);
        TEST_ASSERT_EQUAL_UINT64_MESSAGE(p_case->result, mul_mod_uint64(p_case->a, p_case->b, p_case->mod), msg);
    }
}

static void test_pow_uint64(void)
{
    static const uint64_t bases[] =
    {
        0u, 1u, 2u, 3u, UINT64_C(0x123456789ABCDEF), UINT64_C(0xFFFFFFFFFFFFFFFD), UINT64_C(0xFFFFFFFFFFFFFFFF),
    };
    uint64_t    expected;
    uint32_t    n;
    size_t      i;
    char        msg[60];

    TEST_ASSERT_EQUAL_HEX64(UINT64_C(0x5555555555555555),
                            pow_uint64(UINT64_C(0xFFFFFFFFFFFFFFFD), UINTMAX_C(0xFFFFFFFFFFFFFFFF)));

    /* Compare against simple iterative multiplication */
    for (i = 0; i < dimof(bases); i++)
    {
        expected = 1u;
        for (n = 0; n < 1000u; n++)
        {
            snprintf(msg, sizeof(msg), "base index %zu, n %" PRIu32, i, n);
            TEST_ASSERT_EQUAL_UINT64_MESSAGE(expected, pow_uint64(bases[i], n), msg);
            expected *= bases[i];
        }
    }
}

static void test_pow_mod_uint64(void)
{
    size_t      i;
    char        msg[40];

    for (i = 0; i < dimof(pow_mod_64_cases); i++)
    {
        const PowMod64Case_t * p_case = &pow_mod_64_cases[i];

        snprintf(msg, sizeof(msg), "case %zu", i);
        TEST_ASSERT_EQUAL_UINT64_MESSAGE(p_case->result, pow_mod_uint64(p_case->base, p_case->n, p_case->mod), msg);
    }
}

#endif /* defined(UINT64_C) */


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

    RUN_TEST(test_mul_mod_uint32);
    RUN_TEST(test_pow_uint32);
    RUN_TEST(test_pow_mod_uint32);
    RUN_TEST(test_geom_series_uint32);
#ifdef UINT64_C
    RUN_TEST(test_mul_mod_uint64);
    RUN_TEST(test_pow_uint64);
    RUN_TEST(test_pow_mod_uint64);
#endif

    return UNITY_END();
}
