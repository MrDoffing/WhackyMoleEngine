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

DirectX::BoundingBox Mesh::getLocalBoundingBox() const
{
	return m_boundingBox;
}

void Mesh::setupBoundingBox()
{
	m_boundingBox = calcBoundingBox(m_vertexBuffer);
}

void Mesh::addVertex(const Mesh::Vertex& vert)
{
	m_vertexBuffer.push_back(vert);
}

void Mesh::addMatertial(const Mesh::Material& newMaterial)
{
	m_materialsVertexBuffer.push_back(newMaterial);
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
	instance.m_vbufferResources.clear();
	instance.setVertexBuffer(0, m_vertexBuffer);
	instance.setVertexBuffer(1, m_materialsVertexBuffer);
	instance.setVertexDrawCall((UINT)m_vertexBuffer.size());
}

void Mesh::fillPipelineInstance(PipelineInstancingInstance& instance)
{
	instance.m_vbufferResources.clear();
	instance.setVertexBuffer(0, m_vertexBuffer);
	instance.setVertexBuffer(1, m_materialsVertexBuffer);
	instance.m_vertexCountPerInstance = (UINT)m_vertexBuffer.size();
	instance.m_startVertexLocation = 0;
}

void Mesh::updateBuffers()
{
	m_vertexBuffer.updateBuffer();
	m_materialsVertexBuffer.updateBuffer();
}

std::vector<float3> Mesh::getVertexPosition()
{
	for (auto &vert : m_vertexBuffer)
	{
		temp.push_back(vert.position);
	}
	return temp;
}
