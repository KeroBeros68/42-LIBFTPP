#ifndef LIBFTPP_WORKER_POOL_HPP
# define LIBFTPP_WORKER_POOL_HPP

//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

# include <condition_variable>
# include <cstddef>
# include <deque>
# include <functional>
# include <memory>
# include <mutex>
# include <vector>

# include "thread.hpp"

//##############################################################################
//#                                WORKER POOL                                 #
//##############################################################################

/**
 * Fixed set of threads that run jobs as they are added.
 *
 * Idle workers sleep on a condition variable instead of polling. The
 * destructor lets the workers finish every job already added, then joins
 * them. A job that throws is reported on threadSafeCout and does not stop
 * its worker.
 */
class WorkerPool {
	public:
		//############################ JOBS ############################

		/** Interface of a job that the pool can run. */
		class IJobs {
			public:
				/** Allows deleting a job through an IJobs pointer. */
				virtual ~IJobs() = default;

				/** Does the job's work; runs on one of the workers. */
				virtual void execute() = 0;
		};

	private:
		//############################ JOBS ############################

		/** Job that runs a std::function. */
		class FunctionJob : public IJobs {
			private:
				std::function<void()> _func;

			public:
				/**
				 * Stores the function to run.
				 *
				 * @param func  the work of the job
				 */
				explicit FunctionJob(const std::function<void()>& func);

				/** Runs the stored function. */
				void execute() override;
		};

		//########################### STATE ############################

		std::deque<std::shared_ptr<IJobs>> _jobs;
		std::vector<Thread> _workers;
		bool _stopping = false;

		//###################### SYNCHRONIZATION #######################

		/** Protects _jobs and _stopping. */
		std::mutex _mutex;
		/** Wakes a worker when a job arrives, all of them on shutdown. */
		std::condition_variable _wakeUp;

		//########################## HELPERS ###########################

		/** Runs jobs until the pool stops and no job is left. */
		void workerLoop();

		/** Tells the workers to finish the remaining jobs, then joins them. */
		void shutdown();

	public:
		//######################## CONSTRUCTORS ########################

		/**
		 * Starts the workers, named "Worker-0", "Worker-1"...
		 * Throws std::invalid_argument if numberOfThreads is 0, and
		 * std::system_error if a thread cannot be created.
		 *
		 * @param numberOfThreads  how many jobs can run at the same time
		 */
		explicit WorkerPool(size_t numberOfThreads);

		/** Runs every job already added, then joins the workers. */
		~WorkerPool();

		/** Not copyable: it owns running threads. */
		WorkerPool(const WorkerPool&) = delete;
		WorkerPool& operator=(const WorkerPool&) = delete;

		//############################ JOBS ############################

		/**
		 * Adds a function to run on the next free worker.
		 *
		 * @param jobToExecute  the work to do
		 */
		void addJob(const std::function<void()>& jobToExecute);

		/**
		 * Adds a custom job to run on the next free worker.
		 * Throws std::invalid_argument if job is null.
		 *
		 * @param job  an object implementing IJobs
		 */
		void addJob(const std::shared_ptr<IJobs>& job);
};

#endif
