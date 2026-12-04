#ifndef LIBFTPP_RANDOM_2D_COORDINATE_GENERATOR_HPP
# define LIBFTPP_RANDOM_2D_COORDINATE_GENERATOR_HPP

//##############################################################################
//#                       RANDOM 2D COORDINATE GENERATOR                       #
//##############################################################################

/**
 * Pseudo-random number generator indexed by 2D coordinates.
 *
 * The same seed and coordinates always give the same number, and changing
 * either changes the result. Each input goes through a SplitMix64 mixing
 * step in turn, so (x, y), (y, x) and (-x, -y) give unrelated numbers.
 */
class Random2DCoordinateGenerator {
	private:
		//########################### STATE ############################

		long long _seed;

	public:
		//######################## CONSTRUCTORS ########################

		/**
		 * Creates a generator.
		 *
		 * @param seed  selects one of the possible sequences
		 */
		explicit Random2DCoordinateGenerator(long long seed = 0);

		//######################### ACCESSORS ##########################

		/** Returns the seed of the generator. */
		long long seed() const;

		//######################### GENERATION #########################

		/**
		 * Returns the pseudo-random number of a coordinate.
		 *
		 * @param x  the first coordinate
		 * @param y  the second coordinate
		 * @return   any long long value, spread evenly
		 */
		long long operator()(const long long& x, const long long& y) const;
};

#endif
