#include "pch.h"
#include "Mesh.h"

Mesh::Mesh()
{
}

Mesh::~Mesh()
{
}

DirectX::BoundingBox Mesh::calcBoundingBox(const std::vector<Mesh::Vertex>& vertices)
{
	float3 pmin, pmax;
	for (size_t i = 0; i < vertices.size(); i++)
	{
		if (i == 0)
		{
			pmin = vertices[i].position;
			pmax = vertices[i].position;
		}
		else
		{
			pmin.x = min(pmin.x, vertices[i].position.x);
			pmin.y = min(pmin.y, vertices[i].position.y);
			pmin.z = min(pmin.z, vertices[i].position.z);

			pmax.x = max(pmax.x, vertices[i].position.x);
			pmax.y = max(pmax.y, vertices[i].position.y);
			pmax.z = max(pmax.z, vertices[i].position.z);
		}
	}
	DirectX::BoundingBox bb;
	DirectX::BoundingBox::CreateFromPoints(bb, pmin, pmax);
	return bb;
}

void Mesh::fillOctree(Octree<Triangle>& octree, std::vector<Vertex>& vertices)
{
	DirectX::BoundingBox meshBoundingBox = calcBoundingBox(vertices);

	octree.reset();
	size_t triangleCount = vertices.size() / 3;
	octree.initilize(meshBoundingBox, 3, 6, triangleCount);
	for (size_t i = 0; i < triangleCount; i++)
	{
		size_t idx = i * 3;
		// create triangle
		Triangle triangle;
		triangle.points[0] = vertices[idx + 0];
		triangle.points[1] = vertices[idx + 1];
		triangle.points[2] = vertices[idx + 2];
		// calc bounding points
		float3 pmin, pmax;
		pmin.x = min(triangle.points[0].position.x, min(triangle.points[1].position.x, triangle.points[2].position.x));
		pmin.y = min(triangle.points[0].position.y, min(triangle.points[1].position.y, triangle.points[2].position.y));
		pmin.z = min(triangle.points[0].position.z, min(triangle.points[1].position.z, triangle.points[2].position.z));
		pmax.x = max(triangle.points[0].position.x, max(triangle.points[1].position.x, triangle.points[2].position.x));
		pmax.y = max(triangle.points[0].position.y, max(triangle.points[1].position.y, triangle.points[2].position.y));
		pmax.z = max(triangle.points[0].position.z, max(triangle.points[1].position.z, triangle.points[2].position.z));
		// create bounding box
		DirectX::BoundingBox bb;
		DirectX::BoundingBox::CreateFromPoints(bb, pmin, pmax);
		// add to octree
		octree.add(bb, triangle, false);
	}
}

float3 Mesh::RandomPointOnTriangle(float3 p1, float3 p2, float3 p3)
{
	// uniformly distributed point in triangle
	float v1 = RandomFloat(0, 1);
	float v2 = RandomFloat(0, 1);
	if (v1 + v2 > 1) {
		// flip
		v1 = 1 - v1;
		v2 = 1 - v2;
	}
	return p1 + (p2 - p1) * v1 + (p3 - p1) * v2;
}

int Mesh::getVertexBufferSize()
{
	return (int)m_vertexBuffer.size();
}

void Mesh::setControllPointMapping(int controllPointIndex, int bufferIndex)
{
	m_bufferIndexToControllPointIndex[controllPointIndex].push_back(bufferIndex);
}

std::vector<int>& Mesh::getControllPointMapping(int controllPointindex)
{
	return m_bufferIndexToControllPointIndex[controllPointindex];
}

void Mesh::setMappingSize(int size)
{
	m_bufferIndexToControllPointIndex.resize(size);
}

int Mesh::getMappingSize()
{
	return (int)m_bufferIndexToControllPointIndex.size();
}

DirectX::BoundingBox Mesh::getLocalBoundingBox() const
{
	return m_boundingBox;
}

void Mesh::setupBoundingBox()
{
	m_boundingBox = calcBoundingBox(m_vertexBuffer);
}

void Mesh::setupTriangleOctree()
{
	fillOctree(m_collisionMesh, m_vertexBuffer);
}

void Mesh::addVertex(const Mesh::Vertex& vert)
{
	m_vertexBuffer.push_back(vert);
}

void Mesh::setVertices(const std::vector<Vertex>& vertices)
{
	m_vertexBuffer.resize(vertices.size());
	memcpy(m_vertexBuffer.data(), vertices.data(), sizeof(Vertex) * vertices.size());
}

void Mesh::addMatertial(const Mesh::Material& newMaterial)
{
	m_materialsVertexBuffer.push_back(newMaterial);
}

void Mesh::setMaterials(const std::vector<Mesh::Material>& materials)
{
	m_materialsVertexBuffer.resize(materials.size());
	memcpy(m_materialsVertexBuffer.data(), materials.data(), sizeof(Mesh::Material) * materials.size());
}

void Mesh::setupFromData()
{
	// shrink capacity to be equal list size
	m_vertexBuffer.shrink_to_fit();
	m_materialsVertexBuffer.shrink_to_fit();
	updateBuffers();

	// create bounding box
	setupBoundingBox();
	// setup triangle octree
	setupTriangleOctree();
}

void Mesh::clear()
{
	m_vertexBuffer.clear();
	m_vertexBuffer.Reset();
	m_materialsVertexBuffer.clear();
	m_materialsVertexBuffer.Reset();
}

void Mesh::fillPipelineInstance(PipelineInstance& instance)
{
	//instance.m_vbufferResources.clear();
	instance.setVertexBuffer(0, m_vertexBuffer);
	instance.setVertexBuffer(1, m_materialsVertexBuffer);
	instance.setVertexDrawCall((UINT)m_vertexBuffer.getBufferElementCapacity());
}

void Mesh::fillPipelineInstance(PipelineInstancingInstance& instance)
{
	instance.m_vbufferResources.clear();
	instance.setVertexBuffer(0, m_vertexBuffer);
	instance.setVertexBuffer(1, m_materialsVertexBuffer);
	instance.m_vertexCountPerInstance = (UINT)m_vertexBuffer.getBufferElementCapacity();
	instance.m_startVertexLocation = 0;
}

bool Mesh::raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	if (rayDirection.Length() < 0.00001f || distance < 0.00001f)
		return false;

	std::vector<Triangle*> triangles;
	m_collisionMesh.cullElements(rayPosition, rayDirection, distance, triangles);
	float tmin = -1;
	size_t triIdx = 0;
	for (size_t i = 0; i < triangles.size(); i++)
	{
		float triangleRayDistance = 0;
		if (DirectX::TriangleTests::Intersects(rayPosition, rayDirection, triangles[i]->points[0].position, triangles[i]->points[1].position, triangles[i]->points[2].position, triangleRayDistance)) 
		{
			if (triangleRayDistance < distance && (tmin == -1 || triangleRayDistance < tmin)) 
			{
				tmin = triangleRayDistance;
				triIdx = i;
			}
		}
	}
	if (tmin != -1) 
	{
		// hit
		distance = tmin; // distance
		intersectionPosition = rayPosition + rayDirection * tmin; // position
		intersectionNormal = triangles[triIdx]->calcFlatNormal(); // normal
		return true;
	}
	else 
	{
		// miss
		return false;
	}
}

void Mesh::updateBuffers()
{
	m_vertexBuffer.updateBuffer();
	m_materialsVertexBuffer.updateBuffer();
}

std::vector<float3> Mesh::getVertexPositions()
{
	std::vector<float3> positions;
	positions.reserve(m_vertexBuffer.size());
	for (auto& vert : m_vertexBuffer)
		positions.push_back(vert.position);
	return positions;
}

Octree<Mesh::Triangle>& Mesh::getMeshOctree()
{
	return m_collisionMesh;
}

bool Mesh::getRandomPointOnMesh(float3& position, float3& normal) const
{
	if (m_collisionMesh.size() == 0)
		return false;

	int r = rand() % m_collisionMesh.size();
	Triangle tri = m_collisionMesh[r];
	position = RandomPointOnTriangle(tri.points[0].position, tri.points[1].position, tri.points[2].position);
	normal = tri.calcFlatNormal();

	return true;
}

VertexBuffer<Mesh::Material>& Mesh::getMaterialVertexBuffer()
{
	return m_materialsVertexBuffer;
}

VertexBuffer<Mesh::Vertex>& Mesh::getVertexBuffer()
{
	return m_vertexBuffer;
}
