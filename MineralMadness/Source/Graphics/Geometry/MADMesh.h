#ifndef MADMesh_H
#define MADMesh_H

#include <DirectXMath.h>
#include <Vector>

class MADMesh
{

public: 
	struct Vertex
	{
		DirectX::XMFLOAT3 position;
		DirectX::XMFLOAT2 texCoord;
		DirectX::XMFLOAT3 normal;
	};

private: 

	std::vector<Vertex> vertices; 


public: 
	MADMesh();
	~MADMesh();

	void setVertex(Vertex vert);
	void setVertices(std::vector<Vertex> newVertices);
	std::vector<Vertex> getMesh();


};

#endif