#include "fragile/utils/math.h"

#if defined(_MSC_VER)
#include <intrin.h>
#endif

namespace fragile::utils {
uint32_t bit_index(uint32_t x) {
	if (x == 0) {
		return 32;
	}

#if defined(_MSC_VER)
	unsigned long index;
	_BitScanForward(&index, x);
	return static_cast<int>(index);
#elif defined(__GNUC__) || defined(__clang__)
	return __builtin_ctz(static_cast<unsigned int>(x));
#else
	static constexpr int table[32] = {
		0, 1, 28, 2, 29, 14, 24, 3,
		30, 22, 20, 15, 25, 17, 4, 8,
		31, 27, 13, 23, 21, 19, 16, 7,
		26, 12, 18, 6, 11, 5, 10, 9
	};

	static constexpr uint32_t de_bruijn = 0x077CB531U;
	return table[(x * de_bruijn) >> 27];
#endif
}

}	 // namespace fragile::utils
