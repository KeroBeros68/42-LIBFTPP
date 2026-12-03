//##############################################################################
//#                                  INCLUDES                                  #
//##############################################################################

#include "data_buffer.hpp"

#include <stdexcept>

//##############################################################################
//#                                DATA BUFFER                                 #
//##############################################################################

//######################### ACCESSORS ##########################

std::vector<uint8_t> DataBuffer::remaining() const {
	return std::vector<uint8_t>(_buffer.begin()
		+ static_cast<std::ptrdiff_t>(_readPos), _buffer.end());
}

size_t DataBuffer::remainingSize() const {
	return _buffer.size() - _readPos;
}

void DataBuffer::loadRaw(const std::vector<uint8_t>& bytes) {
	_buffer.insert(_buffer.end(), bytes.begin(), bytes.end());
}

//####################### SERIALIZATION ########################

DataBuffer& DataBuffer::operator<<(const std::string& value) {
	uint64_t len = value.size();
	append(&len, sizeof(len));
	append(value.data(), value.size());
	return *this;
}

DataBuffer& DataBuffer::operator<<(const char* value) {
	if (value == nullptr) {
		return *this << std::string();
	}
	return *this << std::string(value);
}

DataBuffer& DataBuffer::operator>>(std::string& value) {
	uint64_t len;
	ensureReadable(sizeof(len));
	std::memcpy(&len, _buffer.data() + _readPos, sizeof(len));
	// Check the whole string before moving: a failed read changes nothing.
	if (len > remainingSize() - sizeof(len)) {
		throw std::out_of_range("DataBuffer: string longer than the data left");
	}

	const char* chars = reinterpret_cast<const char*>(_buffer.data()
		+ _readPos + sizeof(len));
	value.assign(chars, static_cast<size_t>(len));
	_readPos += sizeof(len) + static_cast<size_t>(len);
	return *this;
}

//########################## HELPERS ###########################

void DataBuffer::ensureReadable(size_t size) const {
	if (size > remainingSize()) {
		throw std::out_of_range("DataBuffer: not enough data left to read");
	}
}

void DataBuffer::append(const void* data, size_t size) {
	const uint8_t* bytes = static_cast<const uint8_t*>(data);
	_buffer.insert(_buffer.end(), bytes, bytes + size);
}
