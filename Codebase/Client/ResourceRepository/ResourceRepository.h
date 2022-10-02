#pragma once
#include "filesystemHelper.h"
#include "ErrorLogger.h"

class LoadableResource {
private:
	std::string m_path = "";
	time_t m_latestReadTime = 0;
protected:
	virtual bool _read(std::string path) = 0;
	virtual bool isResourceOld(std::string path, time_t latestReadTime) const;
	virtual time_t readAgeOfFile(std::string path) const;
public:
	time_t readAgeOfFile() const;
	time_t getAge() const;
	std::string getPath() const;
	bool read(std::string path);
	bool readIfOld();
};

template<typename STRUCT>
class ResourceRepository
{
private:
	std::string m_resourceName = "";
	std::string m_path = ""; // path (excluding filename)
	std::vector<std::shared_ptr<STRUCT>> m_resources;

	const double m_timeReset = 1.f; // in seconds
	double m_timer = 0;

	/* Reads resource and adds to repository */
	bool loadAndAppend(std::string filename);
	/* searches for filename in repository. Returns index of resource if found or -1 wasn't. */
	int find(std::string filename);

public:
	/* Set base path of resource */
	void setPath(std::string path);

	/* Update repository. Checks age of resources and reads resources if updated. */
	bool update(double dt);

	/* Get resource as reference */
	const std::shared_ptr<STRUCT> get(std::string filename);

	ResourceRepository(std::string resourceName, std::string path = "");
};

template<typename STRUCT>
inline bool ResourceRepository<STRUCT>::loadAndAppend(std::string filename)
{
	std::shared_ptr<STRUCT> resource = std::make_shared<STRUCT>();
	if (resource->read(m_path + filename))
	{
		m_resources.push_back(resource);
		ErrorLogger::log("Loaded Resource(" + m_resourceName + "): " + resource->getPath());
		return true;
	}
	return false;
}

template<typename STRUCT>
inline int ResourceRepository<STRUCT>::find(std::string filename)
{
	for (int i = 0; i < m_resources.size(); i++)
	{
		if (m_resources[i]->getPath() == m_path + filename)
			return i;
	}
	return -1; // didnt find resource
}

template<typename STRUCT>
inline void ResourceRepository<STRUCT>::setPath(std::string path)
{
	m_path = path;
}

template<typename STRUCT>
inline bool ResourceRepository<STRUCT>::update(double dt)
{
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
	return anyUpdates;
}

template<typename STRUCT>
inline const std::shared_ptr<STRUCT> ResourceRepository<STRUCT>::get(std::string filename)
{
	// set as lowercase
	for (char& c : filename)
		c = ::tolower(c);
	
	// find resource
	int idx = find(filename);
	if (idx != -1)
		return m_resources[idx]; // return found resource
	// Resource doesn't exists in repository.
	// Load and add resource.
	if (loadAndAppend(filename))
	{
		// success
		return m_resources.back(); // return resource
	}
	else
	{
		// failure
		return std::shared_ptr<STRUCT>(); // return nullptr
	}
}

template<typename STRUCT>
inline ResourceRepository<STRUCT>::ResourceRepository(std::string resourceName, std::string path)
{
	m_resourceName = resourceName;
	setPath(path);
}
