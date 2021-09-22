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

	struct Material
	{
		DirectX::XMFLOAT4 color;
		DirectX::XMFLOAT3 specular;
	};

private: 

	std::vector<Vertex> m_vertices; //For debugging
	// Graphics
	std::vector<std::shared_ptr< PipelineInstance>> m_pipelineInstances;
	VertexBuffer<Vertex> m_vertexBuffer;

	std::vector<DirectX::XMFLOAT4> m_materials;
	VertexBuffer<DirectX::XMFLOAT4> m_materialsVertexBuffer;

	/*std::vector<Material> m_materials;
	VertexBuffer<Material> m_materialsVertexBuffer;*/


public: 
	XMMesh();
	~XMMesh();

	void setVertex(Vertex vert);
	void setVertices(std::vector<Vertex> newVertices);
	std::vector<Vertex> getVertices();

	void setMatertial(DirectX::XMFLOAT4 material);
	std::vector<DirectX::XMFLOAT4> getMaterials();

	void setSpecular(DirectX::XMFLOAT3 specular);

	void fillPipelineInstances();
	std::shared_ptr<PipelineInstance>  getPipelineInstance(int i);
};

#endif