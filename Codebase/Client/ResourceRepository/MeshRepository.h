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

	std::shared_ptr<std::thread> m_preloadThread1 = nullptr;
	std::shared_ptr<std::thread> m_preloadThread2 = nullptr;
	std::shared_ptr<std::thread> m_preloadThread3 = nullptr;
	std::shared_ptr<std::thread> m_preloadThread4 = nullptr;
	std::shared_ptr<std::thread> m_preloadThread5 = nullptr;

	MeshRepository();

	void meshPreloader1();
	void meshPreloader2();
	void meshPreloader3();
	void meshPreloader4();
	void meshPreloader5();

public:
	static MeshRepository* getInstance();

	void preloadMeshes();
	void waitForPreload();
	void abortPreload();

	std::mutex m_loadMutex;
};

