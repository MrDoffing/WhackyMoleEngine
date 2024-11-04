#pragma once
#include "RepositoryInterfaces.h"
#include "filesystemHelper.h"
#include "ErrorLogger.h"
#include "ThreadedResource.h"
#include "HotReloadResource.h"

class ResourceRepository : public I_ResourceRepository
{
private:
	std::string m_resourceName = "";
	std::string m_path = ""; // path (excluding filename)
	std::vector<std::shared_ptr<HotReloadResource>> m_resources;
	std::list<HotReloadResource*> m_printQueue;
	std::shared_ptr<std::mutex> m_mutex;

	const double m_timeReset = 1.f; // in seconds
	double m_timer = 0;

	/* Reads resource and adds to repository */
	bool loadAndAppend(std::string filename, bool asynchronous);
	bool loadAndAppend(std::string filename, const ResourcePtr data);
	/* searches for filename in repository. Returns index of resource if found or -1 wasn't. */
	int find(std::string filename);

	void pushToPrintQueue(HotReloadResource* resource);

protected:
	virtual time_t readAgeOfFile(std::string path) const override;

public:
	virtual ResourcePtr loadResource(std::string path) override = 0;

	std::string getResourceName() const override;

	/* Set base path of resource */
	void setPath(std::string path) override;
	std::string getPath() const override;

	/* Update repository. Checks age of resources and reads resources if updated. */
	bool update(double dt) override;

	/* Get resource as reference */
	I_Resource* get(std::string filename, bool asynchronous = false) override;

	I_Resource* create(std::string name, const ResourcePtr data) override;

	ResourceRepository(std::string resourceName, std::string path = "");
};