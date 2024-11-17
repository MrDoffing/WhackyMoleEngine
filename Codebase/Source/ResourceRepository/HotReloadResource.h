#pragma once
#include "RepositoryInterfaces.h"
#include "ThreadedResource.h"

class ResourceItem : public ThreadedResourceItem
{
public:
	ResourcePtr m_data = nullptr; //owner
	bool m_success = false;

	void onLoad() override { }

	ResourceItem(std::string path, I_ResourceRepository* repositoryPtr) {
		m_data = repositoryPtr->loadResource(path);
		m_success = (m_data != nullptr);
	}
	ResourceItem(const ResourcePtr data) {
		m_data = data;
		m_success = true;
	}
	~ResourceItem() {
		if (m_data)
			delete m_data;
	}
};

class HotReloadResource : public I_Resource {
private:
	I_ResourceRepository* m_repositoryPtr;
	std::string m_path = "";
	time_t m_latestReadTime = 0;
	ThreadedResource<ResourceItem> m_resource;
	bool m_latestCall_isAsynchronous = false; // Hotreloading will use the first load call to determine if to load the resource asynchronous or synchronous.
protected:
	bool isResourceOld(std::string path, time_t latestReadTime) const {
		time_t currAge = m_repositoryPtr->readAgeOfFile(path);
		if (currAge != 0)
			return currAge > latestReadTime;
		return false;
	}
public:
	/* I_Resource Interface */
	ResourcePtr get() override { return m_resource->m_data; }
	ResourcePtr get() const override { return m_resource->m_data; }
	bool isLoaded() const override { return m_resource.isLoaded() && m_resource->m_success; }
	time_t getAge() const override { return m_latestReadTime; }
	std::string getPath() const override { return m_path; }

	/* HotReloadResource Methods */
	time_t readAgeOfFile() const {
		return m_repositoryPtr->readAgeOfFile(m_path);
	}
	bool read(std::string path, bool asynchronous) {
		m_latestCall_isAsynchronous = asynchronous; // remember call and reuse for hotreloading
		if (asynchronous) {
			m_resource.load(path, m_repositoryPtr);
		}
		else {
			m_resource.loadSynchronous(path, m_repositoryPtr);
		}
		m_path = path;
		m_latestReadTime = readAgeOfFile();

		return true;
	}
	void setResource(std::string path, const ResourcePtr resource) {
		m_resource.loadSynchronous(resource);
		m_path = path;
		m_latestReadTime = 0;
	}
	bool readIfOld() {
		if (isResourceOld(m_path, m_latestReadTime))
			return read(m_path, m_latestCall_isAsynchronous);
		else
			return false;
	}
	bool checkResult() {
		if (!m_resource.isEmpty() && m_resource.isLoaded()) {
			if (m_resource->m_success)
				ErrorLogger::log("Loaded Resource(" + m_repositoryPtr->getResourceName() + "): " + m_path);
			else
				ErrorLogger::logError("Failed Loading Resource(" + m_repositoryPtr->getResourceName() + "): " + m_path);
			return true;
		}
		return false;
	}
	HotReloadResource(I_ResourceRepository* repositoryPtr) : m_repositoryPtr(repositoryPtr) {}
};
