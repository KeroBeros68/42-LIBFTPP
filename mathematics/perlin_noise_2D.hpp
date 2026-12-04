#ifndef LIBFTPP_PERLIN_NOISE_2D_HPP
# define LIBFTPP_PERLIN_NOISE_2D_HPP

//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

# include <array>

//##############################################################################
//#                              PERLIN NOISE 2D                               #
//##############################################################################

/**
 * 2D Perlin noise: a smooth pseudo-random value for every point.
 *
 * Each integer grid corner gets one of eight gradients, picked through a
 * permutation shuffled from the seed. The value at a point blends the
 * contributions of its four corners. It lies in [-1, 1], is 0 on every
 * integer corner, and changes smoothly between them.
 */
class PerlinNoise2D {
	private:
		//########################### STATE ############################

		/** The shuffled numbers 0..255, written twice to avoid wrapping. */
		std::array<int, 512> _permutation;

		//########################## HELPERS ###########################

		/**
		 * Quintic ease curve 6t^5 - 15t^4 + 10t^3: flat at 0 and 1, so
		 * the noise has no visible seams at the grid lines.
		 *
		 * @param t  a position in [0, 1]
		 * @return   the eased position, in [0, 1]
		 */
		static float fade(float t);

		/**
		 * Linear interpolation between two values.
		 *
		 * @param t  0 gives a, 1 gives b
		 * @param a  the first value
		 * @param b  the second value
		 * @return   a + t * (b - a)
		 */
		static float lerp(float t, float a, float b);

		/**
		 * Dot product of a corner's gradient with the offset of the point
		 * from that corner.
		 *
		 * @param hash  selects the gradient, from the permutation
		 * @param x     the offset along X
		 * @param y     the offset along Y
		 * @return      the corner's contribution
		 */
		static float grad(int hash, float x, float y);

	public:
		//######################## CONSTRUCTORS ########################

		/**
		 * Builds the permutation of a seed.
		 *
		 * @param seed  selects one of the possible noise maps
		 */
		explicit PerlinNoise2D(long long seed = 0);

		//########################### NOISE ############################

		/**
		 * Returns the noise value of a point.
		 * Throws std::domain_error if a coordinate is infinite or NaN.
		 *
		 * @param x  the first coordinate
		 * @param y  the second coordinate
		 * @return   a value in [-1, 1]
		 */
		float sample(float x, float y) const;

		/**
		 * Same as sample().
		 *
		 * @param x  the first coordinate
		 * @param y  the second coordinate
		 * @return   a value in [-1, 1]
		 */
		float operator()(float x, float y) const;
};

#endif
