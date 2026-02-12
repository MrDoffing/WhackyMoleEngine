#pragma once
#include <PipelineState.h>
#include "CullingTrees.h"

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
		float roughness = 0.f;
		float metallicness = 0.f;
		float4 emission;
	};
	/* Set of vertices that forms a triangle */
	struct Triangle {
		Vertex points[3];
		/* returns the plane normal of the triangle */
		float3 calcFlatNormal() const 
		{
			float3 normal = (points[1].position - points[0].position).Cross(points[2].position - points[0].position);
			normal.Normalize();
			return normal;
		}
	};

private:
	Octree<Triangle> m_collisionMesh; // used for ray casting

	VertexBuffer<Vertex> m_vertexBuffer;
	VertexBuffer<Material> m_materialsVertexBuffer;
	std::vector<Material> m_materials; // material data
	DirectX::BoundingBox m_boundingBox;

	std::vector<std::vector<int>> m_bufferIndexToControllPointIndex;

private:
	static DirectX::BoundingBox calcBoundingBox(const std::vector<Mesh::Vertex>& points);
	static void fillOctree(Octree<Triangle>& octree, std::vector<Vertex>& vertices);

	static float3 RandomPointOnTriangle(float3 p1, float3 p2, float3 p3);

	/* Calculates and sets boundingbox from vertex data */
	void setupBoundingBox();
	/* initialize octree with vertex data */
	void setupTriangleOctree();

public:
	int  getVertexBufferSize();
	void setControllPointMapping(int controllPointIndex, int bufferIndex);
	std::vector<int>& getControllPointMapping(int controllPointindex);
	void setMappingSize(int size);
	int getMappingSize();
	DirectX::BoundingBox getLocalBoundingBox() const;
	std::vector<float3> getVertexPositions();
	Octree<Triangle>& getMeshOctree();
	bool getRandomPointOnMesh(float3& position, float3& normal) const;
	VertexBuffer<Mesh::Material>& getMaterialVertexBuffer();
	VertexBuffer<Mesh::Vertex>& getVertexBuffer();
	std::vector<Material>& getMeshMaterials();

	/* Appends vertex data point to vertex list */
	void addVertex(const Vertex& vert);
	void setVertices(const std::vector<Vertex>& vertices);
	/* Appends material data point to material vertex list */
	void addVertexMatertial(const Mesh::Material& material);
	void setVertexMaterials(const std::vector<Mesh::Material>& materials);
	/* Appends material data */
	void addMatertial(const Mesh::Material& material);
	void setMaterials(const std::vector<Mesh::Material>& materials);
	/* Initilizes mesh structure from vertex data */
	virtual void setupFromData();

	/* Fills pipeline instance with mesh buffers */
	void fillPipelineInstance(PipelineInstance& instance) const;
	void fillPipelineInstance(PipelineInstancingInstance& instance) const;

	/*
	Raycast against triangle mesh (local space).
	Returns true if ray collided with any triangles.
	Parameter 'distance' defines the ray length and will also be overwritten by the rays collision distance.
	Parameters 'intersectionPosition' and 'intersectionNormal' will be overwritten by the rays intersection point and normal of collision surface.
	*/
	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);

	/* Update all buffers */
	void updateBuffers();

	/* Clears all data and resources */
	void clear();

	Mesh();
	~Mesh();
};