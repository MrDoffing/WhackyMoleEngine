#include "pch.h"
#include "DrawableMesh.h"
#include "Graphics.h"
#include "MeshRepository.h"

void DrawableMesh::createPipelineInstance()
{
	if (m_mesh.get() != nullptr)
	{
		m_cbuffer_color.init();
		m_pipelineInstance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_Model);
		m_pipelineInstance->setConstantBuffer(0, getMatrixBuffer(), PipelineStage::Stage_Vertex);
		m_pipelineInstance->setConstantBuffer(0, m_cbuffer_color, PipelineStage::Stage_Fragment);
		m_mesh->fillPipelineInstance(*m_pipelineInstance.get());
	}
}

void DrawableMesh::_draw(const float4x4& matrix)
{
	if (m_mesh.get()) {
		m_cbuffer_color.updateBuffer();
		// refill pipeline instance incase if mesh has been reloaded
		m_mesh->fillPipelineInstance(*m_pipelineInstance.get());
		// push pipeline instance
		Graphics::getInstance()->pushPipelineInstance_Opaque(m_pipelineInstance);
	}
}

DirectX::BoundingBox DrawableMesh::getLocalBoundingBox() const
{
	if (m_mesh.get())
		return m_mesh->getLocalBoundingBox();
	else
	{
		DirectX::BoundingBox bb;
		DirectX::BoundingBox::CreateFromPoints(bb, getPosition(), getPosition()); // Point with no extensions
		return bb;
	}
}

void DrawableMesh::setColor(float3 color)
{
	m_cbuffer_color.set(float4(color.x, color.y, color.z, 1));
}

float3 DrawableMesh::getColor() const
{
	float4 col = m_cbuffer_color;
	return float3(col.x, col.y, col.z);
}

bool DrawableMesh::load(std::string fbxName)
{
	std::shared_ptr<MeshResource> meshResource = MeshRepository::getInstance()->get(fbxName);
	if (meshResource.get() == nullptr)
		return false;
	m_mesh = meshResource->mesh;
	createPipelineInstance();
	m_fbxName = fbxName;
	return true;
}

DrawableMesh::DrawableMesh()
{
	m_cbuffer_color.set(float4(1, 1, 1, 1));
}

std::shared_ptr<Mesh> DrawableMesh::getMesh()
{
	return m_mesh;
}
