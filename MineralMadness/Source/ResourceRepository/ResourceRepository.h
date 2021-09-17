#pragma once
#include "filesystemHelper.h"
#include "ErrorLogger.h"

class LoadableResource {
private:
	std::string m_path = "";
	time_t m_latestReadTime = 0;
	bool m_binary = false;

	virtual void _read(std::ifstream& file) = 0;
	bool isResourceOld() const;
public:
	std::string getPath() const;
	bool read(std::string path, bool binary = false);
	bool readIfOld();
};

template<typename STRUCT>
class ResourceRepository
{
private:
	bool m_binary = false;
	std::string m_path = "";
	std::vector<std::shared_ptr<STRUCT>> m_resources;

	const double m_timeReset = 1.f; // in seconds
	double m_timer = 0;

	bool loadAndAppend(std::string filename);
	int find(std::string filename);

public:
	void setPath(std::string path);

	void update(double dt);

	const std::shared_ptr<STRUCT> get(std::string filename);

	ResourceRepository(std::string path = "");
};

template<typename STRUCT>
inline bool ResourceRepository<STRUCT>::loadAndAppend(std::string filename)
{
	std::shared_ptr<STRUCT> resource = std::make_shared<STRUCT>();
	if (resource->read(m_path + filename, m_binary)) {
		m_resources.push_back(resource);
		return true;
	}
	return false;
}

template<typename STRUCT>
inline int ResourceRepository<STRUCT>::find(std::string filename)
{
	for (int i = 0; i < m_resources.size(); i++)
	{
		if (m_resources[i]->getPath() == m_path+filename)
			return i;
	}
	return -1; // didnt find
}

template<typename STRUCT>
inline void ResourceRepository<STRUCT>::setPath(std::string path)
{
	m_path = path;
}

template<typename STRUCT>
inline void ResourceRepository<STRUCT>::update(double dt)
{
	m_timer += dt;
	if (m_timer > m_timeReset) {
		m_timer -= m_timeReset;
		// check age and read if old
		for (size_t i = 0; i < m_resources.size(); i++) {
			if (m_resources[i]->readIfOld()) {
				ErrorLogger::log("Updated Resource: " + m_resources[i]->getPath());
			}
		}
	}
}

template<typename STRUCT>
inline const std::shared_ptr<STRUCT> ResourceRepository<STRUCT>::get(std::string filename)
{
	int idx = find(filename);
	if (idx != -1)
		return m_resources[idx]; // return resource
	// load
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
inline ResourceRepository<STRUCT>::ResourceRepository(std::string path)
{
	setPath(path);
}
