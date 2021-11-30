#pragma once
#include "AnimatedModel.h"
#include "Drawable.h"
#include "PipelineState.h"
#include "Outline.h"

class DrawableAnimation : public DrawableObject
{
private:
	std::shared_ptr<AnimatedModel> m_meshAnimation = std::make_shared<AnimatedModel>();
	ConstantBuffer<float4> m_cbuffer_color;
	std::shared_ptr<PipelineInstance> m_pipeInstance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_Animation);

	std::shared_ptr<OutlineRequest> m_outlineRequest = std::make_shared<OutlineRequest>();
	bool m_renderOutline = false;

private:

	void fillPipelineInstance();

	void _draw(const float4x4& matrix);
public:

	void setColor(float3 color);

	void update(float dt);

	bool load(std::string fbxAnimationMeshName);

	void setAnimation(int id);
	void setNextAnimation(int id);
	int getCurrentAnimationId();

	std::shared_ptr<OutlineRequest> getOutline();
	void renderOutline(bool state);

	DrawableAnimation();
};

