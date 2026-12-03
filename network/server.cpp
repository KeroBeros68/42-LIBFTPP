//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

#include "server.hpp"

#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <string>

#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

//##############################################################################
//#                                   SERVER                                   #
//##############################################################################

//######################## CONSTRUCTORS ########################

Server::~Server() {
	if (_listenSocket != socket_utils::INVALID_FD) {
		close(_listenSocket);
	}
	for (const auto& [clientId, connection] : _clients) {
		close(connection.fd);
	}
}

//######################### LIFECYCLE ##########################

void Server::start(const size_t& p_port) {
	if (p_port > 65535) {
		throw std::runtime_error("Server::start: invalid port");
	}
	if (_listenSocket != socket_utils::INVALID_FD) {
		close(_listenSocket);
	}

	_listenSocket = socket(AF_INET, SOCK_STREAM, 0);
	if (_listenSocket == socket_utils::INVALID_FD) {
		failStart("socket");
	}

	int opt = 1;
	if (setsockopt(_listenSocket, SOL_SOCKET, SO_REUSEADDR, &opt,
			sizeof(opt)) == -1) {
		failStart("setsockopt");
	}

	sockaddr_in addr{};
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons(static_cast<uint16_t>(p_port));
	if (bind(_listenSocket, reinterpret_cast<sockaddr*>(&addr),
			sizeof(addr)) == -1) {
		failStart("bind");
	}
	if (listen(_listenSocket, SOMAXCONN) == -1) {
		failStart("listen");
	}
	if (!socket_utils::setNonBlocking(_listenSocket)) {
		failStart("fcntl");
	}
}

void Server::update() {
	acceptNewClients();

	std::vector<long long> ids;
	ids.reserve(_clients.size());
	for (const auto& [clientId, connection] : _clients) {
		ids.push_back(clientId);
	}
	for (long long clientId : ids) {
		receiveFrom(clientId);
	}

	removeDeadClients();
}

//########################## ACTIONS ###########################

void Server::defineAction(const Message::Type& messageType,
		const Action& action) {
	_actions[messageType] = action;
}

//############################# IO #############################

void Server::sendTo(const Message& message, long long clientID) {
	auto it = _clients.find(clientID);
	if (it != _clients.end()) {
		sendPacket(it->second, socket_utils::buildPacket(message));
	}
}

void Server::sendToArray(const Message& message,
		std::vector<long long> clientIDs) {
	std::vector<uint8_t> packet = socket_utils::buildPacket(message);
	for (long long clientId : clientIDs) {
		auto it = _clients.find(clientId);
		if (it != _clients.end()) {
			sendPacket(it->second, packet);
		}
	}
}

void Server::sendToAll(const Message& message) {
	std::vector<uint8_t> packet = socket_utils::buildPacket(message);
	for (auto& [clientId, connection] : _clients) {
		sendPacket(connection, packet);
	}
}

//########################## HELPERS ###########################

void Server::failStart(const char* step) {
	std::string reason = std::string("Server::start: ") + step + ": "
		+ std::strerror(errno);
	if (_listenSocket != socket_utils::INVALID_FD) {
		close(_listenSocket);
		_listenSocket = socket_utils::INVALID_FD;
	}
	throw std::runtime_error(reason);
}

void Server::acceptNewClients() {
	if (_listenSocket == socket_utils::INVALID_FD) {
		return;
	}

	while (true) {
		int fd = accept(_listenSocket, nullptr, nullptr);
		if (fd == -1) {
			if (errno == EINTR) {
				continue;
			}
			return;
		}
		if (!socket_utils::setNonBlocking(fd)) {
			close(fd);
			continue;
		}
		_clients[_nextClientId++] = Connection{fd, {}, true};
	}
}

void Server::receiveFrom(long long clientId) {
	auto it = _clients.find(clientId);
	if (it == _clients.end() || !it->second.alive) {
		return;
	}
	Connection& connection = it->second;

	socket_utils::ReadStatus status =
		socket_utils::readAvailable(connection.fd, connection.inBuffer);

	std::vector<uint8_t> body;
	while (connection.alive) {
		try {
			if (!socket_utils::extractPacket(connection.inBuffer, body)) {
				break;
			}
		}
		catch (const std::length_error&) {
			connection.alive = false;
			break;
		}
		if (body.size() < sizeof(Message::Type)) {
			connection.alive = false;
			break;
		}

		Message message = Message::fromBytes(body);
		auto action = _actions.find(message.type());
		if (action != _actions.end()) {
			long long id = clientId;
			action->second(id, message);
		}
	}

	if (status == socket_utils::ReadStatus::Closed) {
		connection.alive = false;
	}
}

void Server::sendPacket(Connection& connection,
		const std::vector<uint8_t>& packet) {
	if (connection.alive && !socket_utils::sendAll(connection.fd, packet)) {
		connection.alive = false;
	}
}

void Server::removeDeadClients() {
	for (auto it = _clients.begin(); it != _clients.end();) {
		if (it->second.alive) {
			++it;
			continue;
		}
		close(it->second.fd);
		it = _clients.erase(it);
	}
}
