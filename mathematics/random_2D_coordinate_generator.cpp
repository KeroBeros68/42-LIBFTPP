//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

#include "random_2D_coordinate_generator.hpp"

#include <cstdint>

//##############################################################################
//#                                  HELPERS                                   #
//##############################################################################

namespace {

	/**
	 * SplitMix64 step: turns a 64-bit value into a well-spread one.
	 * Unsigned arithmetic, so overflows wrap instead of being undefined.
	 *
	 * @param value  the value to mix
	 * @return       a value whose bits all depend on every input bit
	 */
	uint64_t mix(uint64_t value) {
		value += 0x9E3779B97F4A7C15ULL;
		value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ULL;
		value = (value ^ (value >> 27)) * 0x94D049BB133111EBULL;
		return value ^ (value >> 31);
	}
}

//##############################################################################
//#                       RANDOM 2D COORDINATE GENERATOR                       #
//##############################################################################

//######################## CONSTRUCTORS ########################

Random2DCoordinateGenerator::Random2DCoordinateGenerator(long long seed)
	: _seed(seed) {}

//######################### ACCESSORS ##########################

long long Random2DCoordinateGenerator::seed() const {
	return _seed;
}

//######################### GENERATION #########################

long long Random2DCoordinateGenerator::operator()(const long long& x,
		const long long& y) const {
	// Mixing the inputs one after the other makes their order matter.
	uint64_t hash = mix(static_cast<uint64_t>(_seed));
	hash = mix(hash ^ static_cast<uint64_t>(x));
	hash = mix(hash ^ static_cast<uint64_t>(y));
	return static_cast<long long>(hash);
}
