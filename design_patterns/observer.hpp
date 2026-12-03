#ifndef LIBFTPP_OBSERVER_HPP
# define LIBFTPP_OBSERVER_HPP

//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

# include <functional>
# include <unordered_map>
# include <vector>

//##############################################################################
//#                                  OBSERVER                                  #
//##############################################################################

/**
 * Calls the functions subscribed to an event when it is notified.
 *
 * TEvent must be hashable, as an enum or a std::string is. A callback may
 * subscribe new callbacks while it runs: they are called from the next
 * notification of that event on.
 */
template <typename TEvent>
class Observer {
	private:
		//########################### TYPES ############################

		using Callback = std::function<void()>;

		//########################### STATE ############################

		std::unordered_map<TEvent, std::vector<Callback>> _subscribers;

	public:
		//####################### SUBSCRIPTIONS ########################

		/**
		 * Subscribes a function to an event.
		 *
		 * @param event   the event to listen to
		 * @param lambda  called on every notification of the event
		 */
		void subscribe(const TEvent& event,
				const std::function<void()>& lambda) {
			_subscribers[event].push_back(lambda);
		}

		/**
		 * Calls every function subscribed to an event, in subscription
		 * order; an event with no subscriber does nothing.
		 *
		 * @param event  the event that happened
		 */
		void notify(const TEvent& event) {
			auto it = _subscribers.find(event);
			if (it == _subscribers.end()) {
				return;
			}
			// Iterate over a copy: a callback that subscribes would grow
			// the vector and invalidate the loop.
			std::vector<Callback> callbacks = it->second;
			for (const Callback& callback : callbacks) {
				callback();
			}
		}
};

#endif
