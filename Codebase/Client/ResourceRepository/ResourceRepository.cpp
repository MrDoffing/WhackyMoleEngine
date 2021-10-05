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
		struct stat desc;
		if (SimpleFilesystem::getFileDesc(m_path, desc))
			m_latestReadTime = desc.st_mtime;
		return true;
	}
	return false;
}

bool LoadableResource::readIfOld()
{
	if (isResourceOld())
		return read(m_path);
	else
		return false;
}

bool LoadableResource::isResourceOld() const
{
	struct stat desc;
	if (SimpleFilesystem::getFileDesc(m_path, desc))
	{
		return desc.st_mtime > m_latestReadTime;
	}
	return false;
}
