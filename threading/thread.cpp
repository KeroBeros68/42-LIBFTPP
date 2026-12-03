//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

#include "thread.hpp"

#include <stdexcept>
#include <utility>

//##############################################################################
//#                                   THREAD                                   #
//##############################################################################

//######################## CONSTRUCTORS ########################

Thread::Thread(const std::string& name, std::function<void()> funcToExecute)
	: _name(name), _func(std::move(funcToExecute)) {}

Thread::~Thread() {
	if (!_thread.joinable()) {
		return;
	}
	// Destroyed from its own thread: joining would deadlock, and leaving
	// it joinable would call std::terminate. Detaching is the only way out.
	if (_thread.get_id() == std::this_thread::get_id()) {
		_thread.detach();
		return;
	}
	_thread.join();
}

Thread::Thread(Thread&& other) noexcept
	: _name(std::move(other._name)),
	  _func(std::move(other._func)),
	  _thread(std::move(other._thread)) {}

Thread& Thread::operator=(Thread&& other) noexcept {
	if (this != &other) {
		if (_thread.joinable()) {
			_thread.join();
		}
		_name = std::move(other._name);
		_func = std::move(other._func);
		_thread = std::move(other._thread);
	}
	return *this;
}

//######################### LIFECYCLE ##########################

void Thread::start() {
	if (_thread.joinable()) {
		throw std::logic_error("Thread::start: '" + _name
			+ "' already running");
	}

	// The thread gets its own copies: it never reads this object, so the
	// Thread can be moved, even into a growing std::vector, while it runs.
	std::string prefix = "[" + _name + "] ";
	std::function<void()> func = _func;
	_thread = std::thread([prefix, func]() {
		threadSafeCout.setPrefix(prefix);
		func();
	});
}

void Thread::stop() {
	if (!_thread.joinable()) {
		return;
	}
	if (_thread.get_id() == std::this_thread::get_id()) {
		throw std::logic_error("Thread::stop: '" + _name
			+ "' cannot join itself");
	}
	_thread.join();
}

//######################### ACCESSORS ##########################

const std::string& Thread::name() const {
	return _name;
}
