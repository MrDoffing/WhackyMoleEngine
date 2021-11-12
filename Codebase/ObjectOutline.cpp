#include "pch.h"
#include "ObjectOutline.h"
#include "MeshRepository.h"
#include "Graphics.h"

void ObjectOutline::_draw(const float4x4& matrix)
{
	if (m_request->m_mesh.get() != nullptr)
	{
		DrawableObject::updateMatrixBuffer(matrix);

		// pre outline
		m_request->m_mesh->fillPipelineInstance(m_request->m_instance_preOutline);
		m_request->m_instance_preOutline.setConstantBuffer(0, DrawableObject::getMatrixBuffer(), PipelineStage::Stage_Vertex);
		m_request->m_instance_preOutline.m_stateIdentifier = PipelineStateIdentifier::State_PreOutline_Filled;
		// outline
		m_request->m_mesh->fillPipelineInstance(m_request->m_instance_outline);
		m_request->m_instance_outline.setConstantBuffer(0, DrawableObject::getMatrixBuffer(), PipelineStage::Stage_Geometry);
		m_request->m_instance_outline.setConstantBuffer(2, m_request->m_cbuffer_thickness, PipelineStage::Stage_Geometry);
		m_request->m_instance_outline.setConstantBuffer(0, m_request->m_cbuffer_color, PipelineStage::Stage_Fragment);
		m_request->m_instance_outline.m_stateIdentifier = PipelineStateIdentifier::State_Outline_DepthOn;

		Graphics::getInstance()->pushOutlineRequest(m_request);
	}
}

void ObjectOutline::setThickness(float thickness)
{
	m_request->m_cbuffer_thickness.x = thickness;
	m_request->m_cbuffer_thickness.updateBuffer();
}

float ObjectOutline::getThickness() const
{
	return m_request->m_cbuffer_thickness.x;
}

void ObjectOutline::setColor(float3 color)
{
	m_request->m_cbuffer_color.set(float4(color.x, color.y, color.z, 1));
	m_request->m_cbuffer_color.updateBuffer();
}

float3 ObjectOutline::getColor() const
{
	float4 c = m_request->m_cbuffer_color;
	return float3(c.x, c.y, c.z);
}

void ObjectOutline::setFilledState(bool state)
{
	m_request->m_filled = state;
}

bool ObjectOutline::isFilled() const
{
	return m_request->m_filled;
}

void ObjectOutline::hideBehindDepth(bool state)
{
	m_request->m_hideBehindDepth = state;
}

bool ObjectOutline::isHidingBehindDepth() const
{
	return m_request->m_hideBehindDepth;
}

bool ObjectOutline::load(std::string meshName)
{
	std::shared_ptr<MeshResource> resource = MeshRepository::getInstance()->get(meshName);
	if (resource.get() == nullptr)
		return false;
	m_request->m_mesh = resource->mesh;

	m_request->m_cbuffer_color.init();
	m_request->m_cbuffer_thickness.init();

	return true;
}
