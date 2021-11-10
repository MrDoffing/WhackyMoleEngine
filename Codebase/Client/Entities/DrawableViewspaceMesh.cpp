#include "pch.h"
#include "DrawableViewspaceMesh.h"
#include "MeshRepository.h"
#include "Graphics.h"

void DrawableViewspaceMesh::_draw(const float4x4& matrix)
{
	if (m_mesh.get()) 
	{
		DrawableObject::updateMatrixBuffer(matrix);

		m_mesh->fillPipelineInstance(*m_instance.get());

		m_instance->setConstantBuffer(0, m_cbuffer_color, PipelineStage::Stage_Fragment);
		m_instance->setConstantBuffer(0, DrawableObject::getMatrixBuffer(), PipelineStage::Stage_Vertex);
		Graphics::getInstance()->pushPipelineInstance(m_instance, RenderingSection::ViewspaceRendering);
	}
}

DirectX::BoundingBox DrawableViewspaceMesh::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void DrawableViewspaceMesh::setColor(float3 color)
{
	m_cbuffer_color.set(float4(color.x, color.y, color.z, 1));
}

float3 DrawableViewspaceMesh::getColor() const
{
	return float3(m_cbuffer_color.x, m_cbuffer_color.y, m_cbuffer_color.z);
}

std::shared_ptr<Mesh> DrawableViewspaceMesh::getMesh() const
{
	return m_mesh;
}

std::string DrawableViewspaceMesh::getMeshName() const
{
	return m_fbxName;
}

bool DrawableViewspaceMesh::load(std::string fbxName)
{
	std::shared_ptr<MeshResource> meshResource = MeshRepository::getInstance()->get(fbxName);
	if (meshResource.get() == nullptr)
		return false;
	m_mesh = meshResource->mesh;
	m_fbxName = fbxName;

	m_cbuffer_color.set(float4(1.f));
	m_cbuffer_color.init();
	return true;
}
