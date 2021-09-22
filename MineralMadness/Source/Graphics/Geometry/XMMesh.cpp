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
	m_vertices.push_back(vert); //For debugging
	m_vertexBuffer.push_back(vert);
}

void XMMesh::setVertices(std::vector<XMMesh::Vertex> newVertices)
{
	m_vertices.insert(m_vertices.end(), newVertices.begin(), newVertices.end());//For debugging 
	m_vertexBuffer.insert(m_vertices.end(), newVertices.begin(), newVertices.end());
}

std::vector<XMMesh::Vertex> XMMesh::getVertices()	// maybe broken
{
	return m_vertexBuffer;
}

void XMMesh::setMatertial(DirectX::XMFLOAT4 newMaterial)
{
	m_materials.push_back(newMaterial);
	m_materialsVertexBuffer.push_back(newMaterial);
}

std::vector<DirectX::XMFLOAT4> XMMesh::getMaterials()
{
	return m_materials;
}

//void XMMesh::setSpecular(DirectX::XMFLOAT3 newSpecular)
//{
//	m_materials.back().specular = 
//}

void XMMesh::fillPipelineInstances()
{
	m_vertexBuffer.updateBuffer();
	m_materialsVertexBuffer.updateBuffer();

	m_pipelineInstances.resize(1);
	std::shared_ptr<PipelineInstance> instance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_Model);
	instance->setVertexBuffer(0, m_vertexBuffer);
	instance->setVertexBuffer(1, m_materialsVertexBuffer);
	//instance->setConstantBuffer(0, m_materialsCBuffer, PipelineStage::Stage_Fragment);
	//instance->setConstantBuffer(0, getMatrixBuffer(), PipelineStage::Stage_Vertex);	// Constanct buffer is set in the gameobject
	instance->setVertexDrawCall((UINT)m_vertexBuffer.size());
	m_pipelineInstances[0] = instance;
}

std::shared_ptr<PipelineInstance> XMMesh::getPipelineInstance(int i)
{
	return m_pipelineInstances[i];
}
