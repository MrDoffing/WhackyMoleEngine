#include "pch.h"
#include "MeshRepository.h"

MeshRepository MeshRepository::m_this;

bool MeshResource::_read(std::string path)
{
	if (FbxLoader::load(*mesh.get(), path)) 
	{
		mesh->updateBuffers();
		return true;
	}
	return false;
}

MeshRepository* MeshRepository::getInstance()
{
	return &m_this;
}

MeshRepository::MeshRepository() : ResourceRepository<MeshResource>(MESH_PATH)
{
}
