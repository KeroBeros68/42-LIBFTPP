//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

#include "persistent_worker.hpp"

#include <exception>
#include <vector>

//##############################################################################
//#                             PERSISTENT WORKER                              #
//##############################################################################

//######################## CONSTRUCTORS ########################

PersistentWorker::PersistentWorker()
	: _thread("PersistentWorker", [this]() { loop(); }) {
	_thread.start();
}

PersistentWorker::~PersistentWorker() {
	{
		std::lock_guard<std::mutex> lock(_mutex);
		_stopping = true;
	}
	_wakeUp.notify_all();
	_thread.stop();
}

//########################### TASKS ############################

void PersistentWorker::addTask(const std::string& name,
		const std::function<void()>& jobToExecute) {
	Task task = std::make_shared<const std::function<void()>>(jobToExecute);
	{
		std::lock_guard<std::mutex> lock(_mutex);
		_tasks[name] = task;
	}
	_wakeUp.notify_all();
}

void PersistentWorker::removeTask(const std::string& name) {
	std::lock_guard<std::mutex> lock(_mutex);
	_tasks.erase(name);
}

//########################## HELPERS ###########################

void PersistentWorker::loop() {
	std::vector<Task> pass;

	while (true) {
		{
			std::unique_lock<std::mutex> lock(_mutex);
			_wakeUp.wait(lock, [this]() {
				return _stopping || !_tasks.empty();
			});
			if (_stopping) {
				return;
			}
			// Copy the list, then unlock: tasks run without the lock.
			pass.clear();
			for (const auto& [name, task] : _tasks) {
				pass.push_back(task);
			}
		}

		for (const Task& task : pass) {
			try {
				(*task)();
			}
			catch (const std::exception& e) {
				threadSafeCout << "task failed: " << e.what() << std::endl;
			}
			catch (...) {
				threadSafeCout << "task failed: unknown exception" << std::endl;
			}
		}

		// Pause, but wake up at once if the worker is being destroyed.
		std::unique_lock<std::mutex> lock(_mutex);
		_wakeUp.wait_for(lock, PAUSE, [this]() { return _stopping; });
	}
}
