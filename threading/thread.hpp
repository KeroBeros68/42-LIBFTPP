#ifndef LIBFTPP_THREAD_HPP
# define LIBFTPP_THREAD_HPP

//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

# include <functional>
# include <string>
# include <thread>

# include "../iostream/thread_safe_iostream.hpp"

//##############################################################################
//#                                   THREAD                                   #
//##############################################################################

/**
 * Named wrapper around std::thread.
 *
 * The function only runs once start() is called. Inside the thread,
 * threadSafeCout prefixes every line with "[name] ". The destructor joins
 * the thread, so a Thread never leaves a running thread behind.
 */
class Thread {
	private:
		//########################### STATE ############################

		std::string _name;
		std::function<void()> _func;
		std::thread _thread;

	public:
		//######################## CONSTRUCTORS ########################

		/**
		 * Stores the thread's data; nothing runs until start().
		 *
		 * @param name           shown as the prefix of the thread's output
		 * @param funcToExecute  the function the thread runs
		 */
		Thread(const std::string& name, std::function<void()> funcToExecute);

		/** Joins the thread if it is still running. */
		~Thread();

		/** Not copyable: a thread is joined once; move it instead. */
		Thread(const Thread&) = delete;
		Thread& operator=(const Thread&) = delete;

		/**
		 * Takes over another Thread, running or not.
		 *
		 * @param other  left without a thread to join
		 */
		Thread(Thread&& other) noexcept;

		/**
		 * Joins the current thread, then takes over another Thread.
		 *
		 * @param other  left without a thread to join
		 * @return       this Thread
		 */
		Thread& operator=(Thread&& other) noexcept;

		//######################### LIFECYCLE ##########################

		/**
		 * Launches the thread on the function given to the constructor.
		 * Throws std::logic_error if the thread is already running, and
		 * std::system_error if the system cannot create a thread.
		 */
		void start();

		/**
		 * Waits for the thread to finish; does nothing if it is not running.
		 * Throws std::logic_error if called from the thread itself, which
		 * would wait for itself forever.
		 */
		void stop();

		//######################### ACCESSORS ##########################

		/** Returns the name of the thread. */
		const std::string& name() const;
};

#endif
