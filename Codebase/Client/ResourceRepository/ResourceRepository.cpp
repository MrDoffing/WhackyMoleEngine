#include "pch.h"
#include "ResourceRepository.h"

time_t LoadableResource::getAge() const
{
	return m_latestReadTime;
}

std::string LoadableResource::getPath() const
{
	return m_path;
}

bool LoadableResource::read(std::string path)
{
	if (_read(path))
	{
		m_path = path;
		m_latestReadTime = readAgeOfFile(path);
		return true;
	}
	return false;
}

bool LoadableResource::readIfOld()
{
	if (isResourceOld(m_path, m_latestReadTime))
		return read(m_path);
	else
		return false;
}

bool LoadableResource::isResourceOld(std::string path, time_t latestReadTime) const
{
	time_t currAge = readAgeOfFile(path);
	if (currAge != 0)
		return currAge > latestReadTime;
	return false;
}

time_t LoadableResource::readAgeOfFile(std::string path) const
{
	struct stat desc;
	if (SimpleFilesystem::getFileDesc(path, desc))
		return desc.st_mtime;
	return time_t(0);
}

time_t LoadableResource::readAgeOfFile() const
{
	return readAgeOfFile(m_path);
}
