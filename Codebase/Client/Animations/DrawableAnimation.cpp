#include "pch.h"
#include "DrawableAnimation.h"
#include "Graphics.h"

void DrawableAnimation::fillPipelineInstance()
{
	m_cbuffer_color.init();

	m_pipeInstance->setConstantBuffer(0, DrawableObject::getMatrixBuffer(), PipelineStage::Stage_Vertex);
	m_pipeInstance->setConstantBuffer(0, m_cbuffer_color, PipelineStage::Stage_Fragment);
	m_meshAnimation.fillPipelineInstance(*m_pipeInstance.get());
}

void DrawableAnimation::_draw(const float4x4& matrix)
{
	DrawableObject::updateMatrixBuffer(matrix);

	Graphics::getInstance()->pushPipelineInstance(m_pipeInstance, RenderingSection::OpaqueRendering);
}

void DrawableAnimation::setColor(float3 color)
{
	m_cbuffer_color.set(float4(color.x, color.y, color.z, 1));
	m_cbuffer_color.updateBuffer();
}

void DrawableAnimation::update(double dt)
{
	m_meshAnimation.update(dt);
}

bool DrawableAnimation::load(std::string fbxAnimationMeshName)
{
	bool success = m_meshAnimation.load(fbxAnimationMeshName);
	//m_meshAnimation.updateCBufferMatrices();
	fillPipelineInstance();
	return success;
}

DrawableAnimation::DrawableAnimation()
{
	m_cbuffer_color.set(float4(1.f));
}
