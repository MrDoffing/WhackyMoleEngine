#pragma once
#include <PipelineState.h>

/* Container for all mesh related data and buffers */
class Mesh
{
public: 
	/* Vertex buffer used in shaders */
	struct Vertex
	{
		float3 position;
		float2 texCoord;
		float3 normal;
	};
	/* Material vertex buffer used in shaders */
	struct Material
	{
		float4 color;
		float4 specular;
	};

private: 
	VertexBuffer<Vertex> m_vertexBuffer;
	VertexBuffer<Material> m_materialsVertexBuffer;
	DirectX::BoundingBox m_boundingBox;
	std::vector<float3> temp;

private:
	static DirectX::BoundingBox calcBoundingBox(const std::vector<Mesh::Vertex>& points);

public: 
	DirectX::BoundingBox getLocalBoundingBox() const;

	void setupBoundingBox();

	/* Appends vertex data point to vertex list */
	void addVertex(const Vertex& vert);
	/* Appends material data point to material vertex list */
	void addMatertial(const Mesh::Material& material);

	/* Clears all data and resources */
	void clear();

	/* Fills pipeline instance with mesh buffers */
	void fillPipelineInstance(PipelineInstance& instance);
	void fillPipelineInstance(PipelineInstancingInstance& instance);

	/* Update all buffers */
	void updateBuffers();
	std::vector<float3> getVertexPosition();

	Mesh();
	~Mesh();
};