#ifndef LIBFTPP_MESSAGE_HPP
# define LIBFTPP_MESSAGE_HPP

//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

# include <cstdint>
# include <vector>

# include "../data_structures/data_buffer.hpp"

//##############################################################################
//#                                  MESSAGE                                   #
//##############################################################################

/**
 * A typed packet of serialized values, exchanged by Client and Server.
 *
 * Values are written with << and read back, in the same order, with >>.
 * Reading works on a const Message, so that the callbacks of Client and
 * Server, which receive a const Message&, can read it directly.
 */
class Message {
	public:
		//########################### TYPES ############################

		/** Identifies how a message must be handled. */
		using Type = int;

	private:
		//########################### STATE ############################

		Type _type;
		/** Mutable: reading moves the cursor without changing the content. */
		mutable DataBuffer _data;

	public:
		//######################## CONSTRUCTORS ########################

		/**
		 * Creates an empty message of the given type.
		 *
		 * @param type  how the receiver must handle the message
		 */
		Message(Type type);

		//######################### ACCESSORS ##########################

		/** Returns the type of the message. */
		Type type() const;

		//####################### SERIALIZATION ########################

		/**
		 * Serializes the message: its type, then its unread data.
		 *
		 * @return  the bytes that represent the message
		 */
		std::vector<uint8_t> toBytes() const;

		/**
		 * Rebuilds a message from the output of toBytes().
		 * Throws std::runtime_error if the bytes are too short to hold a type.
		 *
		 * @param bytes  the serialized message
		 * @return       the message, ready to be read
		 */
		static Message fromBytes(const std::vector<uint8_t>& bytes);

		//############################# IO #############################

		/**
		 * Appends a value to the message.
		 *
		 * @param value  the value to serialize
		 * @return       the message, to chain writes
		 */
		template <typename T>
		Message& operator<<(const T& value) {
			_data << value;
			return *this;
		}

		/**
		 * Reads the next value of the message.
		 *
		 * @param value  receives the value
		 * @return       the message, to chain reads
		 */
		template <typename T>
		const Message& operator>>(T& value) const {
			_data >> value;
			return *this;
		}
};

#endif
