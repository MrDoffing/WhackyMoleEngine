#include "pch.h"
#include "MeshRepository.h"

MeshRepository MeshRepository::m_this;

bool MeshResource::_read(std::string path)
{
	return FbxLoader::load(*mesh.get(), path);
}

MeshRepository* MeshRepository::getInstance()
{
	return &m_this;
}

MeshRepository::MeshRepository() : ResourceRepository<MeshResource>("Mesh", MESH_PATH)
{
}
