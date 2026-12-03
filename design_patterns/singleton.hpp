#ifndef LIBFTPP_SINGLETON_HPP
# define LIBFTPP_SINGLETON_HPP

//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

# include <memory>
# include <stdexcept>
# include <utility>

//##############################################################################
//#                                 SINGLETON                                  #
//##############################################################################

/**
 * Holds the only instance of TType, created once with instantiate().
 *
 * TType may keep its constructors private and declare
 * `friend class Singleton<TType>;`. The instance is destroyed when the
 * program ends.
 */
template <typename TType>
class Singleton {
	private:
		//########################### STATE ############################

		static inline std::unique_ptr<TType> _instance;

	public:
		//######################## CONSTRUCTORS ########################

		/** Only static members: there is nothing to construct. */
		Singleton() = delete;

		//########################## INSTANCE ##########################

		/**
		 * Returns the instance.
		 * Throws std::logic_error if instantiate() was not called yet.
		 *
		 * @return  the only TType object
		 */
		static TType* instance() {
			if (!_instance) {
				throw std::logic_error("Singleton: instance not set");
			}
			return _instance.get();
		}

		/**
		 * Creates the instance with the given constructor arguments.
		 * Throws std::logic_error if the instance already exists.
		 *
		 * @param p_args  forwarded to TType's constructor
		 */
		template <typename... TArgs>
		static void instantiate(TArgs&&... p_args) {
			if (_instance) {
				throw std::logic_error("Singleton: instance already set");
			}
			// Not std::make_unique: it could not reach a private constructor.
			_instance.reset(new TType(std::forward<TArgs>(p_args)...));
		}
};

#endif
