#ifndef LIBFTPP_CLIENT_HPP
# define LIBFTPP_CLIENT_HPP

//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

# include <cstddef>
# include <cstdint>
# include <functional>
# include <string>
# include <unordered_map>
# include <vector>

# include "message.hpp"
# include "socket_utils.hpp"

//##############################################################################
//#                                   CLIENT                                   #
//##############################################################################

/**
 * TCP client that exchanges Message objects with a Server.
 *
 * The socket is non-blocking once connected: update() never waits. A
 * reception buffer rebuilds the messages that TCP splits or merges.
 */
class Client {
	public:
		//########################### TYPES ############################

		/** What to run when a message of a given type arrives. */
		using Action = std::function<void(const Message& msg)>;

	private:
		//########################### STATE ############################

		int _socket = socket_utils::INVALID_FD;
		/** Bytes received that do not form a complete message yet. */
		std::vector<uint8_t> _inBuffer;
		std::unordered_map<Message::Type, Action> _actions;

		//########################## HELPERS ###########################

		/**
		 * Closes the socket, then throws with the reason.
		 * Throws std::runtime_error, always.
		 *
		 * @param step  the call that failed, for the error message
		 */
		[[noreturn]] void failConnect(const char* step);

	public:
		//######################## CONSTRUCTORS ########################

		/** Creates a client that is not connected. */
		Client() = default;

		/** Disconnects from the server. */
		~Client();

		/** Not copyable: the socket would be closed twice. */
		Client(const Client&) = delete;
		Client& operator=(const Client&) = delete;

		//######################### LIFECYCLE ##########################

		/**
		 * Connects to a server, closing any previous connection first.
		 * Throws std::runtime_error if the address is not a valid IPv4
		 * address, if the port is invalid, or if the connection fails.
		 *
		 * @param address  the server's IPv4 address, such as "127.0.0.1"
		 * @param port     the server's TCP port, in [0, 65535]
		 */
		void connect(const std::string& address, const size_t& port);

		/** Closes the connection; does nothing if not connected. */
		void disconnect();

		/** Returns whether the client is connected. */
		bool isConnected() const;

		/**
		 * Runs the action of every message received since the last call.
		 * Never blocks; disconnects if the server left or sent invalid data.
		 */
		void update();

		//########################## ACTIONS ###########################

		/**
		 * Sets what to run when a message of a given type arrives.
		 *
		 * @param messageType  the type to react to
		 * @param action       receives the message
		 */
		void defineAction(const Message::Type& messageType,
			const Action& action);

		//############################# IO #############################

		/**
		 * Sends a message to the server.
		 * Throws std::runtime_error if not connected or if sending fails;
		 * the client is then disconnected.
		 *
		 * @param message  the message to send
		 */
		void send(const Message& message);
};

#endif
