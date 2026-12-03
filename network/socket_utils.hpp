#ifndef LIBFTPP_SOCKET_UTILS_HPP
# define LIBFTPP_SOCKET_UTILS_HPP

//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

# include <cstddef>
# include <cstdint>
# include <vector>

# include "message.hpp"

//##############################################################################
//#                                SOCKET UTILS                                #
//##############################################################################

/**
 * Low-level helpers shared by Client and Server.
 *
 * Wire format of one packet: an 8-byte length (uint64_t, host byte order)
 * followed by that many bytes, the output of Message::toBytes().
 */
namespace socket_utils {

	//######################### CONSTANTS ##########################

	/** Value of a socket that is not open. */
	constexpr int INVALID_FD = -1;

	/** Size of the length prefix in front of every packet. */
	constexpr size_t HEADER_SIZE = sizeof(uint64_t);

	/** Largest body accepted: protects against a forged length. */
	constexpr uint64_t MAX_MESSAGE_SIZE = 16 * 1024 * 1024;

	/** Longest wait, in milliseconds, for a full send buffer to drain. */
	constexpr int SEND_TIMEOUT_MS = 1000;

	//########################### TYPES ############################

	/** State of a connection after reading from it. */
	enum class ReadStatus {
		Open,
		Closed
	};

	//############################# IO #############################

	/**
	 * Adds O_NONBLOCK to the flags of a file descriptor, keeping the others.
	 *
	 * @param fd  the descriptor to change
	 * @return    false if fcntl failed
	 */
	bool setNonBlocking(int fd);

	/**
	 * Builds the packet of a message: its length prefix, then its bytes.
	 * Throws std::length_error if the message is over MAX_MESSAGE_SIZE.
	 *
	 * @param message  the message to send
	 * @return         the bytes to write on the socket
	 */
	std::vector<uint8_t> buildPacket(const Message& message);

	/**
	 * Writes every byte of a packet on a non-blocking socket.
	 * Handles partial writes, waits with poll() when the kernel buffer is
	 * full, and never raises SIGPIPE.
	 *
	 * @param fd      the connected socket
	 * @param packet  the bytes to write
	 * @return        false if the peer is gone or did not read in time
	 */
	bool sendAll(int fd, const std::vector<uint8_t>& packet);

	/**
	 * Appends every byte available on a non-blocking socket to a buffer.
	 *
	 * @param fd      the connected socket
	 * @param buffer  receives the bytes, after those already in it
	 * @return        Closed if the peer left or an error occurred
	 */
	ReadStatus readAvailable(int fd, std::vector<uint8_t>& buffer);

	/**
	 * Takes the first complete packet out of a reception buffer.
	 * Throws std::length_error if the announced length is over
	 * MAX_MESSAGE_SIZE: the connection must then be closed.
	 *
	 * @param buffer  the bytes received so far; the packet is removed
	 * @param body    receives the packet's bytes, without the prefix
	 * @return        false if no complete packet is buffered yet
	 */
	bool extractPacket(std::vector<uint8_t>& buffer,
		std::vector<uint8_t>& body);
}

#endif
