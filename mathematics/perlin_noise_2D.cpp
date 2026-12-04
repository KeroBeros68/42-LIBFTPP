//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

#include "perlin_noise_2D.hpp"

#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <utility>

#include "random_2D_coordinate_generator.hpp"

//##############################################################################
//#                                  HELPERS                                   #
//##############################################################################

namespace {

	/**
	 * Brings an integer-valued float into [0, 256), as a modulo would.
	 *
	 * @param cell  a coordinate already rounded down, of any size
	 * @return      the same cell, wrapped into [0, 256)
	 */
	float wrapCell(float cell) {
		return cell - 256.0f * std::floor(cell / 256.0f);
	}
}

//##############################################################################
//#                              PERLIN NOISE 2D                               #
//##############################################################################

//######################## CONSTRUCTORS ########################

PerlinNoise2D::PerlinNoise2D(long long seed) {
	for (int i = 0; i < 256; i++) {
		_permutation[i] = i;
	}

	// Fisher-Yates shuffle, driven by the coordinate generator.
	Random2DCoordinateGenerator rng(seed);
	for (int i = 255; i > 0; i--) {
		uint64_t r = static_cast<uint64_t>(rng(i, 0));
		int j = static_cast<int>(r % static_cast<uint64_t>(i + 1));
		std::swap(_permutation[i], _permutation[j]);
	}

	for (int i = 0; i < 256; i++) {
		_permutation[256 + i] = _permutation[i];
	}
}

//########################### NOISE ############################

float PerlinNoise2D::sample(float x, float y) const {
	if (!std::isfinite(x) || !std::isfinite(y)) {
		throw std::domain_error("PerlinNoise2D: coordinates must be finite");
	}

	float floorX = std::floor(x);
	float floorY = std::floor(y);
	// Wrap the cell into [0, 255] without converting a huge float to int,
	// which would be undefined behaviour.
	int xi = static_cast<int>(wrapCell(floorX)) & 255;
	int yi = static_cast<int>(wrapCell(floorY)) & 255;
	float xf = x - floorX;
	float yf = y - floorY;

	float u = fade(xf);
	float v = fade(yf);

	int aa = _permutation[_permutation[xi] + yi];
	int ab = _permutation[_permutation[xi] + yi + 1];
	int ba = _permutation[_permutation[xi + 1] + yi];
	int bb = _permutation[_permutation[xi + 1] + yi + 1];

	float x1 = lerp(u, grad(aa, xf, yf), grad(ba, xf - 1.0f, yf));
	float x2 = lerp(u, grad(ab, xf, yf - 1.0f), grad(bb, xf - 1.0f, yf - 1.0f));
	return lerp(v, x1, x2);
}

float PerlinNoise2D::operator()(float x, float y) const {
	return sample(x, y);
}

//########################## HELPERS ###########################

float PerlinNoise2D::fade(float t) {
	return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
}

float PerlinNoise2D::lerp(float t, float a, float b) {
	return a + t * (b - a);
}

float PerlinNoise2D::grad(int hash, float x, float y) {
	// Eight gradients: the four diagonals (+-1, +-1) and the four axes.
	// With them, the noise stays within [-1, 1].
	switch (hash & 7) {
		case 0: return  x + y;
		case 1: return -x + y;
		case 2: return  x - y;
		case 3: return -x - y;
		case 4: return  x;
		case 5: return -x;
		case 6: return  y;
		default: return -y;
	}
}
