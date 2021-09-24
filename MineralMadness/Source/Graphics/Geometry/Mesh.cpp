#include "pch.h"
#include "Mesh.h"

Mesh::Mesh()
{
}

Mesh::~Mesh()
{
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

void Mesh::updateBuffers()
{
	m_vertexBuffer.updateBuffer();
	m_materialsVertexBuffer.updateBuffer();
}
