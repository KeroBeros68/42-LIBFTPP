//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

#include "client.hpp"

#include <cerrno>
#include <cstring>
#include <stdexcept>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

//##############################################################################
//#                                   CLIENT                                   #
//##############################################################################

//######################## CONSTRUCTORS ########################

Client::~Client() {
	disconnect();
}

//######################### LIFECYCLE ##########################

void Client::connect(const std::string& address, const size_t& port) {
	disconnect();

	if (port > 65535) {
		throw std::runtime_error("Client::connect: invalid port");
	}
	sockaddr_in addr{};
	addr.sin_family = AF_INET;
	addr.sin_port = htons(static_cast<uint16_t>(port));
	if (inet_pton(AF_INET, address.c_str(), &addr.sin_addr) != 1) {
		throw std::runtime_error("Client::connect: invalid address '"
			+ address + "'");
	}

	_socket = socket(AF_INET, SOCK_STREAM, 0);
	if (_socket == socket_utils::INVALID_FD) {
		failConnect("socket");
	}
	// Blocking connect: the connection is fully set up when it returns,
	// so a send() right after connect() cannot hit an unfinished socket.
	if (::connect(_socket, reinterpret_cast<sockaddr*>(&addr),
			sizeof(addr)) == -1) {
		failConnect("connect");
	}
	if (!socket_utils::setNonBlocking(_socket)) {
		failConnect("fcntl");
	}
}

void Client::disconnect() {
	if (_socket != socket_utils::INVALID_FD) {
		close(_socket);
		_socket = socket_utils::INVALID_FD;
	}
	_inBuffer.clear();
}

bool Client::isConnected() const {
	return _socket != socket_utils::INVALID_FD;
}

void Client::update() {
	if (!isConnected()) {
		return;
	}

	socket_utils::ReadStatus status =
		socket_utils::readAvailable(_socket, _inBuffer);

	std::vector<uint8_t> body;
	while (isConnected()) {
		try {
			if (!socket_utils::extractPacket(_inBuffer, body)) {
				break;
			}
		}
		catch (const std::length_error&) {
			disconnect();
			return;
		}
		if (body.size() < sizeof(Message::Type)) {
			disconnect();
			return;
		}

		Message message = Message::fromBytes(body);
		auto action = _actions.find(message.type());
		if (action != _actions.end()) {
			action->second(message);
		}
	}

	if (status == socket_utils::ReadStatus::Closed) {
		disconnect();
	}
}

//########################## ACTIONS ###########################

void Client::defineAction(const Message::Type& messageType,
		const Action& action) {
	_actions[messageType] = action;
}

//############################# IO #############################

void Client::send(const Message& message) {
	if (!isConnected()) {
		throw std::runtime_error("Client::send: not connected");
	}
	if (!socket_utils::sendAll(_socket, socket_utils::buildPacket(message))) {
		disconnect();
		throw std::runtime_error("Client::send: connection lost");
	}
}

//########################## HELPERS ###########################

void Client::failConnect(const char* step) {
	std::string reason = std::string("Client::connect: ") + step + ": "
		+ std::strerror(errno);
	disconnect();
	throw std::runtime_error(reason);
}
