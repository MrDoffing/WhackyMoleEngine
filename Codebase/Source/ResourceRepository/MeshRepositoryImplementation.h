#pragma once
#include "ResourceRepository.h"
#include "Mesh.h"

#define MESH_PATH "Assets/Models/"

/* 
Singelton class. 
Manages shared mesh resources.
*/
class MeshRepositoryImplementation : public ResourceRepository
{
private:
	std::shared_ptr<std::thread> m_preloadThread = nullptr;
	bool m_runPreloadThread = true;
	std::vector<std::string> m_meshList;

	void meshPreloader();

public:
	ResourcePtr loadResource(std::string path) override;

	void preloadMeshes();
	void waitForPreload();
	void abortPreload();

	MeshRepositoryImplementation();
	~MeshRepositoryImplementation();
};

