#pragma once

// -----------------------------------------------------------------
// pragma method to add stream overloads (<< and >>) for basic types.
#define StreamOverload(BASIC_TYPE) \
DataStream& operator<<(const BASIC_TYPE& val) { append(val); return *this; } \
DataStream& operator>>(BASIC_TYPE& val) { extract(val); return *this; }
// -----------------------------------------------------------------

/*
* Purpose: Serialize and deserialize data.
*/
class DataStream {
private:
	std::vector<byte> m_bytes;
	uint64_t m_readLoc = 0;

	void assertReadSize(size_t bytes) const;

public:
	const byte* getDataPtr() const;
	size_t getDataSize() const;
	size_t getReadCount() const;

	// Writes raw memory layout into byte stream.
	// Please be cautious of c++ memory alignment! (memory might not be linear)
	template<typename STRUCT>
	void append(const STRUCT& val);
	// Writes raw memory layout into byte stream.
	// Please be cautious of c++ memory alignment! (memory might not be linear)
	void append(const void* data, std::size_t sizeInBytes);
	// Reads raw memory layout into byte stream.
	// Please be cautious of c++ memory alignment! (memory might not be linear)
	template<typename STRUCT>
	void extract(STRUCT& val);
	// Reads raw memory layout into byte stream.
	// Please be cautious of c++ memory alignment! (memory might not be linear)
	void extract(void* data, std::size_t sizeInBytes);
	void clear();
	bool empty() const;

	// Stream overloads for basic types
	StreamOverload(double)
	StreamOverload(float)
	//StreamOverload(bool) // I dont trust boolean. Created manual stream overload instead.
	StreamOverload(unsigned char)
	StreamOverload(signed char)
	StreamOverload(wchar_t)
	StreamOverload(unsigned long long int)
	StreamOverload(signed long long int)
	StreamOverload(unsigned long int)
	StreamOverload(signed long int)
	StreamOverload(unsigned int)
	StreamOverload(signed int)
	StreamOverload(unsigned short int)
	StreamOverload(signed short int)
	// Bool
	DataStream& operator<<(const bool& val);
	DataStream& operator>>(bool& val);
	// String
	DataStream& operator<<(const std::string& val);
	DataStream& operator>>(std::string& val);
	// wstring
	DataStream& operator<<(const std::wstring& val);
	DataStream& operator>>(std::wstring& val);

};

template<typename STRUCT>
inline void DataStream::append(const STRUCT& val)
{
	append((void*) & val, sizeof(val));
}

template<typename STRUCT>
inline void DataStream::extract(STRUCT& val)
{
	extract(static_cast<void*>(&val), sizeof(STRUCT));
}

//Helper for Enums
template<typename ENUM>
inline DataStream& operator <<(DataStream& packet, ENUM& data)
	requires std::is_enum_v<ENUM>
{
	packet << xtd::to_underlying(data);
	return packet;
}
template<typename ENUM>
inline DataStream& operator >>(DataStream& packet, ENUM& data)
	requires std::is_enum_v<ENUM>
{
	std::underlying_type_t<ENUM> rawData;
	packet >> rawData;
	data = static_cast<ENUM>(rawData);
	return packet;
}