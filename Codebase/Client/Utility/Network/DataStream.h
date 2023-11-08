#pragma once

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

	void append(const void* data, std::size_t sizeInBytes);
	void clear();

	template<typename STRUCT>
	DataStream& operator<<(const STRUCT& val);
	template<typename STRUCT>
	DataStream& operator>>(STRUCT& val);

	DataStream& operator<<(const std::string& val);
	DataStream& operator>>(std::string& val);
	DataStream& operator<<(const std::wstring& val);
	DataStream& operator>>(std::wstring& val);

};

template<typename STRUCT>
inline DataStream& DataStream::operator<<(const STRUCT& val)
{
	append(&val, sizeof(val));
	return *this;
}

template<typename STRUCT>
inline DataStream& DataStream::operator>>(STRUCT& val)
{
	size_t readCount = sizeof(STRUCT);
	assertReadSize(readCount);
	memcpy(&val, m_bytes.data() + m_readLoc, readCount);
	m_readLoc += readCount;
	return *this;
}