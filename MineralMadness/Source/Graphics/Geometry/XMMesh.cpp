#include "pch.h"
#include "XMMesh.h"

XMMesh::XMMesh()
{
}

XMMesh::~XMMesh()
{
}

void XMMesh::setVertex(XMMesh::Vertex vert)
{
	vertices.push_back(vert); //For debugging
	m_vertexBuffer.push_back(vert);
}

void XMMesh::setVertices(std::vector<XMMesh::Vertex> newVertices)
{
	vertices.insert(vertices.end(), newVertices.begin(), newVertices.end());//For debugging 
	m_vertexBuffer.insert(vertices.end(), newVertices.begin(), newVertices.end());
}

std::vector<XMMesh::Vertex> XMMesh::getVertices()	// maybe broken
{
	return m_vertexBuffer;
}

void XMMesh::setMatertial(DirectX::XMFLOAT4 newMaterial)
{
	materials.push_back(newMaterial);
}

std::vector<DirectX::XMFLOAT4> XMMesh::getMaterials()
{
	return materials;
}

void XMMesh::fillPipelineInstances()
{
	m_vertexBuffer.updateBuffer();

	m_pipelineInstances.resize(1);
	std::shared_ptr<PipelineInstance> instance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_Model);
	instance->setVertexBuffer(0, m_vertexBuffer);
	//instance->setConstantBuffer(0, getMatrixBuffer(), PipelineStage::Stage_Vertex);	// Constanct buffer is set in the gameobject
	instance->setVertexDrawCall((UINT)m_vertexBuffer.size());
	m_pipelineInstances[0] = instance;
}

std::shared_ptr<PipelineInstance> XMMesh::getPipelineInstance(int i)
{
	return m_pipelineInstances[i];
}
