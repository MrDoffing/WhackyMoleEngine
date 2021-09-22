#ifndef XMMesh_H
#define XMMesh_H
#include <PipelineState.h>

class XMMesh
{
public: 
	struct Vertex
	{
		DirectX::XMFLOAT3 position;
		DirectX::XMFLOAT2 texCoord;
		DirectX::XMFLOAT3 normal;
	};

private: 

	std::vector<Vertex> vertices; //For debugging
	// Graphics
	std::vector<std::shared_ptr< PipelineInstance>> m_pipelineInstances;
	VertexBuffer<Vertex> m_vertexBuffer;

	std::vector<DirectX::XMFLOAT4> materials;


public: 
	XMMesh();
	~XMMesh();

	void setVertex(Vertex vert);
	void setVertices(std::vector<Vertex> newVertices);
	std::vector<Vertex> getVertices();

	void setMatertial(DirectX::XMFLOAT4 material);
	std::vector<DirectX::XMFLOAT4> getMaterials();

	void fillPipelineInstances();
	std::shared_ptr<PipelineInstance>  getPipelineInstance(int i);
};

#endif