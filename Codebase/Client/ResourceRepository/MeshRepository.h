#pragma once
#include "ResourceRepository.h"
#include "FbxLoader.h"

#define MESH_PATH "Resources/Models/"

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

	MeshRepository();

public:
	static MeshRepository* getInstance();

};

