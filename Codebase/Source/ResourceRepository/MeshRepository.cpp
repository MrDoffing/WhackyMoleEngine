#include "pch.h"
#include "MeshRepository.h"
#include "MeshRepositoryImplementation.h"

namespace MeshRepository
{
	MeshRepositoryImplementation g_repository;
	Repository<Mesh> g_repository_wrapper = Repository<Mesh>(&g_repository);
	Repository<Mesh>* getInstance()
	{
		return &g_repository_wrapper;
	}

	void preloadMeshes()
	{
		//g_repository.preloadMeshes(); // DEBUG. Readd when done debugging
	}

	void waitForPreload()
	{
		g_repository.waitForPreload();
	}

	void abortPreload()
	{
		g_repository.abortPreload();
	}
}