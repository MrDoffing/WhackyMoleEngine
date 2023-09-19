#pragma once
#include "ResourceRepository.h"
#include "FbxLoader.h"

#define MESH_PATH "Assets/Models/"

/* Container for holding and reading shared mesh resources */
class MeshResource : public LoadableResource 
{
public:
	std::shared_ptr<Mesh> mesh = std::make_shared<Mesh>();

	bool _read(std::string path) override;
};

/* 
Singelton class. 
Manages shared mesh resources.
*/
class MeshRepository : public ResourceRepository<MeshResource>
{
private:
	static MeshRepository m_this;

	std::mutex m_loadMutex;
	std::shared_ptr<std::thread> m_preloadThread = nullptr;
	bool m_runPreloadThread = true;

	MeshRepository();
	~MeshRepository();

	void meshPreloader();

public:
	static MeshRepository* getInstance();

	void lock();
	void unlock();
	void preloadMeshes();
	void waitForPreload();
	void abortPreload();
};

