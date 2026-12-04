#ifndef LIBFTPP_SERVER_HPP
# define LIBFTPP_SERVER_HPP

//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

# include <cstddef>
# include <cstdint>
# include <functional>
# include <unordered_map>
# include <vector>

# include "message.hpp"
# include "socket_utils.hpp"

//##############################################################################
//#                                   SERVER                                   #
//##############################################################################

/**
 * TCP server that exchanges Message objects with several clients.
 *
 * Every socket is non-blocking: update() never waits. Each client owns a
 * reception buffer, so messages split or merged by TCP are rebuilt before
 * the matching action is called.
 */
class Server {
	public:
		//########################### TYPES ############################

		/** What to run when a message of a given type arrives. */
		using Action =
			std::function<void(long long& clientID, const Message& msg)>;

	private:
		//########################### TYPES ############################

		/** One connected client. */
		struct Connection {
			/** Its socket. */
			int fd;
			/** Bytes received that do not form a complete message yet. */
			std::vector<uint8_t> inBuffer;
			/** False once the client must be disconnected. */
			bool alive;
		};

		//########################### STATE ############################

		int _listenSocket = socket_utils::INVALID_FD;
		std::unordered_map<long long, Connection> _clients;
		long long _nextClientId = 0;
		std::unordered_map<Message::Type, Action> _actions;

		//########################## HELPERS ###########################

		/**
		 * Closes the listening socket, then throws with the reason.
		 * Throws std::runtime_error, always.
		 *
		 * @param step  the call that failed, for the error message
		 */
		[[noreturn]] void failStart(const char* step);

		/** Accepts every pending connection. */
		void acceptNewClients();

		/**
		 * Reads a client's socket and runs the action of each complete
		 * message. Marks the client dead if it left or sent invalid data.
		 *
		 * @param clientId  the client's identifier
		 */
		void receiveFrom(long long clientId);

		/**
		 * Sends a message to one connection, marking it dead on failure.
		 *
		 * @param connection  the destination
		 * @param packet      the output of socket_utils::buildPacket()
		 */
		void sendPacket(Connection& connection,
			const std::vector<uint8_t>& packet);

		/** Closes and forgets every connection marked dead. */
		void removeDeadClients();

	public:
		//######################## CONSTRUCTORS ########################

		/** Creates a server that does not listen yet. */
		Server() = default;

		/** Closes the sockets of the server and of its clients. */
		~Server();

		/** Not copyable: the sockets would be closed twice. */
		Server(const Server&) = delete;
		Server& operator=(const Server&) = delete;

		//######################### LIFECYCLE ##########################

		/**
		 * Starts listening on every interface, on the given port.
		 * Throws std::runtime_error if the port is invalid or if a socket
		 * call fails, for instance when the port is already in use.
		 *
		 * @param p_port  the TCP port, in [0, 65535]
		 */
		void start(const size_t& p_port);

		/**
		 * Accepts new clients, then runs the action of every message
		 * received since the last call. Never blocks.
		 */
		void update();

		//########################## ACTIONS ###########################

		/**
		 * Sets what to run when a message of a given type arrives.
		 *
		 * @param messageType  the type to react to
		 * @param action       receives the sender's ID and the message
		 */
		void defineAction(const Message::Type& messageType,
			const Action& action);

		//############################# IO #############################

		/**
		 * Sends a message to one client; unknown IDs are ignored.
		 *
		 * @param message   the message to send
		 * @param clientID  the destination
		 */
		void sendTo(const Message& message, long long clientID);

		/**
		 * Sends a message to several clients; unknown IDs are ignored.
		 *
		 * @param message    the message to send
		 * @param clientIDs  the destinations
		 */
		void sendToArray(const Message& message,
			std::vector<long long> clientIDs);

		/**
		 * Sends a message to every connected client.
		 *
		 * @param message  the message to send
		 */
		void sendToAll(const Message& message);
};

#endif
