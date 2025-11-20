#include "pch.h"
#include "ResourceRepository.h"

bool ResourceRepository::loadAndAppend(std::string filename, bool asynchronous)
{
	bool success = false;
	I_ResourceRepository* ptr = this;
	std::shared_ptr<HotReloadResource> resource = std::make_shared<HotReloadResource>(ptr);
	if (resource->read(m_path + filename, asynchronous))
	{
		m_resources.push_back(resource);
		success = true;
	}
	pushToPrintQueue(resource.get());
	return success;
}

bool ResourceRepository::loadAndAppend(std::string filename, const ResourcePtr data)
{
	I_ResourceRepository* ptr = this;
	std::shared_ptr<HotReloadResource> resource = std::make_shared<HotReloadResource>(ptr);
	resource->setResource(m_path + filename, data);
	m_resources.push_back(resource);
	pushToPrintQueue(resource.get());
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

void ResourceRepository::pushToPrintQueue(HotReloadResource* resource)
{
	bool printed = resource->checkResult(); // check if already done
	if (!printed) {
		// push to queue to check later
		m_printQueue.push_back(resource);
	}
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

std::string ResourceRepository::getPath() const
{
	return m_path;
}

void ResourceRepository::setPath(std::string path)
{
	m_mutex->lock();
	m_path = path;
	m_mutex->unlock();
}

bool ResourceRepository::update(float dt)
{
	m_mutex->lock();

	// print resource result
	auto iter = m_printQueue.begin();
	while (iter != m_printQueue.end())
	{
		if ((*iter)->checkResult()) {
			iter = m_printQueue.erase(iter); // remove
		}
		else {
			iter++;
		}
	}

	// update resources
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
				pushToPrintQueue(m_resources[i].get());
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

	// set as lowercase (locale-independent to avoid Turkish locale issues)
	toLowerInvariant(filename);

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
			ErrorLogger::logError("ResourceRepository failed to load resource: " + filename);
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

	// set as lowercase (locale-independent to avoid Turkish locale issues)
	toLowerInvariant(name);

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
			ErrorLogger::logError("ResourceRepository failed to create resource: " + name);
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
