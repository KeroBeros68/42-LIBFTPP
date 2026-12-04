#ifndef LIBFTPP_THREAD_SAFE_QUEUE_HPP
# define LIBFTPP_THREAD_SAFE_QUEUE_HPP

//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

# include <cstddef>
# include <deque>
# include <mutex>
# include <stdexcept>
# include <utility>

//##############################################################################
//#                             THREAD SAFE QUEUE                              #
//##############################################################################

/**
 * Double-ended queue that several threads can use at the same time.
 *
 * Every operation locks one mutex, so each call is atomic. Popping from an
 * empty queue throws instead of waiting.
 */
template <typename TType>
class ThreadSafeQueue {
	private:
		//########################### STATE ############################

		std::deque<TType> _queue;
		/** Mutable: the const accessors must lock it too. */
		mutable std::mutex _mutex;

	public:
		//######################## CONSTRUCTORS ########################

		/** Creates an empty queue. */
		ThreadSafeQueue() = default;

		/** Not copyable: its mutex cannot be copied. */
		ThreadSafeQueue(const ThreadSafeQueue&) = delete;
		ThreadSafeQueue& operator=(const ThreadSafeQueue&) = delete;

		//############################# IO #############################

		/**
		 * Adds an element at the end of the queue.
		 *
		 * @param newElement  the element to copy into the queue
		 */
		void push_back(const TType& newElement) {
			std::lock_guard<std::mutex> lock(_mutex);
			_queue.push_back(newElement);
		}

		/**
		 * Adds an element at the front of the queue.
		 *
		 * @param newElement  the element to copy into the queue
		 */
		void push_front(const TType& newElement) {
			std::lock_guard<std::mutex> lock(_mutex);
			_queue.push_front(newElement);
		}

		/**
		 * Removes the last element and returns it.
		 * Throws std::runtime_error if the queue is empty.
		 *
		 * @return  the element that was at the end
		 */
		TType pop_back() {
			std::lock_guard<std::mutex> lock(_mutex);
			if (_queue.empty()) {
				throw std::runtime_error("pop_back: empty queue");
			}
			TType value = std::move(_queue.back());
			_queue.pop_back();
			return value;
		}

		/**
		 * Removes the first element and returns it.
		 * Throws std::runtime_error if the queue is empty.
		 *
		 * @return  the element that was at the front
		 */
		TType pop_front() {
			std::lock_guard<std::mutex> lock(_mutex);
			if (_queue.empty()) {
				throw std::runtime_error("pop_front: empty queue");
			}
			TType value = std::move(_queue.front());
			_queue.pop_front();
			return value;
		}

		//######################### ACCESSORS ##########################

		/**
		 * Returns whether the queue is empty. Another thread may change it
		 * right after: do not use it to decide whether a pop will succeed.
		 */
		bool empty() const {
			std::lock_guard<std::mutex> lock(_mutex);
			return _queue.empty();
		}

		/** Returns the number of elements, with the same caveat as empty(). */
		size_t size() const {
			std::lock_guard<std::mutex> lock(_mutex);
			return _queue.size();
		}
};

#endif
