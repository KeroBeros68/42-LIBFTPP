#ifndef LIBFTPP_POOL_HPP
# define LIBFTPP_POOL_HPP

//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

# include <cstddef>
# include <limits>
# include <memory>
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
 * memory itself is only freed once the Pool and all its Objects are gone.
 *
 * The memory lives in a Storage shared by the Pool and its Objects, so an
 * Object may safely outlive its Pool.
 */
template <typename TType>
class Pool {
	private:
		//########################### TYPES ############################

		/** Memory and bookkeeping, shared by the Pool and its Objects. */
		class Storage {
			public:
				//########################### STATE ############################

				/** Raw memory for capacity objects, aligned for TType. */
				void* buffer = nullptr;
				size_t capacity = 0;
				/** Whether each slot holds a live object. */
				std::vector<bool> used;
				/**
				 * Free slots, lowest index at the back. Its capacity always
				 * covers every slot, so giving one back never allocates.
				 */
				std::vector<size_t> freeSlots;

				//######################## CONSTRUCTORS ########################

				/** Creates a storage with no slot. */
				Storage() = default;

				/** Destroys the objects still alive, then frees the memory. */
				~Storage() {
					for (size_t i = 0; i < capacity; i++) {
						if (used[i]) {
							slot(i)->~TType();
						}
					}
					deallocate(buffer);
				}

				/** Not copyable: the memory has a single owner. */
				Storage(const Storage&) = delete;
				Storage& operator=(const Storage&) = delete;

				//########################### SLOTS ############################

				/**
				 * Returns the address of a slot, whether it is used or not.
				 *
				 * @param index  the slot, below capacity
				 * @return       where the slot's object lives
				 */
				TType* slot(size_t index) const {
					return static_cast<TType*>(buffer) + index;
				}

				/**
				 * Destroys a slot's object and marks the slot free.
				 *
				 * @param index  a used slot
				 */
				void release(size_t index) noexcept {
					slot(index)->~TType();
					used[index] = false;
					freeSlots.push_back(index);
				}

				//########################### MEMORY ###########################

				/**
				 * Allocates raw memory for objects, aligned for TType.
				 * Throws std::length_error if the size overflows, and
				 * std::bad_alloc if the memory is not available.
				 *
				 * @param count  how many objects the memory must hold
				 * @return       the memory, with no object built in it
				 */
				static void* allocate(size_t count) {
					const size_t limit =
						std::numeric_limits<size_t>::max() / sizeof(TType);
					if (count > limit) {
						throw std::length_error("Pool: too many objects");
					}
					return ::operator new(count * sizeof(TType),
						std::align_val_t{alignof(TType)});
				}

				/**
				 * Frees memory returned by allocate(); null is ignored.
				 *
				 * @param memory  the memory to free
				 */
				static void deallocate(void* memory) noexcept {
					::operator delete(memory, std::align_val_t{alignof(TType)});
				}
		};

	public:
		//########################### TYPES ############################

		/**
		 * Owner of one object acquired from a Pool.
		 *
		 * It can be moved but not copied, so each slot has one owner. Its
		 * destructor calls the object's destructor and frees the slot.
		 * A moved-from Object is empty: accessing it throws.
		 */
		class Object {
			private:
				//########################### STATE ############################

				/** Keeps the memory alive; null once released or moved. */
				std::shared_ptr<Storage> _storage;
				/** Slot of the object in the storage. */
				size_t _index = 0;

				//######################## CONSTRUCTORS ########################

				/**
				 * Takes ownership of an object already built in a slot.
				 * Private: only Pool::acquire() creates Objects.
				 *
				 * @param storage  the memory that holds the object
				 * @param index    the object's slot
				 */
				Object(std::shared_ptr<Storage> storage, size_t index) noexcept
					: _storage(std::move(storage)), _index(index) {}

				friend class Pool;

			public:
				//######################## CONSTRUCTORS ########################

				/** Not copyable: each slot has exactly one owner. */
				Object(const Object&) = delete;
				Object& operator=(const Object&) = delete;

				/**
				 * Takes over the slot of another Object.
				 *
				 * @param other  left empty
				 */
				Object(Object&& other) noexcept
					: _storage(std::move(other._storage)),
					  _index(other._index) {}

				/**
				 * Releases the current slot, then takes over another one.
				 *
				 * @param other  left empty
				 * @return       this Object
				 */
				Object& operator=(Object&& other) noexcept {
					if (this != &other) {
						release();
						_storage = std::move(other._storage);
						_index = other._index;
					}
					return *this;
				}

				/** Destroys the object and gives its slot back to the pool. */
				~Object() {
					release();
				}

				//######################### ACCESSORS ##########################

				/**
				 * Gives access to the object's members.
				 * Throws std::logic_error if the Object is empty.
				 *
				 * @return  a pointer to the object, inside the pool's memory
				 */
				TType* operator->() const {
					return get();
				}

				/**
				 * Gives access to the object itself.
				 * Throws std::logic_error if the Object is empty.
				 *
				 * @return  the object, inside the pool's memory
				 */
				TType& operator*() const {
					return *get();
				}

				/**
				 * Returns the object's address.
				 * Throws std::logic_error if the Object is empty.
				 *
				 * @return  a pointer to the object, inside the pool's memory
				 */
				TType* get() const {
					if (!_storage) {
						throw std::logic_error("Pool::Object: empty object");
					}
					return _storage->slot(_index);
				}

				/** Returns whether the Object holds an object. */
				explicit operator bool() const noexcept {
					return _storage != nullptr;
				}

			private:
				//########################## HELPERS ###########################

				/** Destroys the object and frees its slot, once only. */
				void release() noexcept {
					if (_storage) {
						_storage->release(_index);
						_storage.reset();
					}
				}
		};

	private:
		//########################### STATE ############################

		/** Shared with every Object, which keeps it alive after the Pool. */
		std::shared_ptr<Storage> _storage = std::make_shared<Storage>();

	public:
		//######################## CONSTRUCTORS ########################

		/** Creates a pool with no slot: call resize() before acquire(). */
		Pool() = default;

		/** Lets go of the memory; live Objects keep it until they die. */
		~Pool() = default;

		/** Not copyable: a copy would share the slots of this pool. */
		Pool(const Pool&) = delete;
		Pool& operator=(const Pool&) = delete;

		//######################### LIFECYCLE ##########################

		/**
		 * Grows the pool so that it holds a given number of objects; a
		 * smaller or equal number does nothing, the pool never shrinks.
		 *
		 * Objects already acquired are moved to the new memory, with their
		 * move constructor if it cannot throw, otherwise with their copy
		 * constructor; their Pool::Object keep working. If anything throws,
		 * the pool is left as it was.
		 *
		 * @param numberOfObjectStored  the new capacity
		 */
		void resize(const size_t& numberOfObjectStored) {
			Storage& storage = *_storage;
			const size_t newCapacity = numberOfObjectStored;
			if (newCapacity <= storage.capacity) {
				return;
			}

			// Everything that can throw happens before the pool changes.
			std::vector<bool> newUsed = storage.used;
			newUsed.resize(newCapacity, false);
			std::vector<size_t> newFreeSlots;
			newFreeSlots.reserve(newCapacity);
			for (size_t i = newCapacity; i > 0; i--) {
				if (!newUsed[i - 1]) {
					newFreeSlots.push_back(i - 1);
				}
			}

			void* newBuffer = Storage::allocate(newCapacity);
			TType* target = static_cast<TType*>(newBuffer);
			size_t moved = 0;
			try {
				for (; moved < storage.capacity; moved++) {
					if (storage.used[moved]) {
						new (target + moved)
							TType(std::move_if_noexcept(*storage.slot(moved)));
					}
				}
			}
			catch (...) {
				for (size_t i = 0; i < moved; i++) {
					if (storage.used[i]) {
						target[i].~TType();
					}
				}
				Storage::deallocate(newBuffer);
				throw;
			}

			// Commit: nothing below can throw.
			for (size_t i = 0; i < storage.capacity; i++) {
				if (storage.used[i]) {
					storage.slot(i)->~TType();
				}
			}
			Storage::deallocate(storage.buffer);
			storage.buffer = newBuffer;
			storage.capacity = newCapacity;
			storage.used.swap(newUsed);
			storage.freeSlots.swap(newFreeSlots);
		}

		/**
		 * Builds an object in a free slot, with the given constructor
		 * arguments. Throws std::runtime_error if no slot is free; if the
		 * constructor throws, the slot stays free.
		 *
		 * @param p_args  forwarded to TType's constructor
		 * @return        the owner of the new object
		 */
		template <typename... TArgs>
		Object acquire(TArgs&&... p_args) {
			Storage& storage = *_storage;
			if (storage.freeSlots.empty()) {
				throw std::runtime_error("Pool::acquire: no free slot");
			}

			size_t index = storage.freeSlots.back();
			new (storage.slot(index)) TType(std::forward<TArgs>(p_args)...);
			storage.freeSlots.pop_back();
			storage.used[index] = true;
			return Object(_storage, index);
		}

		//######################### ACCESSORS ##########################

		/** Returns how many objects can still be acquired. */
		size_t freeCount() const {
			return _storage->freeSlots.size();
		}

		/** Returns how many objects the pool can hold in total. */
		size_t capacity() const {
			return _storage->capacity;
		}
};

#endif
