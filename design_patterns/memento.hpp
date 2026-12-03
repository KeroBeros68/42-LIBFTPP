#ifndef LIBFTPP_MEMENTO_HPP
# define LIBFTPP_MEMENTO_HPP

//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

# include "../data_structures/data_buffer.hpp"

//##############################################################################
//#                                  MEMENTO                                   #
//##############################################################################

/**
 * Base class of objects whose state can be saved and restored.
 *
 * A saveable class inherits from Memento and overrides two private
 * methods: _saveToSnapshot() writes its data into a Snapshot, and
 * _loadFromSnapshot() reads it back in the same order. save() and load()
 * call them; being virtual, they may stay private in the derived class.
 */
class Memento {
	public:
		//########################### TYPES ############################

		/**
		 * Saved state of an object: values written with << and read back,
		 * in the same order, with >>.
		 */
		class Snapshot {
			private:
				//########################### STATE ############################

				DataBuffer _buffer;

			public:
				//############################# IO #############################

				/**
				 * Appends a value to the snapshot.
				 *
				 * @param value  anything a DataBuffer accepts
				 * @return       the snapshot, to chain writes
				 */
				template <typename T>
				Snapshot& operator<<(const T& value) {
					_buffer << value;
					return *this;
				}

				/**
				 * Reads the next value of the snapshot.
				 * Throws std::out_of_range if no value is left to read.
				 *
				 * @param value  receives the value
				 * @return       the snapshot, to chain reads
				 */
				template <typename T>
				Snapshot& operator>>(T& value) {
					_buffer >> value;
					return *this;
				}
		};

		//######################## CONSTRUCTORS ########################

		/** Allows deleting a saveable object through a Memento pointer. */
		virtual ~Memento() = default;

		//######################### SNAPSHOTS ##########################

		/**
		 * Saves the current state of the object.
		 *
		 * @return  a snapshot to give to load() later
		 */
		Snapshot save() const;

		/**
		 * Restores a state saved by save(). The snapshot is not consumed:
		 * the same one can be loaded several times.
		 *
		 * @param state  the state to restore
		 */
		void load(const Memento::Snapshot& state);

	private:
		//########################## HELPERS ###########################

		/**
		 * Writes the data to save into the snapshot.
		 *
		 * @param snapshot  receives the data
		 */
		virtual void _saveToSnapshot(Memento::Snapshot& snapshot) const = 0;

		/**
		 * Reads the data back, in the order _saveToSnapshot() wrote it.
		 *
		 * @param snapshot  a copy of the saved state
		 */
		virtual void _loadFromSnapshot(Memento::Snapshot& snapshot) = 0;
};

#endif
