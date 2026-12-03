#ifndef LIBFTPP_STATE_MACHINE_HPP
# define LIBFTPP_STATE_MACHINE_HPP

//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

# include <functional>
# include <optional>
# include <stdexcept>
# include <unordered_map>
# include <unordered_set>

//##############################################################################
//#                               STATE MACHINE                                #
//##############################################################################

/**
 * Finite state machine over states of type TState.
 *
 * States are declared with addState(); the first one is the initial state.
 * transitionTo() runs the function registered for the move from the
 * current state, update() runs the action of the current state. Both throw
 * when nothing was registered. TState must be hashable, as an enum is.
 */
template <typename TState>
class StateMachine {
	private:
		//########################### TYPES ############################

		using Callback = std::function<void()>;

		//########################### STATE ############################

		std::unordered_set<TState> _states;
		std::unordered_map<TState, Callback> _actions;
		/** Transition function, by start state then by final state. */
		std::unordered_map<TState, std::unordered_map<TState, Callback>>
			_transitions;
		/** Empty until the first state is added. */
		std::optional<TState> _currentState;

		//########################## HELPERS ###########################

		/**
		 * Checks that a state was added.
		 * Throws std::invalid_argument if it was not.
		 *
		 * @param state  the state to check
		 */
		void requireState(const TState& state) const {
			if (_states.find(state) == _states.end()) {
				throw std::invalid_argument("StateMachine: unknown state");
			}
		}

		/**
		 * Returns the current state.
		 * Throws std::logic_error if no state was added yet.
		 *
		 * @return  the current state
		 */
		const TState& current() const {
			if (!_currentState) {
				throw std::logic_error("StateMachine: no state added");
			}
			return *_currentState;
		}

	public:
		//########################### STATES ###########################

		/**
		 * Declares a possible state; the first one becomes the current
		 * state. Adding a state twice does nothing.
		 *
		 * @param state  the state to declare
		 */
		void addState(const TState& state) {
			_states.insert(state);
			if (!_currentState) {
				_currentState = state;
			}
		}

		/**
		 * Returns the current state.
		 * Throws std::logic_error if no state was added yet.
		 *
		 * @return  the current state
		 */
		const TState& currentState() const {
			return current();
		}

		//######################## TRANSITIONS #########################

		/**
		 * Sets what to run when moving from one state to another, replacing
		 * any previous function for that move.
		 * Throws std::invalid_argument if either state was not added.
		 *
		 * @param startState  the state the machine leaves
		 * @param finalState  the state the machine enters
		 * @param lambda      run during the move
		 */
		void addTransition(const TState& startState, const TState& finalState,
				const std::function<void()>& lambda) {
			requireState(startState);
			requireState(finalState);
			_transitions[startState][finalState] = lambda;
		}

		/**
		 * Moves to a state, running the function registered for this move.
		 * The state changes only once the function returns.
		 * Throws std::logic_error if no transition is registered from the
		 * current state to this one, or if no state was added.
		 *
		 * @param state  the state to enter
		 */
		void transitionTo(const TState& state) {
			auto from = _transitions.find(current());
			if (from == _transitions.end()) {
				throw std::logic_error(
					"StateMachine: no transition from the current state");
			}
			auto to = from->second.find(state);
			if (to == from->second.end()) {
				throw std::logic_error(
					"StateMachine: transition not registered");
			}

			// Copy: the function may replace itself through addTransition().
			Callback transition = to->second;
			transition();
			_currentState = state;
		}

		//########################## ACTIONS ###########################

		/**
		 * Sets what update() runs while the machine is in a state,
		 * replacing any previous action.
		 * Throws std::invalid_argument if the state was not added.
		 *
		 * @param state   the state the action belongs to
		 * @param lambda  run by update()
		 */
		void addAction(const TState& state,
				const std::function<void()>& lambda) {
			requireState(state);
			_actions[state] = lambda;
		}

		/**
		 * Runs the action of the current state.
		 * Throws std::logic_error if the current state has no action, or
		 * if no state was added.
		 */
		void update() {
			auto it = _actions.find(current());
			if (it == _actions.end()) {
				throw std::logic_error(
					"StateMachine: no action for the current state");
			}
			Callback action = it->second;
			action();
		}
};

#endif
