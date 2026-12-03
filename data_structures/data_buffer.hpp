#ifndef LIBFTPP_DATA_BUFFER_HPP
# define LIBFTPP_DATA_BUFFER_HPP

//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

# include <cstddef>
# include <cstdint>
# include <cstring>
# include <string>
# include <type_traits>
# include <vector>

//##############################################################################
//#                                DATA BUFFER                                 #
//##############################################################################

/**
 * Byte container that serializes values with << and reads them back,
 * in the same order, with >>.
 *
 * Trivially copyable values (numbers, enums, plain structs) are stored as
 * their raw bytes. Strings are stored as an 8-byte length then their
 * characters. Other types need their own operator<< and operator>>, built
 * on these ones. Reading past the end throws and leaves the buffer as it
 * was.
 */
class DataBuffer {
	private:
		//########################### STATE ############################

		std::vector<uint8_t> _buffer;
		/** Index of the next byte to read. */
		size_t _readPos = 0;

		//########################## HELPERS ###########################

		/**
		 * Checks that enough bytes are left to read.
		 * Throws std::out_of_range if fewer than size bytes remain.
		 *
		 * @param size  the number of bytes about to be read
		 */
		void ensureReadable(size_t size) const;

		/**
		 * Appends raw bytes at the end of the buffer.
		 *
		 * @param data  the first byte
		 * @param size  how many bytes to append
		 */
		void append(const void* data, size_t size);

	public:
		//######################### ACCESSORS ##########################

		/**
		 * Returns a copy of the bytes not read yet.
		 *
		 * @return  the bytes from the read position to the end
		 */
		std::vector<uint8_t> remaining() const;

		/** Returns how many bytes are left to read. */
		size_t remainingSize() const;

		/**
		 * Appends bytes that are already serialized, such as the output
		 * of remaining().
		 *
		 * @param bytes  the bytes to append
		 */
		void loadRaw(const std::vector<uint8_t>& bytes);

		//####################### SERIALIZATION ########################

		/**
		 * Appends a string: its length on 8 bytes, then its characters.
		 *
		 * @param value  the string to serialize
		 * @return       the buffer, to chain writes
		 */
		DataBuffer& operator<<(const std::string& value);

		/**
		 * Appends a C string, in the same format as a std::string, so it
		 * can be read back into one. Without it, a string literal would be
		 * stored as a raw char array.
		 *
		 * @param value  the null-terminated string to serialize
		 * @return       the buffer, to chain writes
		 */
		DataBuffer& operator<<(const char* value);

		/**
		 * Reads a string written by operator<<.
		 * Throws std::out_of_range if the buffer holds less than the
		 * announced length; the buffer is then left unchanged.
		 *
		 * @param value  receives the string
		 * @return       the buffer, to chain reads
		 */
		DataBuffer& operator>>(std::string& value);

		/**
		 * Appends the raw bytes of a trivially copyable value.
		 *
		 * @param value  the value to serialize
		 * @return       the buffer, to chain writes
		 */
		template <typename T>
		DataBuffer& operator<<(const T& value) {
			static_assert(std::is_trivially_copyable<T>::value,
				"DataBuffer: define operator<< for this type");
			static_assert(!std::is_pointer<T>::value,
				"DataBuffer: a pointer's value means nothing once read back");
			append(&value, sizeof(T));
			return *this;
		}

		/**
		 * Reads a trivially copyable value written by operator<<.
		 * Throws std::out_of_range if fewer than sizeof(T) bytes remain;
		 * the buffer is then left unchanged.
		 *
		 * @param value  receives the value
		 * @return       the buffer, to chain reads
		 */
		template <typename T>
		DataBuffer& operator>>(T& value) {
			static_assert(std::is_trivially_copyable<T>::value,
				"DataBuffer: define operator>> for this type");
			static_assert(!std::is_pointer<T>::value,
				"DataBuffer: a pointer's value means nothing once read back");
			ensureReadable(sizeof(T));
			std::memcpy(&value, _buffer.data() + _readPos, sizeof(T));
			_readPos += sizeof(T);
			return *this;
		}
};

#endif
