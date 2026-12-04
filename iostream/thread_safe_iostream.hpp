#ifndef LIBFTPP_THREAD_SAFE_IOSTREAM_HPP
# define LIBFTPP_THREAD_SAFE_IOSTREAM_HPP

//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

# include <iostream>
# include <mutex>
# include <sstream>
# include <string>

//##############################################################################
//#                            THREAD SAFE IOSTREAM                            #
//##############################################################################

/**
 * Line-oriented replacement for std::cout that threads can share.
 *
 * Each thread has its own instance, threadSafeCout, which collects output
 * and writes it to std::cout one complete line at a time, under a mutex
 * shared by every thread: lines from different threads never mix. Every
 * line starts with the thread's prefix, including lines that start after
 * a '\n' inside a string.
 *
 * std::endl ends the line and flushes. std::flush writes the unfinished
 * line too. Text left without a newline is written when the thread ends.
 */
class ThreadSafeIOStream {
	private:
		//########################### STATE ############################

		/** Written at the start of every line. */
		std::string _prefix;
		/** Prefixed text not written to std::cout yet. */
		std::string _pending;
		/** Formats values, and keeps flags such as std::hex between them. */
		std::ostringstream _format;
		/** Whether the next character starts a new line. */
		bool _atLineStart = true;

		//###################### SYNCHRONIZATION #######################

		/** Shared by every thread: one writer on std::cout at a time. */
		static std::mutex _mutex;

		//########################## HELPERS ###########################

		/** Moves the formatted text of _format into _pending. */
		void takeFormatted();

		/**
		 * Adds text to _pending, prefixing each line, then writes the lines
		 * that are complete.
		 *
		 * @param text  the text to add
		 */
		void append(const std::string& text);

		/**
		 * Writes _pending to std::cout, up to its last '\n' or entirely.
		 * The caller must hold _mutex.
		 *
		 * @param wholeBuffer  also write the unfinished line
		 */
		void writePendingLocked(bool wholeBuffer);

		/**
		 * Takes the lock and writes _pending, up to its last '\n' or
		 * entirely, then flushes std::cout if asked.
		 *
		 * @param wholeBuffer  also write the unfinished line
		 * @param flushCout    flush std::cout afterwards
		 */
		void write(bool wholeBuffer, bool flushCout);

	public:
		//######################## CONSTRUCTORS ########################

		/** Creates a stream with no prefix. */
		ThreadSafeIOStream() = default;

		/** Writes any text still pending, even without a final newline. */
		~ThreadSafeIOStream();

		/** Not copyable: pending text must not be written twice. */
		ThreadSafeIOStream(const ThreadSafeIOStream&) = delete;
		ThreadSafeIOStream& operator=(const ThreadSafeIOStream&) = delete;

		//########################## SETTINGS ##########################

		/**
		 * Sets the text written at the start of every line; a line already
		 * started keeps the previous one.
		 *
		 * @param prefix  such as "[Worker-0] "
		 */
		void setPrefix(const std::string& prefix);

		//########################### OUTPUT ###########################

		/**
		 * Applies a stream manipulator. std::endl ends the line and
		 * flushes; std::flush writes the unfinished line and flushes.
		 *
		 * @param manip  such as std::endl or std::flush
		 * @return       this stream, to chain outputs
		 */
		ThreadSafeIOStream& operator<<(std::ostream& (*manip)(std::ostream&));

		/**
		 * Writes a value, formatted as std::ostream would.
		 *
		 * @param value  anything that std::ostream can print
		 * @return       this stream, to chain outputs
		 */
		template <typename T>
		ThreadSafeIOStream& operator<<(const T& value) {
			_format << value;
			takeFormatted();
			return *this;
		}

		//########################### INPUT ############################

		/**
		 * Reads a value from std::cin, as std::cin >> dest would.
		 * Pending output, such as a question, is written first. Other
		 * threads cannot write while this one waits for the input.
		 *
		 * @param dest  receives the value
		 * @return      this stream, to chain inputs
		 */
		template <typename T>
		ThreadSafeIOStream& operator>>(T& dest) {
			{
				std::lock_guard<std::mutex> lock(_mutex);
				writePendingLocked(true);
				std::cout.flush();
				std::cin >> dest;
			}
			// The user ended the input with Enter: the cursor is on a new line.
			_atLineStart = true;
			return *this;
		}

		/**
		 * Writes a question, then reads the answer.
		 *
		 * @param question  written with the prefix, without a newline
		 * @param dest      receives the answer
		 */
		template <typename T>
		void prompt(const std::string& question, T& dest) {
			(*this) << question;
			(*this) >> dest;
		}
};

//##############################################################################
//#                                  GLOBALS                                   #
//##############################################################################

/** One stream per thread: use it like std::cout. */
inline thread_local ThreadSafeIOStream threadSafeCout;

#endif
