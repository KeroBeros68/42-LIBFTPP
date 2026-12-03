//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

#include "message.hpp"

#include <stdexcept>

//##############################################################################
//#                                  MESSAGE                                   #
//##############################################################################

//######################## CONSTRUCTORS ########################

Message::Message(Type type) : _type{type} {}

//######################### ACCESSORS ##########################

Message::Type Message::type() const {
	return _type;
}

//####################### SERIALIZATION ########################

std::vector<uint8_t> Message::toBytes() const {
	DataBuffer wire;
	wire << _type;
	wire.loadRaw(_data.remaining());
	return wire.remaining();
}

Message Message::fromBytes(const std::vector<uint8_t>& bytes) {
	if (bytes.size() < sizeof(Type)) {
		throw std::runtime_error("Message::fromBytes: too few bytes");
	}

	DataBuffer wire;
	wire.loadRaw(bytes);
	Type type;
	wire >> type;
	Message msg(type);
	msg._data.loadRaw(wire.remaining());
	return msg;
}
