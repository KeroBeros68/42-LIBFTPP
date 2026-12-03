#ifndef LIBFTPP_POOL_HPP
# define LIBFTPP_POOL_HPP

//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

# include <cstddef>
# include <new>
# include <stdexcept>
# include <utility>
# include <vector>

//##############################################################################
//#                                    POOL                                    #
//##############################################################################

/**
 * Pre-allocated storage for TType objects, reused instead of reallocated.
 *
 * resize() reserves raw memory for a number of objects. acquire() builds
 * an object in a free slot and returns it wrapped in a Pool::Object, which
 * destroys it and gives the slot back when it goes out of scope: the
 * memory itself is only freed with the Pool.
 */
template <typename TType>
class Pool {
	public:
		//########################### TYPES ############################

		/**
		 * Owner of one object acquired from a Pool.
		 *
		 * It can be moved but not copied, so each slot has one owner. Its
		 * destructor calls the object's destructor and frees the slot.
		 */
		class Object {
			private:
				//########################### STATE ############################

				Pool<TType>* _pool = nullptr;
				/** Slot of the object in the pool. */
				size_t _index = 0;
				/** False once the slot is released or moved to another Object. */
				bool _valid = false;

			public:
				//######################## CONSTRUCTORS ########################

				/**
				 * Takes ownership of an object already built in a slot.
				 *
				 * @param pool   the pool that holds the object
				 * @param index  the object's slot
				 */
				Object(Pool<TType>* pool, size_t index)
					: _pool(pool), _index(index), _valid(true) {}

				Object(const Object&) = delete;
				Object& operator=(const Object&) = delete;

				/**
				 * Takes over the slot of another Object.
				 *
				 * @param other  left without a slot
				 */
				Object(Object&& other) noexcept {
					_pool = other._pool;
					_index = other._index;
					_valid = other._valid;
					other._valid = false;
				}

				/**
				 * Releases the current slot, then takes over another one.
				 *
				 * @param other  left without a slot
				 * @return       this Object
				 */
				Object& operator=(Object&& other) noexcept {
					release();
					_pool = other._pool;
					_index = other._index;
					_valid = other._valid;
					other._valid = false;

					return *this;
				}

				/** Destroys the object and gives its slot back to the pool. */
				~Object() {
					release();
				}

				//######################### ACCESSORS ##########################

				/**
				 * Gives access to the object's members.
				 *
				 * @return  a pointer to the object, inside the pool's memory
				 */
				TType* operator->() {
					return _pool->_adresses[_index];
				}

			private:
				//########################## HELPERS ###########################

				/** Destroys the object and frees its slot, once only. */
				void release() {
					if (_valid) {
						_pool->_adresses[_index]->~TType();
						_pool->_freeSlots.push_back(_index);
					}
					_valid = false;
				}
		};

	private:
		//########################### STATE ############################

		/** Raw memory for _capacity objects. */
		void* _buffer = nullptr;
		/** Address of each slot inside _buffer. */
		std::vector<TType*> _adresses;
		/** Slots that hold no object. */
		std::vector<size_t> _freeSlots;
		size_t _capacity = 0;

	public:
		//######################## CONSTRUCTORS ########################

		/** Frees the raw memory of the pool. */
		~Pool() {
			::operator delete(_buffer);
		}

		//######################### LIFECYCLE ##########################

		/**
		 * Grows the pool to hold a given number of objects.
		 * Objects already acquired are moved to the new memory; their
		 * Pool::Object keep working, since they refer to a slot index.
		 * Throws std::runtime_error if the size does not grow.
		 *
		 * @param numberOfObjectStored  the new capacity
		 */
		void resize(const size_t& numberOfObjectStored) {
			if (numberOfObjectStored <= _capacity) {
				throw std::runtime_error("Pool::resize: can only grow");
			}

			void* newBuffer =
				::operator new(sizeof(TType) * numberOfObjectStored);
			TType* typedNewBuffer = static_cast<TType*>(newBuffer);

			std::vector<TType*> newAdresses;
			std::vector<size_t> newFreeSlots;
			std::vector<bool> _isfree(_capacity, false);

			for (size_t n : _freeSlots) {
				_isfree[n] = true;
			}

			for (size_t i = 0; i < numberOfObjectStored; i++) {
				newAdresses.push_back(typedNewBuffer + i);
				if (i < _capacity && _isfree[i] == false) {
					new (typedNewBuffer + i) TType(std::move(*_adresses[i]));
					_adresses[i]->~TType();
				}
				else {
					newFreeSlots.push_back(i);
				}
			}
			::operator delete(_buffer);
			_buffer = newBuffer;
			_adresses = newAdresses;
			_freeSlots = newFreeSlots;
			_capacity = numberOfObjectStored;
		}

		/**
		 * Builds an object in a free slot, with the given constructor
		 * arguments. Throws std::runtime_error if no slot is free.
		 *
		 * @param pargs  forwarded to TType's constructor
		 * @return       the owner of the new object
		 */
		template <typename... Targs>
		Object acquire(Targs&&... pargs) {
			if (_freeSlots.empty()) {
				throw std::runtime_error("Pool exhausted");
			}
			size_t index = _freeSlots.back();
			_freeSlots.pop_back();
			new (_adresses[index]) TType(std::forward<Targs>(pargs)...);
			return Object(this, index);
		}

		//######################### ACCESSORS ##########################

		/** Returns how many objects can still be acquired. */
		size_t freeCount() const {
			return _freeSlots.size();
		}
};

#endif
