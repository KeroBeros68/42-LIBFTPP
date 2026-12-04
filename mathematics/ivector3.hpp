#ifndef LIBFTPP_IVECTOR3_HPP
# define LIBFTPP_IVECTOR3_HPP

//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

# include <cmath>
# include <stdexcept>
# include <type_traits>

//##############################################################################
//#                                  IVECTOR3                                  #
//##############################################################################

/**
 * 3D vector with coordinates of type TType.
 *
 * +, -, * and / work component by component. Dividing an integer vector
 * by a vector with a zero component throws instead of crashing.
 */
template <typename TType>
struct IVector3 {
	//########################### STATE ############################

	TType x;
	TType y;
	TType z;

	//######################## CONSTRUCTORS ########################

	/** Creates the zero vector. */
	IVector3() : x(), y(), z() {}

	/**
	 * Creates a vector from its coordinates.
	 *
	 * @param x  the first coordinate
	 * @param y  the second coordinate
	 * @param z  the third coordinate
	 */
	IVector3(TType x, TType y, TType z) : x(x), y(y), z(z) {}

	//######################### ARITHMETIC #########################

	/**
	 * Adds two vectors.
	 *
	 * @param other  the vector to add
	 * @return       the sum
	 */
	IVector3 operator+(const IVector3& other) const {
		return IVector3(x + other.x, y + other.y, z + other.z);
	}

	/**
	 * Subtracts a vector.
	 *
	 * @param other  the vector to subtract
	 * @return       the difference
	 */
	IVector3 operator-(const IVector3& other) const {
		return IVector3(x - other.x, y - other.y, z - other.z);
	}

	/**
	 * Multiplies component by component.
	 *
	 * @param other  the factors, one per coordinate
	 * @return       the product
	 */
	IVector3 operator*(const IVector3& other) const {
		return IVector3(x * other.x, y * other.y, z * other.z);
	}

	/**
	 * Divides component by component.
	 * Throws std::domain_error if TType is an integer type and a
	 * component of other is zero.
	 *
	 * @param other  the divisors, one per coordinate
	 * @return       the quotient
	 */
	IVector3 operator/(const IVector3& other) const {
		if constexpr (std::is_integral<TType>::value) {
			if (other.x == 0 || other.y == 0 || other.z == 0) {
				throw std::domain_error("IVector3: division by zero");
			}
		}
		return IVector3(x / other.x, y / other.y, z / other.z);
	}

	//######################### COMPARISON #########################

	/**
	 * Compares two vectors coordinate by coordinate.
	 *
	 * @param other  the vector to compare with
	 * @return       whether all coordinates are equal
	 */
	bool operator==(const IVector3& other) const {
		return x == other.x && y == other.y && z == other.z;
	}

	/**
	 * Compares two vectors coordinate by coordinate.
	 *
	 * @param other  the vector to compare with
	 * @return       whether a coordinate differs
	 */
	bool operator!=(const IVector3& other) const {
		return !(*this == other);
	}

	//########################## GEOMETRY ##########################

	/** Returns the length (Euclidean norm) of the vector. */
	float length() const {
		return std::sqrt(dot(*this));
	}

	/**
	 * Returns the vector scaled to a length of 1, with float coordinates.
	 * Throws std::domain_error for the zero vector, which has no direction.
	 *
	 * @return  the unit vector with the same direction
	 */
	IVector3<float> normalize() const {
		float len = length();
		if (len == 0.0f) {
			throw std::domain_error("IVector3: cannot normalize a zero vector");
		}
		return IVector3<float>(static_cast<float>(x) / len,
			static_cast<float>(y) / len, static_cast<float>(z) / len);
	}

	/**
	 * Returns the dot product with another vector.
	 *
	 * @param other  the other vector
	 * @return       x * other.x + y * other.y + z * other.z
	 */
	float dot(const IVector3& other) const {
		return static_cast<float>(x) * static_cast<float>(other.x)
			+ static_cast<float>(y) * static_cast<float>(other.y)
			+ static_cast<float>(z) * static_cast<float>(other.z);
	}

	/**
	 * Returns the cross product with another vector: perpendicular to
	 * both, with a length equal to the area of their parallelogram.
	 *
	 * @param other  the other vector
	 * @return       this x other
	 */
	IVector3 cross(const IVector3& other) const {
		return IVector3(y * other.z - z * other.y,
			z * other.x - x * other.z,
			x * other.y - y * other.x);
	}
};

#endif
