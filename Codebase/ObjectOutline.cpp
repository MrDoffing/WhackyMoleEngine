#include "pch.h"
#include "ObjectOutline.h"
#include "MeshRepository.h"
#include "Graphics.h"

void ObjectOutline::_draw(const float4x4& matrix)
{
	if (m_mesh.get()) {
		DrawableObject::updateMatrixBuffer(matrix);

		// pre outline
		m_mesh->fillPipelineInstance(*m_instance_preOutline.get());
		m_instance_preOutline->setConstantBuffer(0, DrawableObject::getMatrixBuffer(), PipelineStage::Stage_Vertex);

		Graphics::getInstance()->pushPipelineInstance(m_instance_preOutline, RenderingSection::LateRendering);

		// outline
		m_mesh->fillPipelineInstance(*m_instance_outline.get());
		m_instance_outline->setConstantBuffer(0, DrawableObject::getMatrixBuffer(), PipelineStage::Stage_Geometry);
		m_instance_outline->setConstantBuffer(2, m_cbuffer_thickness, PipelineStage::Stage_Geometry);
		m_instance_outline->setConstantBuffer(0, m_cbuffer_color, PipelineStage::Stage_Fragment);

		Graphics::getInstance()->pushPipelineInstance(m_instance_outline, RenderingSection::LateRendering);
	}
}

void ObjectOutline::setThickness(float thickness)
{
	m_cbuffer_thickness.set(float4(thickness, 0, 0, 0));
	m_cbuffer_thickness.updateBuffer();
}

void ObjectOutline::setColor(float3 color)
{
	m_cbuffer_color.set(float4(color.x, color.y, color.z, 1));
	m_cbuffer_color.updateBuffer();
}

bool ObjectOutline::load(std::string meshName)
{
	std::shared_ptr<MeshResource> resource = MeshRepository::getInstance()->get(meshName);
	if (resource.get() == nullptr)
		return false;
	m_mesh = resource->mesh;
	setThickness(); // init cbuffer
	setColor(); // init cbuffer
	return true;
}
