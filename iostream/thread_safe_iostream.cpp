//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

#include "thread_safe_iostream.hpp"

//##############################################################################
//#                            THREAD SAFE IOSTREAM                            #
//##############################################################################

//###################### SYNCHRONIZATION #######################

std::mutex ThreadSafeIOStream::_mutex;

//######################## CONSTRUCTORS ########################

ThreadSafeIOStream::~ThreadSafeIOStream() {
	write(true, true);
}

//########################## SETTINGS ##########################

void ThreadSafeIOStream::setPrefix(const std::string& prefix) {
	_prefix = prefix;
}

//########################### OUTPUT ###########################

ThreadSafeIOStream& ThreadSafeIOStream::operator<<(
		std::ostream& (*manip)(std::ostream&)) {
	using Manipulator = std::ostream& (*)(std::ostream&);

	if (manip == static_cast<Manipulator>(std::endl)) {
		append("\n");
		write(false, true);
	}
	else if (manip == static_cast<Manipulator>(std::flush)) {
		write(true, true);
	}
	else {
		// Any other manipulator, such as std::ends, goes through _format.
		_format << manip;
		takeFormatted();
	}
	return *this;
}

//########################## HELPERS ###########################

void ThreadSafeIOStream::takeFormatted() {
	std::string text = _format.str();
	if (text.empty()) {
		return;
	}
	_format.str("");
	append(text);
}

void ThreadSafeIOStream::append(const std::string& text) {
	bool lineEnded = false;

	for (char c : text) {
		if (_atLineStart) {
			_pending += _prefix;
			_atLineStart = false;
		}
		_pending += c;
		if (c == '\n') {
			_atLineStart = true;
			lineEnded = true;
		}
	}
	if (lineEnded) {
		write(false, false);
	}
}

void ThreadSafeIOStream::writePendingLocked(bool wholeBuffer) {
	if (wholeBuffer) {
		std::cout << _pending;
		_pending.clear();
		return;
	}

	size_t lastNewline = _pending.rfind('\n');
	if (lastNewline == std::string::npos) {
		return;
	}
	std::cout.write(_pending.data(),
		static_cast<std::streamsize>(lastNewline + 1));
	_pending.erase(0, lastNewline + 1);
}

void ThreadSafeIOStream::write(bool wholeBuffer, bool flushCout) {
	std::lock_guard<std::mutex> lock(_mutex);
	writePendingLocked(wholeBuffer);
	if (flushCout) {
		std::cout.flush();
	}
}
