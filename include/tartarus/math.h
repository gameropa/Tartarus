#ifndef TARTARUS_MATH_H
#define TARTARUS_MATH_H

#include <tartarus/compiler.h>
#include <tartarus/int_types.h>
#include <tartarus/build_bug.h>
#include <tartarus/minmax.h>
#include <asm/math.h>

#define __round_mask(x, y) ((__typeof__(x))((y) - 1))

#define round_up(x, y) ((((x) - 1) | __round_mask(x, y)) + 1)

#define round_down(x, y) ((x) & ~__round_mask(x, y))

#define roundup(x, y)                            \
	({                                       \
		typeof(y) __y = (y);             \
		(((x) + (__y - 1)) / __y) * __y; \
	})

#define rounddown(x, y)              \
	({                           \
		typeof(x) __x = (x); \
		__x - (__x % (y));   \
	})

/** @brief Determines the absolute value of a value. */
#define abs(x)                                                                        \
	__abs_choose_expr(                                                            \
		x, long long,                                                         \
		__abs_choose_expr(                                                    \
			x, long,                                                      \
			__abs_choose_expr(                                            \
				x, int,                                               \
				__abs_choose_expr(                                    \
					x, short,                                     \
					__abs_choose_expr(                            \
						x, char,                              \
						__builtin_choose_expr(                \
							__builtin_types_compatible_p( \
								typeof(x),            \
								char),                \
							(char)({                      \
								signed char __x =     \
									(x);          \
								__x < 0 ?             \
									-__x :        \
									__x;          \
							}),                           \
							((void)0)))))))

#define __abs_choose_expr(x, type, other)                               \
	__builtin_choose_expr(                                          \
		__builtin_types_compatible_p(typeof(x), signed type) || \
			__builtin_types_compatible_p(typeof(x),         \
						     unsigned type),    \
		({                                                      \
			signed type __x = (x);                          \
			__x < 0 ? -__x : __x;                           \
		}),                                                     \
		other)

/**
 * @brief Determines the absolute difference of two values.
 * @note The two values must be the same type.
 */
#define abs_diff(a, b)                                 \
	({                                             \
		typeof(a) __a = (a);                   \
		typeof(b) __b = (b);                   \
		(void)(&__a == &__b);                  \
		__a > __b ? (__a - __b) : (__b - __a); \
	})

static inline float math_fmod(float x, float n)
{
	return __builtin_fmodf(x, n);
}

static inline double math_dmod(double x, double n)
{
	return __builtin_fmod(x, n);
}

static inline u64 gcd(u64 a, u64 b)
{
	if (unlikely(a == 0))
		return b;
	if (unlikely(b == 0))
		return a;

	int shift = __builtin_ctzll(a | b);
	a >>= __builtin_ctzll(a);
	b >>= __builtin_ctzll(b);

	while (a != b) {
		u64 diff = a - b;
		u64 mask = -(u64)(a < b);
		b += diff & mask;
		diff = (diff ^ mask) - mask;
		a = diff >> __builtin_ctzll(diff);
	}
	return a << shift;
}

static inline u64 bincoeff(u64 n, u64 k)
{
	if (unlikely(k > n))
		return 0;
	if (unlikely(k == 0 || k == n))
		return 1;
	if (k > (n >> 1))
		k = n - k;

	u64 res = 1;
	for (u64 i = 1; i <= k; ++i) {
		u64 num = n - i + 1;
		u64 den = i;

		u64 g = gcd(num, den);
		num /= g;
		den /= g;
		res = (res / den) * num;
	}
	return res;
}

static inline u64 lcm(u64 a, u64 b)
{
	if (unlikely(a == 0 || b == 0))
		return 0;
	return (a / gcd(a, b)) * b;
}

/**
 * @brief Calculates the square root from an u32 integer.
 *
 * @param x 	The value (u32).
 * @return u32 	The square root.
 */
static inline u32 u32sqrt(u32 x)
{
	u32 res = 0;
	u32 bit = 1U << 30;

	while (bit > x)
		bit >>= 2;

	while (bit != 0) {
		if (x >= res + bit) {
			x -= res + bit;
			res = (res >> 1) + bit;
		} else {
			res >>= 1;
		}
		bit >>= 2;
	}
	return res;
}

/**
 * @brief Calculates the square root from an u64 integer.
 *
 * @param x 	The value (u64).
 * @return u64 	The square root.
 */
static inline u64 u64sqrt(u64 x)
{
	if (unlikely(x <= 1))
		return x;

	u32 leading_zeros = __builtin_clzll(x);
	u64 xzero = 1ULL << ((64 - leading_zeros + 1) >> 1);

	u64 xone = (xzero + x / xzero) >> 1;
	while (xone < xzero) {
		xzero = xone;
		xone = (xzero + x / xzero) >> 1;
	}

	return xzero;
}

/**
 * @brief Calculates the square root using the inverse root.
 *
 * @param x 	The value.
 * @return float 	The square root.
 */
static inline float __hw_fsqrt(float x)
{
	return x * finv_sqrt(x);
}

static inline float fsqrt(float x)
{
	return __builtin_sqrtf(x);
}

static inline double dsqrt(double x)
{
	return __builtin_sqrt(x);
}

static inline double dinv_sqrt(double x)
{
	double half = 0.5 * x;
	u64 i = *(u64 *)&x;
	i = 0x5fe6eb50c7b537a9ULL - (i >> 1);
	double res = *(double *)&i;

	for (int n = 0; n < 3; ++n)
		res = res * (1.5 - (half * res * res));
	return res;
}

static inline float finv_sqrt_quake(float x)
{
	float xhalf = 0.5f * x;

	u32 i = *(u32 *)&x;
	i = 0x5f3759df - (i >> 1);
	x = *(float *)&i;

	return x * (1.5f - xhalf * x * x);
}

static inline float fsqrt_quake(float x)
{
	return x * finv_sqrt_quake(x);
}

/**
 * @brief Calculates the second logarithm by determining the position of
 * the highest set bit. If the value is smaller than 0, 0 is returned.
 *
 * @param x 	The value (u32).
 * @return u32 	The second logarithm.
 */
static inline u32 u32_log2(u32 x)
{
	return (x > 0) ? 31U - __builtin_clz(x) : 0;
}

/**
 * @brief Calculates the second logarithm by determining the position of
 * the highest set bit. If the value is smaller than 0, 0 is returned.
 *
 * @param x 	The value (u64).
 * @return u64 	The second logarithm.
 */
static inline u64 u64_log2(u64 x)
{
	return (x > 0) ? 63U - __builtin_clzll(x) : 0;
}

/**
 * ====================
 * power calc
 * ====================
 */

/**
 * @brief Calculates the power from a base and an exponent. Both are u32.
 *
 * @param base 	The base.
 * @param exp 	The exponent.
 * @return u32 	The result.
 */
static inline u32 u32pow(u32 base, u32 exp)
{
	u32 res = 1;
	for (; exp > 0; exp >>= 1) {
		if (exp & 1)
			res *= base;
		base *= base;
	}
	return res;
}

/**
 * @brief Calculates the power from a u64 base and an u32 exponent.
 *
 * @param base 	The base.
 * @param exp 	The exponent.
 * @return u64 	The result.
 */
static inline u64 u64pow(u64 base, u32 exp)
{
	u64 res = 1;
	for (; exp > 0; exp >>= 1) {
		if (exp & 1)
			res *= base;
		base *= base;
	}
	return res;
}

/**
 * @brief Calculates the power from a base and an exponent. Both are floats.
 *
 * @param x 	The base.
 * @param y 	The exponent.
 * @return float 	The result.
 */
static inline float fpow(float x, float y)
{
	u32 i = *(u32 *)&x;
	i = (u32)(y * (float)(i - 1064866805)) + 1064866805;
	return *(float *)&i;
}

static inline double dpow(double x, double y)
{
	u64 i = *(u64 *)&x;
	i = (u64)(y * (double)(i - 4606988603390530560ULL)) +
	    4606988603390530560ULL;
	return *(double *)&i;
}

#define fppow(x, y)                                                  \
	({                                                           \
		typeof(x) __x = (x);                                 \
		typeof(y) __y = (y);                                 \
		(void)(&__x == &__y);                                \
		_Generic((__x), float: fpow, double: dpow)(__x, __y) \
	})

/**
 * ====================
 * trigonometry
 * ====================
 */

/**
 * @brief Calculates the sinus from an angle (radians).
 *
 * @param x 	The angle in radians.
 * @return float  	The result.
 */
static inline float fsin(float x)
{
	return __builtin_sinf(x);
}

static inline double dsin(double x)
{
	return __builtin_sin(x);
}

/**
 * @brief Calculates the cosinus from an angle (radians).
 *
 * @param x 	The angle in radians.
 * @return float 	The result.
 */
static inline float fcos(float x)
{
	return __builtin_cosf(x);
}

static inline double dcos(double x)
{
	return __builtin_cos(x);
}

/**
 * @brief Calculates the tangent from an angle (radians).
 *
 * @param x 	The angle in radians.
 * @return float 	The result.
 */
static inline float ftan(float x)
{
	return __builtin_tanf(x);
}

static inline double dtan(double x)
{
	return __builtin_tan(x);
}

/**
 * @brief Calculates the cotangent from an angle (radians).
 *
 * @param x 	The angle in radians.
 * @return float 	The result.
 */
static inline float fcotan(float x)
{
	return 1.0f / ftan(x);
}

static inline double dcotan(double x)
{
	return 1.0 / dtan(x);
}

/**
 * ====================
 * power of 2 functions
 * ====================
 */

#define is_pow2(x)                                               \
	({                                                       \
		typeof(x) __x = (x);                             \
		build_assert(__builtin_classify_type(__x) == 1,  \
			     "is_pow2 expects an integer type"); \
		(__x > 0) && ((__x & (__x - 1)) == 0);           \
	})

static inline bool fis_pow2(float x)
{
	u32 bits = *(u32 *)&x;
	if (bits & 0x807FFFFFu)
		return false;

	u32 exp = bits >> 23;
	return (u32)(exp - 1) < 0xFEu;
}

static inline bool dis_pow2(double x)
{
	u64 bits = *(u64 *)&x;
	if (bits & 0x800FFFFFFFFFFFFFull)
		return false;

	u64 exp = bits >> 52;
	return (u64)(exp - 1) < 0x7FEull;
}

#define fpis_pow2(x) _Generic((x), float: fis_pow2, double: dis_pow2)(x)

static inline float fnext_pow2(float x)
{
	if (x <= 1.0f)
		return 1.0f;

	u32 bits = *(u32 *)&x;
	bits = ((bits - 1) & 0x7F800000u) + 0x00800000u;
	return *(float *)&bits;
}

static inline double dnext_pow2(double x)
{
	if (x <= 1.0)
		return 1.0;

	u64 bits = *(u64 *)&x;
	bits = ((bits - 1) & 0x7FF0000000000000ULL) + 0x0010000000000000ULL;
	return *(double *)&bits;
}

static inline u32 u32next_pow2(u32 x)
{
	if (x <= 1)
		return 1;
	return 1u << (32 - __builtin_clz(x - 1));
}

static inline u64 u64next_pow2(u64 x)
{
	if (x <= 1)
		return 1;
	return 1ull << (64 - __builtin_clzll(x - 1));
}

#define next_pow2(x)               \
	_Generic((x),              \
		u32: u32next_pow2, \
		u64: u64next_pow2, \
		float: fnext_pow2, \
		double: dnext_pow2)(x)

/**
 * Wraps x in range [min, max)
 * @min is in range.
 * @max is not in range.
 */
static inline i64 wrap_exc(i64 x, i64 min, i64 max)
{
	i64 diff = max - min;
	i64 res = (x - min) % diff;
	if (res < 0)
		res += diff;
	return min + res;
}

/**
 * Wraps x in range [min, max]
 * Both @min and @max are in range.
 */
static inline i64 wrap_inc(i64 x, i64 min, i64 max)
{
	i64 diff = max - min + 1;
	i64 res = (x - min) % diff;
	if (res < 0)
		res += diff;
	return min + res;
}

static inline float fwrap(float x, float min, float max)
{
	float diff = max - min;
	float res = math_fmod(x - min, diff);
	if (res < 0.0f)
		res += diff;
	return min + res;
}

static inline double dwrap(double x, double min, double max)
{
	double diff = max - min;
	double res = math_dmod(x - min, diff);
	if (res < 0.0)
		res += diff;
	return min + res;
}

#endif /* TARTARUS_MATH_H */
