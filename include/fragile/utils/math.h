#ifndef __FRAGILE_MATH_H__
#define __FRAGILE_MATH_H__

#include <cstdint>

namespace fragile::utils {
/**
 * @brief Returns the index of the lowest set bit of @p x.
 *
 * Counts the trailing zero bits: 0 for an odd @p x, 31 when only the
 * highest bit is set. Zero has no set bit and yields 32. Uses the
 * compiler's bit-scan intrinsic where available and a De Bruijn
 * multiplication table otherwise.
 *
 * @param x Value to inspect.
 * @return The index of the lowest set bit, or 32 when @p x is 0.
 */
uint32_t bit_index(uint32_t x);
}	 // namespace fragile::utils

#endif	// __FRAGILE_MATH_H__
