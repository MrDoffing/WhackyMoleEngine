#include "pch.h"
#include "DataStream.h"

void DataStream::assertReadSize(size_t bytes) const
{
	size_t remainingBytes = m_bytes.size() - m_readLoc;
	bool assertCheck = (bytes <= remainingBytes && bytes > 0);
	assert(assertCheck);
	if (!assertCheck) {
		ErrorLogger::logError("Assert failed! Read more than capacity!");
		throw std::exception("Read more than DataStream capacity!");
	}
}

const byte* DataStream::getDataPtr() const
{
    return m_bytes.data();
}

size_t DataStream::getDataSize() const
{
    return m_bytes.size();
}

size_t DataStream::getReadCount() const
{
    return m_readLoc;
}

void DataStream::append(const void* data, std::size_t sizeInBytes)
{
    if (data == nullptr || sizeInBytes == 0) {
        ErrorLogger::logError("Cannot append null data!");
        return;
    }

    size_t offset = m_bytes.size();
    m_bytes.resize(m_bytes.size() + sizeInBytes);
    memcpy(m_bytes.data() + offset, data, sizeInBytes);
}

void DataStream::extract(void* data, std::size_t sizeInBytes)
{
    size_t readCount = sizeInBytes;
    assertReadSize(readCount);
    memcpy(data, m_bytes.data() + m_readLoc, readCount);
    m_readLoc += readCount;
}

void DataStream::clear()
{
    m_bytes.clear();
    m_readLoc = 0;
}

bool DataStream::empty() const
{
    return m_bytes.size() == 0;
}

DataStream& DataStream::operator<<(const bool& val)
{
    BYTE b = (BYTE)val;
    append<BYTE>(val);
    return *this;
}

DataStream& DataStream::operator>>(bool& val)
{
    BYTE b;
    extract<BYTE>(b);
    val = (bool)b;
    return *this;
}

DataStream& DataStream::operator<<(const std::string& val)
{
    size_t count = val.length();
    append<size_t>(count);
    append(val.c_str(), count * sizeof(char));
    return *this;
}

DataStream& DataStream::operator>>(std::string& val)
{
    size_t count = 0;
    extract<size_t>(count);
    size_t bytes = count * sizeof(char);
    assertReadSize(bytes);
    val.clear();
    const char* d = (char*)(m_bytes.data() + m_readLoc);
    m_readLoc += bytes;
    val.append(d, count);
    return *this;
}

DataStream& DataStream::operator<<(const std::wstring& val)
{
    size_t count = val.length();
    append<size_t>(count);
    append(val.c_str(), count * sizeof(wchar_t));
    return *this;
}

DataStream& DataStream::operator>>(std::wstring& val)
{
    size_t count = 0;
    extract<size_t>(count);
    size_t bytes = count * sizeof(wchar_t);
    assertReadSize(bytes);
    val.clear();
    const wchar_t* d = (wchar_t*)(m_bytes.data() + m_readLoc);
    m_readLoc += bytes;
    val.append(d, count);
    return *this;
}
