//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

#include "socket_utils.hpp"

#include <cerrno>
#include <cstring>
#include <stdexcept>

#include <fcntl.h>
#include <poll.h>
#include <sys/socket.h>

//##############################################################################
//#                                SOCKET UTILS                                #
//##############################################################################

namespace socket_utils {

	//############################# IO #############################

	bool setNonBlocking(int fd) {
		int flags = fcntl(fd, F_GETFL, 0);
		if (flags == -1) {
			return false;
		}
		return fcntl(fd, F_SETFL, flags | O_NONBLOCK) != -1;
	}

	std::vector<uint8_t> buildPacket(const Message& message) {
		std::vector<uint8_t> body = message.toBytes();
		uint64_t len = body.size();
		if (len > MAX_MESSAGE_SIZE) {
			throw std::length_error("Message is too large to be sent");
		}

		std::vector<uint8_t> packet(HEADER_SIZE + body.size());
		std::memcpy(packet.data(), &len, HEADER_SIZE);
		std::memcpy(packet.data() + HEADER_SIZE, body.data(), body.size());
		return packet;
	}

	bool sendAll(int fd, const std::vector<uint8_t>& packet) {
		size_t sent = 0;

		while (sent < packet.size()) {
			ssize_t n = ::send(fd, packet.data() + sent, packet.size() - sent,
				MSG_NOSIGNAL);
			if (n > 0) {
				sent += static_cast<size_t>(n);
				continue;
			}
			if (n == -1 && errno == EINTR) {
				continue;
			}
			if (n == -1 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
				pollfd pfd{fd, POLLOUT, 0};
				if (poll(&pfd, 1, SEND_TIMEOUT_MS) <= 0) {
					return false;
				}
				continue;
			}
			return false;
		}
		return true;
	}

	ReadStatus readAvailable(int fd, std::vector<uint8_t>& buffer) {
		uint8_t chunk[4096];

		while (true) {
			ssize_t n = ::recv(fd, chunk, sizeof(chunk), 0);
			if (n > 0) {
				buffer.insert(buffer.end(), chunk, chunk + n);
				continue;
			}
			if (n == 0) {
				return ReadStatus::Closed;
			}
			if (errno == EINTR) {
				continue;
			}
			if (errno == EAGAIN || errno == EWOULDBLOCK) {
				return ReadStatus::Open;
			}
			return ReadStatus::Closed;
		}
	}

	bool extractPacket(std::vector<uint8_t>& buffer,
			std::vector<uint8_t>& body) {
		if (buffer.size() < HEADER_SIZE) {
			return false;
		}

		uint64_t len;
		std::memcpy(&len, buffer.data(), HEADER_SIZE);
		if (len > MAX_MESSAGE_SIZE) {
			throw std::length_error("Announced message length is too large");
		}
		if (buffer.size() - HEADER_SIZE < len) {
			return false;
		}

		auto bodyBegin = buffer.begin() + HEADER_SIZE;
		auto bodyEnd = bodyBegin + static_cast<std::ptrdiff_t>(len);
		body.assign(bodyBegin, bodyEnd);
		buffer.erase(buffer.begin(), bodyEnd);
		return true;
	}
}
