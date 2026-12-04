#ifndef LIBFTPP_IVECTOR2_HPP
# define LIBFTPP_IVECTOR2_HPP

//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

# include <cmath>
# include <stdexcept>
# include <type_traits>

//##############################################################################
//#                                  IVECTOR2                                  #
//##############################################################################

/**
 * 2D vector with coordinates of type TType.
 *
 * +, -, * and / work component by component. Dividing an integer vector
 * by a vector with a zero component throws instead of crashing.
 */
template <typename TType>
struct IVector2 {
	//########################### STATE ############################

	TType x;
	TType y;

	//######################## CONSTRUCTORS ########################

	/** Creates the zero vector. */
	IVector2() : x(), y() {}

	/**
	 * Creates a vector from its coordinates.
	 *
	 * @param x  the first coordinate
	 * @param y  the second coordinate
	 */
	IVector2(TType x, TType y) : x(x), y(y) {}

	//######################### ARITHMETIC #########################

	/**
	 * Adds two vectors.
	 *
	 * @param other  the vector to add
	 * @return       the sum
	 */
	IVector2 operator+(const IVector2& other) const {
		return IVector2(x + other.x, y + other.y);
	}

	/**
	 * Subtracts a vector.
	 *
	 * @param other  the vector to subtract
	 * @return       the difference
	 */
	IVector2 operator-(const IVector2& other) const {
		return IVector2(x - other.x, y - other.y);
	}

	/**
	 * Multiplies component by component.
	 *
	 * @param other  the factors, one per coordinate
	 * @return       the product
	 */
	IVector2 operator*(const IVector2& other) const {
		return IVector2(x * other.x, y * other.y);
	}

	/**
	 * Divides component by component.
	 * Throws std::domain_error if TType is an integer type and a
	 * component of other is zero.
	 *
	 * @param other  the divisors, one per coordinate
	 * @return       the quotient
	 */
	IVector2 operator/(const IVector2& other) const {
		if constexpr (std::is_integral<TType>::value) {
			if (other.x == 0 || other.y == 0) {
				throw std::domain_error("IVector2: division by zero");
			}
		}
		return IVector2(x / other.x, y / other.y);
	}

	//######################### COMPARISON #########################

	/**
	 * Compares two vectors coordinate by coordinate.
	 *
	 * @param other  the vector to compare with
	 * @return       whether both coordinates are equal
	 */
	bool operator==(const IVector2& other) const {
		return x == other.x && y == other.y;
	}

	/**
	 * Compares two vectors coordinate by coordinate.
	 *
	 * @param other  the vector to compare with
	 * @return       whether a coordinate differs
	 */
	bool operator!=(const IVector2& other) const {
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
	IVector2<float> normalize() const {
		float len = length();
		if (len == 0.0f) {
			throw std::domain_error("IVector2: cannot normalize a zero vector");
		}
		return IVector2<float>(static_cast<float>(x) / len,
			static_cast<float>(y) / len);
	}

	/**
	 * Returns the dot product with another vector.
	 *
	 * @param other  the other vector
	 * @return       x * other.x + y * other.y
	 */
	float dot(const IVector2& other) const {
		return static_cast<float>(x) * static_cast<float>(other.x)
			+ static_cast<float>(y) * static_cast<float>(other.y);
	}

	/**
	 * Returns the 2D cross product of this vector: the vector rotated by
	 * 90 degrees counter-clockwise, which is the 3D cross product of the
	 * Z axis with (x, y, 0). It is perpendicular to this vector.
	 *
	 * @return  (-y, x)
	 */
	IVector2 cross() const {
		return IVector2(-y, x);
	}

	/**
	 * Returns the 2D cross product with another vector: the Z coordinate
	 * of the 3D cross product of (x, y, 0) and (other.x, other.y, 0).
	 * Positive when other is counter-clockwise from this vector.
	 *
	 * @param other  the other vector
	 * @return       x * other.y - y * other.x
	 */
	float cross(const IVector2& other) const {
		return static_cast<float>(x) * static_cast<float>(other.y)
			- static_cast<float>(y) * static_cast<float>(other.x);
	}
};

#endif
