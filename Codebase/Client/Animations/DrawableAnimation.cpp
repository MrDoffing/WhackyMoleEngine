#include "pch.h"
#include "DrawableAnimation.h"
#include "Graphics.h"

void DrawableAnimation::fillPipelineInstance()
{
	m_cbuffer_color.init();

	m_pipeInstance->setConstantBuffer(0, DrawableObject::getMatrixBuffer(), PipelineStage::Stage_Vertex);
	m_pipeInstance->setConstantBuffer(0, m_cbuffer_color, PipelineStage::Stage_Fragment);
	m_meshAnimation->fillPipelineInstance(*m_pipeInstance.get());
}

void DrawableAnimation::_draw(const float4x4& matrix)
{
	DrawableObject::updateMatrixBuffer(matrix);

	if (m_renderOutline)
	{
		m_outlineRequest->fillPipelineInstances(DrawableObject::getMatrixBuffer());
		Graphics::getInstance()->pushOutlineRequest(m_outlineRequest);
	}

	Graphics::getInstance()->pushPipelineInstance(m_pipeInstance, RenderingSection::OpaqueRendering);
}

void DrawableAnimation::setColor(float3 color)
{
	m_cbuffer_color.set(float4(color.x, color.y, color.z, 1));
	m_cbuffer_color.updateBuffer();
}

void DrawableAnimation::update(float dt)
{
	m_meshAnimation->update(dt);
}

bool DrawableAnimation::load(std::string fbxAnimationMeshName)
{
	bool success = m_meshAnimation->load(fbxAnimationMeshName);
	fillPipelineInstance();

	m_outlineRequest->setMesh(m_meshAnimation);

	return success;
}

DrawableAnimation::DrawableAnimation()
{
	m_cbuffer_color.set(float4(1.f));
}

void DrawableAnimation::setAnimation(int id)
{
	m_meshAnimation->setAnimation(id);
}

void DrawableAnimation::setNextAnimation(int id)
{
	m_meshAnimation->setNextAnimation(id);
}

int DrawableAnimation::getCurrentAnimationId()
{
	int returnId = 0;
	int id = m_meshAnimation->getCurrentAnimationId();
	//If we want 
	//if (id == 0)
	//{
	//	returnId = 0;
	//}
	//else if(id == 9)
	//{
	//	returnId = 1;
	//}
	return id;
}

std::shared_ptr<OutlineRequest> DrawableAnimation::getOutline()
{
	return m_outlineRequest;
}

void DrawableAnimation::renderOutline(bool state)
{
	m_renderOutline = state;
}


