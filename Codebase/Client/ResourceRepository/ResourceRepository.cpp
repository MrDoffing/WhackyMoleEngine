#include "pch.h"
#include "ResourceRepository.h"

bool ResourceRepository::loadAndAppend(std::string filename, bool asynchronous)
{
	I_ResourceRepository* ptr = this;
	std::shared_ptr<HotReloadResource> resource = std::make_shared<HotReloadResource>(ptr);
	if (resource->read(m_path + filename, asynchronous))
	{
		m_resources.push_back(resource);
		ErrorLogger::log("Loaded Resource(" + m_resourceName + "): " + resource->getPath());
		return true;
	}
	return false;
}

bool ResourceRepository::loadAndAppend(std::string filename, const ResourcePtr data)
{
	I_ResourceRepository* ptr = this;
	std::shared_ptr<HotReloadResource> resource = std::make_shared<HotReloadResource>(ptr);
	resource->setResource(m_path + filename, data);
	m_resources.push_back(resource);
	ErrorLogger::log("Loaded Resource(" + m_resourceName + "): " + resource->getPath());
	return true;
}

int ResourceRepository::find(std::string filename)
{
	for (int i = 0; i < m_resources.size(); i++)
	{
		if (m_resources[i]->getPath() == m_path + filename)
			return i;
	}
	return -1; // didnt find resource
}

time_t ResourceRepository::readAgeOfFile(std::string path) const
{
	struct stat desc;
	if (SimpleFilesystem::getFileDesc(path, desc))
		return desc.st_mtime;
	return time_t(0);
}

std::string ResourceRepository::getResourceName() const
{
	return m_resourceName;
}

void ResourceRepository::setPath(std::string path)
{
	m_mutex->lock();
	m_path = path;
	m_mutex->unlock();
}

bool ResourceRepository::update(double dt)
{
	m_mutex->lock();
	bool anyUpdates = false;

	m_timer += dt;
	if (m_timer > m_timeReset)
	{
		m_timer -= m_timeReset;
		// check age and read if old
		for (size_t i = 0; i < m_resources.size(); i++)
		{
			if (m_resources[i]->readIfOld())
			{
				ErrorLogger::log("Updated Resource(" + m_resourceName + "): " + m_resources[i]->getPath());
				anyUpdates = true;
			}
		}
	}
	m_mutex->unlock();
	return anyUpdates;
}

I_Resource* ResourceRepository::get(std::string filename, bool asynchronous)
{
	I_Resource* resourceOut;
	m_mutex->lock();

	// set as lowercase
	for (char& c : filename)
		c = ::tolower(c);

	// find resource
	int idx = find(filename);
	if (idx != -1)
		resourceOut = m_resources[idx].get(); // return found resource
	else {
		// Resource doesn't exists in repository.
		// Load and add resource.
		if (loadAndAppend(filename, asynchronous))
		{
			// success
			resourceOut = m_resources.back().get(); // return resource
		}
		else
		{
			// failure
			resourceOut = nullptr; // return nullptr
		}
	}
	m_mutex->unlock();
	return resourceOut;
}

I_Resource* ResourceRepository::create(std::string name, const ResourcePtr data)
{
	I_Resource* resourceOut;
	m_mutex->lock();

	// set as lowercase
	for (char& c : name)
		c = ::tolower(c);

	// find resource
	int idx = find(name);
	if (idx != -1) {
		resourceOut = m_resources[idx].get(); // return found resource
	}
	else {
		// Resource doesn't exists in repository.
		// Load and add resource.
		if (loadAndAppend(name, data))
		{
			// success
			resourceOut = m_resources.back().get(); // return resource
		}
		else
		{
			// failure
			resourceOut = nullptr; // return nullptr
		}
	}
	m_mutex->unlock();
	return resourceOut;
}

ResourceRepository::ResourceRepository(std::string resourceName, std::string path)
{
	m_mutex = std::make_shared<std::mutex>();
	m_resourceName = resourceName;
	setPath(path);
}
