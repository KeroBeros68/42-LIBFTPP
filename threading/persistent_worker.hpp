#ifndef LIBFTPP_PERSISTENT_WORKER_HPP
# define LIBFTPP_PERSISTENT_WORKER_HPP

//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

# include <chrono>
# include <condition_variable>
# include <functional>
# include <map>
# include <memory>
# include <mutex>
# include <string>

# include "thread.hpp"

//##############################################################################
//#                             PERSISTENT WORKER                              #
//##############################################################################

/**
 * Thread that runs a set of named tasks over and over, until destroyed.
 *
 * Each pass runs every task once, in name order, without holding the lock:
 * a task may add or remove tasks, itself included, and the next pass sees
 * the change. Between passes the worker pauses for PAUSE, and it sleeps
 * when it has no task. A task that throws is reported on threadSafeCout.
 */
class PersistentWorker {
	public:
		//######################### CONSTANTS ##########################

		/** Pause between two passes, so the worker does not hog a core. */
		static constexpr std::chrono::milliseconds PAUSE{1};

	private:
		//########################### TYPES ############################

		/** Shared, so a pass can copy the task list cheaply. */
		using Task = std::shared_ptr<const std::function<void()>>;

		//########################### STATE ############################

		std::map<std::string, Task> _tasks;
		bool _stopping = false;

		//###################### SYNCHRONIZATION #######################

		/** Protects _tasks and _stopping. */
		std::mutex _mutex;
		/** Wakes the worker when a task is added or on shutdown. */
		std::condition_variable _wakeUp;

		/** Declared last: it starts once every other member exists. */
		Thread _thread;

		//########################## HELPERS ###########################

		/** Runs passes over the tasks until the worker is destroyed. */
		void loop();

	public:
		//######################## CONSTRUCTORS ########################

		/**
		 * Starts the worker thread, named "PersistentWorker".
		 * Throws std::system_error if the thread cannot be created.
		 */
		PersistentWorker();

		/** Stops the worker after its current pass, then joins it. */
		~PersistentWorker();

		/** Not copyable: it owns a running thread. */
		PersistentWorker(const PersistentWorker&) = delete;
		PersistentWorker& operator=(const PersistentWorker&) = delete;

		//########################### TASKS ############################

		/**
		 * Adds a task, or replaces the task that has the same name.
		 *
		 * @param name          identifies the task, for removeTask()
		 * @param jobToExecute  the work to run on every pass
		 */
		void addTask(const std::string& name,
			const std::function<void()>& jobToExecute);

		/**
		 * Removes a task; unknown names are ignored. A pass that already
		 * started still runs the task one last time.
		 *
		 * @param name  the name given to addTask()
		 */
		void removeTask(const std::string& name);
};

#endif
