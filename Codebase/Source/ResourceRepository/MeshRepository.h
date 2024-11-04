#pragma once
#include "RepositoryInterfaces.h"
#include "Mesh.h"

namespace MeshRepository {
	Repository<Mesh>* getInstance();
	void preloadMeshes();
	void waitForPreload();
	void abortPreload();
}