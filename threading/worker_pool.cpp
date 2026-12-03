//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

#include "worker_pool.hpp"

#include <exception>
#include <stdexcept>
#include <string>

//##############################################################################
//#                                WORKER POOL                                 #
//##############################################################################

//######################## CONSTRUCTORS ########################

WorkerPool::WorkerPool(size_t numberOfThreads) {
	if (numberOfThreads == 0) {
		throw std::invalid_argument("WorkerPool: needs at least one thread");
	}

	_workers.reserve(numberOfThreads);
	for (size_t i = 0; i < numberOfThreads; i++) {
		_workers.emplace_back("Worker-" + std::to_string(i),
			[this]() { workerLoop(); });
	}
	try {
		for (Thread& worker : _workers) {
			worker.start();
		}
	}
	catch (...) {
		// The destructor will not run: stop the workers already started,
		// or their Thread destructors would wait for them forever.
		shutdown();
		throw;
	}
}

WorkerPool::~WorkerPool() {
	shutdown();
}

//############################ JOBS ############################

void WorkerPool::addJob(const std::function<void()>& jobToExecute) {
	addJob(std::make_shared<FunctionJob>(jobToExecute));
}

void WorkerPool::addJob(const std::shared_ptr<IJobs>& job) {
	if (!job) {
		throw std::invalid_argument("WorkerPool::addJob: null job");
	}
	{
		std::lock_guard<std::mutex> lock(_mutex);
		_jobs.push_back(job);
	}
	_wakeUp.notify_one();
}

//########################## HELPERS ###########################

void WorkerPool::workerLoop() {
	while (true) {
		std::shared_ptr<IJobs> job;
		{
			std::unique_lock<std::mutex> lock(_mutex);
			_wakeUp.wait(lock, [this]() {
				return _stopping || !_jobs.empty();
			});
			if (_jobs.empty()) {
				return;
			}
			job = std::move(_jobs.front());
			_jobs.pop_front();
		}

		// Run outside the lock, so other workers can take jobs meanwhile.
		try {
			job->execute();
		}
		catch (const std::exception& e) {
			threadSafeCout << "job failed: " << e.what() << std::endl;
		}
		catch (...) {
			threadSafeCout << "job failed: unknown exception" << std::endl;
		}
	}
}

void WorkerPool::shutdown() {
	{
		std::lock_guard<std::mutex> lock(_mutex);
		_stopping = true;
	}
	_wakeUp.notify_all();
	for (Thread& worker : _workers) {
		worker.stop();
	}
}

//############################ JOBS ############################

WorkerPool::FunctionJob::FunctionJob(const std::function<void()>& func)
	: _func(func) {}

void WorkerPool::FunctionJob::execute() {
	_func();
}
