/*****************************************************************************
 *
 * \file test_bitcolumnmatrix.c
 *
 * \brief Unit Tests for BitColumnMatrix32_t
 *
 ****************************************************************************/


/*****************************************************************************
 * Includes
 ****************************************************************************/

#include "bitcolumnmatrix.h"

#include "unity.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>


/*****************************************************************************
 * Defines
 ****************************************************************************/

#ifndef dimof
#define dimof(X)    (sizeof(X)/sizeof((X)[0]))
#endif

#define TEST_ASSERT_EQUAL_MATRIX(EXPECTED, ACTUAL) \
    TEST_ASSERT_EQUAL_HEX32_ARRAY((EXPECTED)->matrix, (ACTUAL)->matrix, 32u)

#define TEST_ASSERT_EQUAL_MATRIX_MESSAGE(EXPECTED, ACTUAL, MSG) \
    TEST_ASSERT_EQUAL_HEX32_ARRAY_MESSAGE((EXPECTED)->matrix, (ACTUAL)->matrix, 32u, MSG)


/*****************************************************************************
 * Typedefs
 ****************************************************************************/

/* Parameters of one component of an LFSR113 or LFSR88 generator, which
 * has the 'next' operation:
 *     b = ((z << shift_1) ^ z) >> shift_2;
 *     z = ((z & mask) << shift_3) ^ b;
 * where mask clears the low 'mask_start' bits.
 */
typedef struct
{
    const char *                p_name;
    uint_fast8_t                shift_1;
    uint_fast8_t                shift_2;
    uint_fast8_t                mask_start;
    uint_fast8_t                shift_3;
    BitColumnMatrix32_t         matrix;
} LfsrComponent_t;


/*****************************************************************************
 * Tables
 ****************************************************************************/

/* Values to multiply with matrices, in addition to all single-bit values. */
static const uint32_t test_vectors[] =
{
    0u, 1u, UINT32_C(0x80000000), UINT32_C(0xFFFFFFFF), UINT32_C(0xA5F01248),
    UINT32_C(0x12345678), UINT32_C(0xDEADBEEF), UINT32_C(0x55555555), UINT32_C(0xAAAAAAAA),
};

/* SHR3 'next' operation as a matrix. Same as in simplerandom-discard.c. */
static const BitColumnMatrix32_t shr3_matrix =
{
    {
        0x00042021, 0x00084042, 0x00108084, 0x00210108, 0x00420231, 0x00840462, 0x010808C4, 0x02101188,
        0x04202310, 0x08404620, 0x10808C40, 0x21011880, 0x42023100, 0x84046200, 0x0808C400, 0x10118800,
        0x20231000, 0x40462021, 0x808C4042, 0x01080084, 0x02100108, 0x04200210, 0x08400420, 0x10800840,
        0x21001080, 0x42002100, 0x84004200, 0x08008400, 0x10010800, 0x20021000, 0x40042000, 0x80084000,
    },
};

/* SHR3 'next' matrix raised to the power 1,000,000,000. */
static const BitColumnMatrix32_t shr3_matrix_pow_billion =
{
    {
        0x363ED7AC, 0xF891F4FD, 0xD1F74339, 0xA7DAB3E4, 0x77AE86B9, 0x0489CBC8, 0xC5DF9FF8, 0x878F08E3,
        0x4F8A70E5, 0x5DBE9A6A, 0xFECF0847, 0x77EB376E, 0xE2C97CF1, 0x878C7D68, 0xB949B585, 0x4E643902,
        0xAA197C6D, 0xE42F09A2, 0xC09479E5, 0x83CF163A, 0x1383F309, 0x872692BB, 0xB4CF5CB0, 0x8476A25F,
        0x95B3EC9E, 0x2A6D6AF0, 0x567C560B, 0xFAFE8FA3, 0x61D228A8, 0x1CDED1C2, 0x833D6334, 0xF99D2B11,
    },
};

/* LFSR113 and LFSR88 component 'next' operations as matrices. Same as in
 * simplerandom-discard.c.
 */
static const LfsrComponent_t lfsr_components[] =
{
    {
        "LFSR113 z1", 6, 13, 1, 18,
        { {
            0x00000000, 0x00080000, 0x00100000, 0x00200000, 0x00400000, 0x00800000, 0x01000000, 0x02000001,
            0x04000002, 0x08000004, 0x10000008, 0x20000010, 0x40000020, 0x80000041, 0x00000082, 0x00000104,
            0x00000208, 0x00000410, 0x00000820, 0x00001040, 0x00002080, 0x00004100, 0x00008200, 0x00010400,
            0x00020800, 0x00041000, 0x00002000, 0x00004000, 0x00008000, 0x00010000, 0x00020000, 0x00040000,
        } },
    },
    {
        "LFSR113 z2", 2, 27, 3, 2,
        { {
            0x00000000, 0x00000000, 0x00000000, 0x00000020, 0x00000040, 0x00000080, 0x00000100, 0x00000200,
            0x00000400, 0x00000800, 0x00001000, 0x00002000, 0x00004000, 0x00008000, 0x00010000, 0x00020000,
            0x00040000, 0x00080000, 0x00100000, 0x00200000, 0x00400000, 0x00800000, 0x01000000, 0x02000000,
            0x04000000, 0x08000001, 0x10000002, 0x20000005, 0x4000000A, 0x80000014, 0x00000008, 0x00000010,
        } },
    },
    {
        "LFSR113 z3", 13, 21, 4, 7,
        { {
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000800, 0x00001000, 0x00002000, 0x00004000,
            0x00008001, 0x00010002, 0x00020004, 0x00040008, 0x00080010, 0x00100020, 0x00200040, 0x00400080,
            0x00800100, 0x01000200, 0x02000400, 0x04000000, 0x08000000, 0x10000001, 0x20000002, 0x40000004,
            0x80000008, 0x00000010, 0x00000020, 0x00000040, 0x00000080, 0x00000100, 0x00000200, 0x00000400,
        } },
    },
    {
        "LFSR113 z4", 3, 12, 7, 13,
        { {
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00100000,
            0x00200000, 0x00400001, 0x00800002, 0x01000004, 0x02000009, 0x04000012, 0x08000024, 0x10000048,
            0x20000090, 0x40000120, 0x80000240, 0x00000480, 0x00000900, 0x00001200, 0x00002400, 0x00004800,
            0x00009000, 0x00012000, 0x00024000, 0x00048000, 0x00090000, 0x00020000, 0x00040000, 0x00080000,
        } },
    },
    {
        "LFSR88 z1", 13, 19, 1, 12,
        { {
            0x00000000, 0x00002000, 0x00004000, 0x00008000, 0x00010000, 0x00020000, 0x00040001, 0x00080002,
            0x00100004, 0x00200008, 0x00400010, 0x00800020, 0x01000040, 0x02000080, 0x04000100, 0x08000200,
            0x10000400, 0x20000800, 0x40001000, 0x80000001, 0x00000002, 0x00000004, 0x00000008, 0x00000010,
            0x00000020, 0x00000040, 0x00000080, 0x00000100, 0x00000200, 0x00000400, 0x00000800, 0x00001000,
        } },
    },
    {
        "LFSR88 z2", 2, 25, 3, 4,
        { {
            0x00000000, 0x00000000, 0x00000000, 0x00000080, 0x00000100, 0x00000200, 0x00000400, 0x00000800,
            0x00001000, 0x00002000, 0x00004000, 0x00008000, 0x00010000, 0x00020000, 0x00040000, 0x00080000,
            0x00100000, 0x00200000, 0x00400000, 0x00800000, 0x01000000, 0x02000000, 0x04000000, 0x08000001,
            0x10000002, 0x20000005, 0x4000000A, 0x80000014, 0x00000028, 0x00000050, 0x00000020, 0x00000040,
        } },
    },
    {
        "LFSR88 z3", 3, 11, 4, 17,
        { {
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00200000, 0x00400000, 0x00800000, 0x01000000,
            0x02000001, 0x04000002, 0x08000004, 0x10000009, 0x20000012, 0x40000024, 0x80000048, 0x00000090,
            0x00000120, 0x00000240, 0x00000480, 0x00000900, 0x00001200, 0x00002400, 0x00004800, 0x00009000,
            0x00012000, 0x00024000, 0x00048000, 0x00090000, 0x00120000, 0x00040000, 0x00080000, 0x00100000,
        } },
    },
};


/*****************************************************************************
 * Helper functions
 ****************************************************************************/

static void matrix_zero(BitColumnMatrix32_t * p_matrix)
{
    memset(p_matrix, 0, sizeof(*p_matrix));
}

/* p_result = unity + shift(shift_value) */
static void matrix_unity_plus_shift(BitColumnMatrix32_t * p_result, int_fast8_t shift_value)
{
    BitColumnMatrix32_t temp;

    bitcolumnmatrix32_unity(p_result);
    bitcolumnmatrix32_shift(&temp, shift_value);
    bitcolumnmatrix32_iadd(p_result, &temp);
}

/* Assert that multiplying by the matrix is equivalent to the given function,
 * for all test vectors and all single-bit values.
 */
static void assert_matrix_function(const BitColumnMatrix32_t * p_matrix, uint32_t (*p_func)(uint32_t x, const void * p_context),
                                   const void * p_context, const char * p_name)
{
    uint32_t    x;
    size_t      i;
    char        msg[80];

    for (i = 0; i < dimof(test_vectors) + 32u; i++)
    {
        x = (i < dimof(test_vectors)) ? test_vectors[i] : (UINT32_C(1) << (i - dimof(test_vectors)));
        snprintf(msg, sizeof(msg), "%s, x = 0x%08" PRIX32, p_name, x);
        TEST_ASSERT_EQUAL_HEX32_MESSAGE(p_func(x, p_context), bitcolumnmatrix32_mul_uint32(p_matrix, x), msg);
    }
}

static uint32_t shr3_next(uint32_t x)
{
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return x;
}

static uint32_t shr3_next_func(uint32_t x, const void * p_context)
{
    (void)p_context;
    return shr3_next(x);
}

static uint32_t lfsr_component_next_func(uint32_t z, const void * p_context)
{
    const LfsrComponent_t * p_component = p_context;
    uint32_t    b;
    uint32_t    mask;

    mask = UINT32_C(0xFFFFFFFF) << p_component->mask_start;
    b = ((z << p_component->shift_1) ^ z) >> p_component->shift_2;
    return ((z & mask) << p_component->shift_3) ^ b;
}


/*****************************************************************************
 * Test cases
 ****************************************************************************/

static uint32_t zero_func(uint32_t x, const void * p_context)
{
    (void)x;
    (void)p_context;
    return 0;
}

static void test_zero(void)
{
    BitColumnMatrix32_t zero;

    matrix_zero(&zero);
    assert_matrix_function(&zero, zero_func, NULL, "zero");
}

static uint32_t identity_func(uint32_t x, const void * p_context)
{
    (void)p_context;
    return x;
}

static void test_unity(void)
{
    BitColumnMatrix32_t unity;

    bitcolumnmatrix32_unity(&unity);
    assert_matrix_function(&unity, identity_func, NULL, "unity");
}

static uint32_t shift_func(uint32_t x, const void * p_context)
{
    const int shift_value = *(const int *)p_context;

    if (shift_value >= 0)
        return x << shift_value;
    else
        return x >> -shift_value;
}

static void test_shift(void)
{
    BitColumnMatrix32_t shift;
    BitColumnMatrix32_t unity;
    int                 shift_value;
    char                msg[40];

    for (shift_value = -31; shift_value <= 31; shift_value++)
    {
        snprintf(msg, sizeof(msg), "shift(%d)", shift_value);
        bitcolumnmatrix32_shift(&shift, (int_fast8_t)shift_value);
        assert_matrix_function(&shift, shift_func, &shift_value, msg);
    }

    /* shift(0) is unity */
    bitcolumnmatrix32_shift(&shift, 0);
    bitcolumnmatrix32_unity(&unity);
    TEST_ASSERT_EQUAL_MATRIX(&unity, &shift);
}

static void test_mask(void)
{
    BitColumnMatrix32_t mask_matrix;
    uint32_t            expected_mask;
    unsigned            start;
    unsigned            end;
    unsigned            bit;
    size_t              i;
    char                msg[60];

    for (start = 0; start <= 32u; start++)
    {
        for (end = 0; end <= 32u; end++)
        {
            expected_mask = 0;
            for (bit = 0; bit < 32u; bit++)
            {
                if ((start <= end) ? (start <= bit && bit < end) : (start <= bit || bit < end))
                    expected_mask |= UINT32_C(1) << bit;
            }

            bitcolumnmatrix32_mask(&mask_matrix, (uint_fast8_t)start, (uint_fast8_t)end);
            for (i = 0; i < dimof(test_vectors); i++)
            {
                snprintf(msg, sizeof(msg), "mask(%u, %u), x = 0x%08" PRIX32, start, end, test_vectors[i]);
                TEST_ASSERT_EQUAL_HEX32_MESSAGE(test_vectors[i] & expected_mask,
                                                bitcolumnmatrix32_mul_uint32(&mask_matrix, test_vectors[i]), msg);
            }
        }
    }

    /* Examples from bitcolumnmatrix32_mask() documentation */
    bitcolumnmatrix32_mask(&mask_matrix, 8, 16);
    TEST_ASSERT_EQUAL_HEX32(UINT32_C(0xAAAAAAAA) & UINT32_C(0x0000FF00),
                            bitcolumnmatrix32_mul_uint32(&mask_matrix, UINT32_C(0xAAAAAAAA)));
    bitcolumnmatrix32_mask(&mask_matrix, 16, 8);
    TEST_ASSERT_EQUAL_HEX32(UINT32_C(0xAAAAAAAA) & UINT32_C(0xFFFF00FF),
                            bitcolumnmatrix32_mul_uint32(&mask_matrix, UINT32_C(0xAAAAAAAA)));
}

static void test_iadd(void)
{
    BitColumnMatrix32_t sum;
    BitColumnMatrix32_t unity;
    BitColumnMatrix32_t zero;
    size_t              i;

    /* unity + unity == zero, since addition is modulo 2 */
    bitcolumnmatrix32_unity(&sum);
    bitcolumnmatrix32_unity(&unity);
    bitcolumnmatrix32_iadd(&sum, &unity);
    matrix_zero(&zero);
    TEST_ASSERT_EQUAL_MATRIX(&zero, &sum);

    /* (a + b) * x == (a * x) ^ (b * x) */
    for (i = 0; i < dimof(test_vectors); i++)
    {
        memcpy(&sum, &shr3_matrix, sizeof(sum));
        bitcolumnmatrix32_iadd(&sum, &lfsr_components[0].matrix);
        TEST_ASSERT_EQUAL_HEX32(bitcolumnmatrix32_mul_uint32(&shr3_matrix, test_vectors[i]) ^
                                    bitcolumnmatrix32_mul_uint32(&lfsr_components[0].matrix, test_vectors[i]),
                                bitcolumnmatrix32_mul_uint32(&sum, test_vectors[i]));
    }
}

static void test_imul(void)
{
    BitColumnMatrix32_t product;
    BitColumnMatrix32_t other;
    BitColumnMatrix32_t expected;
    size_t              i;

    /* shift(13) * shift(5) == shift(18) */
    bitcolumnmatrix32_shift(&product, 13);
    bitcolumnmatrix32_shift(&other, 5);
    bitcolumnmatrix32_imul(&product, &other);
    bitcolumnmatrix32_shift(&expected, 18);
    TEST_ASSERT_EQUAL_MATRIX(&expected, &product);

    /* shift(-13) * shift(13) == mask(0, 19): (x << 13) >> 13 keeps the low 19 bits. */
    bitcolumnmatrix32_shift(&product, -13);
    bitcolumnmatrix32_shift(&other, 13);
    bitcolumnmatrix32_imul(&product, &other);
    bitcolumnmatrix32_mask(&expected, 0, 19);
    TEST_ASSERT_EQUAL_MATRIX(&expected, &product);

    /* unity * m == m * unity == m */
    bitcolumnmatrix32_unity(&product);
    bitcolumnmatrix32_imul(&product, &shr3_matrix);
    TEST_ASSERT_EQUAL_MATRIX(&shr3_matrix, &product);
    memcpy(&product, &shr3_matrix, sizeof(product));
    bitcolumnmatrix32_unity(&other);
    bitcolumnmatrix32_imul(&product, &other);
    TEST_ASSERT_EQUAL_MATRIX(&shr3_matrix, &product);

    /* (a * b) * x == a * (b * x) */
    bitcolumnmatrix32_shift(&product, 13);
    bitcolumnmatrix32_imul(&product, &shr3_matrix);
    for (i = 0; i < dimof(test_vectors); i++)
    {
        TEST_ASSERT_EQUAL_HEX32(bitcolumnmatrix32_mul_uint32(&shr3_matrix, test_vectors[i]) << 13,
                                bitcolumnmatrix32_mul_uint32(&product, test_vectors[i]));
    }
    bitcolumnmatrix32_shift(&product, -13);
    bitcolumnmatrix32_imul(&product, &shr3_matrix);
    for (i = 0; i < dimof(test_vectors); i++)
    {
        TEST_ASSERT_EQUAL_HEX32(bitcolumnmatrix32_mul_uint32(&shr3_matrix, test_vectors[i]) >> 13,
                                bitcolumnmatrix32_mul_uint32(&product, test_vectors[i]));
    }
}

static void test_shr3_matrix(void)
{
    BitColumnMatrix32_t shr3_a;
    BitColumnMatrix32_t shr3_b;
    BitColumnMatrix32_t shr3_c;
    BitColumnMatrix32_t built_shr3_matrix;

    /* Matrix multiplication matches the SHR3 'next' operation */
    assert_matrix_function(&shr3_matrix, shr3_next_func, NULL, "shr3");

    /* Build the matrix from its component operations */
    matrix_unity_plus_shift(&shr3_a, 13);
    matrix_unity_plus_shift(&shr3_b, -17);
    matrix_unity_plus_shift(&shr3_c, 5);
    bitcolumnmatrix32_unity(&built_shr3_matrix);
    bitcolumnmatrix32_imul(&built_shr3_matrix, &shr3_c);
    bitcolumnmatrix32_imul(&built_shr3_matrix, &shr3_b);
    bitcolumnmatrix32_imul(&built_shr3_matrix, &shr3_a);
    TEST_ASSERT_EQUAL_MATRIX(&shr3_matrix, &built_shr3_matrix);
}

static void test_lfsr_matrices(void)
{
    BitColumnMatrix32_t temp_matrix;
    BitColumnMatrix32_t matrix_a;
    BitColumnMatrix32_t matrix_b;
    BitColumnMatrix32_t matrix_c;
    BitColumnMatrix32_t matrix_d;
    BitColumnMatrix32_t built_matrix;
    size_t              i;

    for (i = 0; i < dimof(lfsr_components); i++)
    {
        const LfsrComponent_t * p_component = &lfsr_components[i];

        /* Matrix multiplication matches the LFSR component 'next' operation */
        assert_matrix_function(&p_component->matrix, lfsr_component_next_func, p_component, p_component->p_name);

        /* Build the matrix from its component operations:
         *     (shift(shift_3) * mask(mask_start, 32)) + (shift(-shift_2) * (unity + shift(shift_1)))
         */
        matrix_unity_plus_shift(&matrix_a, (int_fast8_t)p_component->shift_1);
        bitcolumnmatrix32_shift(&matrix_b, -(int_fast8_t)p_component->shift_2);
        bitcolumnmatrix32_mask(&matrix_c, p_component->mask_start, 32);
        bitcolumnmatrix32_shift(&matrix_d, (int_fast8_t)p_component->shift_3);

        bitcolumnmatrix32_unity(&built_matrix);
        bitcolumnmatrix32_imul(&built_matrix, &matrix_d);
        bitcolumnmatrix32_imul(&built_matrix, &matrix_c);

        bitcolumnmatrix32_unity(&temp_matrix);
        bitcolumnmatrix32_imul(&temp_matrix, &matrix_b);
        bitcolumnmatrix32_imul(&temp_matrix, &matrix_a);

        bitcolumnmatrix32_iadd(&built_matrix, &temp_matrix);

        TEST_ASSERT_EQUAL_MATRIX_MESSAGE(&p_component->matrix, &built_matrix, p_component->p_name);
    }
}

static void test_pow(void)
{
    BitColumnMatrix32_t result;
    BitColumnMatrix32_t unity;
    uint32_t            x;
    uint32_t            n;
    char                msg[40];

    /* m^0 == unity */
    bitcolumnmatrix32_pow(&result, &shr3_matrix, 0);
    bitcolumnmatrix32_unity(&unity);
    TEST_ASSERT_EQUAL_MATRIX(&unity, &result);

    /* m^1 == m */
    bitcolumnmatrix32_pow(&result, &shr3_matrix, 1);
    TEST_ASSERT_EQUAL_MATRIX(&shr3_matrix, &result);

    /* m^n * x matches n iterations of SHR3 */
    x = UINT32_C(3360276411);
    for (n = 0; n < 1000u; n++)
    {
        bitcolumnmatrix32_pow(&result, &shr3_matrix, n);
        snprintf(msg, sizeof(msg), "n = %" PRIu32, n);
        TEST_ASSERT_EQUAL_HEX32_MESSAGE(x, bitcolumnmatrix32_mul_uint32(&result, UINT32_C(3360276411)), msg);
        x = shr3_next(x);
    }

    /* Known value of a large power */
    bitcolumnmatrix32_pow(&result, &shr3_matrix, UINT32_C(1000000000));
    TEST_ASSERT_EQUAL_MATRIX(&shr3_matrix_pow_billion, &result);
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

    RUN_TEST(test_zero);
    RUN_TEST(test_unity);
    RUN_TEST(test_shift);
    RUN_TEST(test_mask);
    RUN_TEST(test_iadd);
    RUN_TEST(test_imul);
    RUN_TEST(test_shr3_matrix);
    RUN_TEST(test_lfsr_matrices);
    RUN_TEST(test_pow);

    return UNITY_END();
}
