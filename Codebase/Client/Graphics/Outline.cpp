#include "pch.h"
#include "Outline.h"

void OutlineRequest::setThickness(float thickness)
{
	m_cbuffer_thickness.x = thickness;
	m_cbuffer_thickness.updateBuffer();
}

float OutlineRequest::getThickness() const
{
	return m_cbuffer_thickness.x;
}

void OutlineRequest::setColor(float3 color)
{
	m_cbuffer_color.set(float4(color.x, color.y, color.z, 1));
	m_cbuffer_color.updateBuffer();
}

float3 OutlineRequest::getColor() const
{
	float4 c = m_cbuffer_color;
	return float3(c.x, c.y, c.z);
}

void OutlineRequest::setFilledState(bool state)
{
	m_filled = state;
}

bool OutlineRequest::isFilled() const
{
	return m_filled;
}

void OutlineRequest::hideBehindDepth(bool state)
{
	m_hideBehindDepth = state;
}

bool OutlineRequest::isHidingBehindDepth() const
{
	return m_hideBehindDepth;
}

void OutlineRequest::setMesh(Resource<Mesh> mesh)
{
	m_mesh = mesh;
	m_meshType = OMT_Mesh;
}

void OutlineRequest::setMesh(Resource<AnimatedModel> animatedMesh)
{
	m_animatedMesh = animatedMesh;
	m_meshType = OMT_Animated;
}

OutlineRequest::OutlineMeshType OutlineRequest::getMeshType() const
{
	return m_meshType;
}

void OutlineRequest::fillPipelineInstances_mesh(Microsoft::WRL::ComPtr<ID3D11Buffer> worldMatrix)
{
	if (m_mesh.isLoaded() && m_meshType == OMT_Mesh) // use standard mesh
	{
		m_cbuffer_thickness.init(); // create buffer if null
		m_cbuffer_color.init(); // create buffer if null
		// pre outline
		m_mesh.get().fillPipelineInstance(m_instance_preOutline);
		m_instance_preOutline.setConstantBuffer(0, worldMatrix, PipelineStage::Stage_Vertex);
		m_instance_preOutline.m_stateIdentifier = PipelineStateIdentifier::State_PreOutline_Filled;
		// outline
		m_mesh.get().fillPipelineInstance(m_instance_outline);
		m_instance_outline.setConstantBuffer(0, worldMatrix, PipelineStage::Stage_Vertex);
		m_instance_outline.setConstantBuffer(2, m_cbuffer_thickness, PipelineStage::Stage_Geometry);
		m_instance_outline.setConstantBuffer(0, m_cbuffer_color, PipelineStage::Stage_Fragment);
		m_instance_outline.m_stateIdentifier = PipelineStateIdentifier::State_Outline_DepthOn;
	}
}

void OutlineRequest::fillPipelineInstances_animation(Microsoft::WRL::ComPtr<ID3D11Buffer> worldMatrix, ConstantBuffer<AnimatedModel::BoneBuffer> cbuffer_boneMatrices)
{
	if (m_animatedMesh.isLoaded() && m_meshType == OMT_Animated) // use animated mesh
	{
		m_cbuffer_thickness.init(); // create buffer if null
		m_cbuffer_color.init(); // create buffer if null
		// pre outline
		m_animatedMesh.get().fillPipelineInstance(m_instance_preOutline);
		m_instance_preOutline.setConstantBuffer(0, worldMatrix, PipelineStage::Stage_Vertex);
		m_instance_preOutline.setConstantBuffer(2, cbuffer_boneMatrices, PipelineStage::Stage_Vertex);
		m_instance_preOutline.m_stateIdentifier = PipelineStateIdentifier::State_PreOutline_Filled;
		// outline
		m_animatedMesh.get().fillPipelineInstance(m_instance_outline);
		m_instance_outline.setConstantBuffer(0, worldMatrix, PipelineStage::Stage_Vertex);
		m_instance_outline.setConstantBuffer(2, m_cbuffer_thickness, PipelineStage::Stage_Geometry);
		m_instance_outline.setConstantBuffer(0, m_cbuffer_color, PipelineStage::Stage_Fragment);
		m_instance_outline.setConstantBuffer(2, cbuffer_boneMatrices, PipelineStage::Stage_Vertex);
		m_instance_outline.m_stateIdentifier = PipelineStateIdentifier::State_Outline_DepthOn;
	}
}

PipelineInstance& OutlineRequest::getPipelineInstance_preOutline()
{
	return m_instance_preOutline;
}

PipelineInstance& OutlineRequest::getPipelineInstance_outline()
{
	return m_instance_outline;
}

OutlineRequest::OutlineRequest()
{
	m_cbuffer_thickness.x = 0.01f;
	m_cbuffer_color.set(float4(1.f));
}