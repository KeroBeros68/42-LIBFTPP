//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

#include "memento.hpp"

//##############################################################################
//#                                  MEMENTO                                   #
//##############################################################################

//######################### SNAPSHOTS ##########################

Memento::Snapshot Memento::save() const {
	Snapshot snapshot;
	_saveToSnapshot(snapshot);
	return snapshot;
}

void Memento::load(const Memento::Snapshot& state) {
	// Read from a copy, so that the caller's snapshot can be loaded again.
	Snapshot copy = state;
	_loadFromSnapshot(copy);
}
