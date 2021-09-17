#include "pch.h"
#include "ResourceRepository.h"

std::string LoadableResource::getPath() const
{
	return m_path;
}

bool LoadableResource::read(std::string path, bool binary)
{
	std::ifstream file;
	if (binary)
		file.open(path, std::ios::binary); // binary
	else
		file.open(path); // text

	if (file.is_open()) {
		m_path = path;
		m_binary = binary;
		struct stat desc;
		if (SimpleFilesystem::getFileDesc(m_path, desc))
			m_latestReadTime = desc.st_mtime;

		_read(file);
		file.close();
		return true;
	}
	return false;
}

bool LoadableResource::readIfOld()
{
	if (isResourceOld())
		return read(m_path, m_binary);
	else
		return false;
}

bool LoadableResource::isResourceOld() const
{
	struct stat desc;
	if (SimpleFilesystem::getFileDesc(m_path, desc)) {
		return desc.st_mtime > m_latestReadTime;
	}
	return false;
}
