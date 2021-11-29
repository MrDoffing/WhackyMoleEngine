#pragma once
#include "AnimatedModel.h"
#include "Drawable.h"
#include "PipelineState.h"

class DrawableAnimation : public DrawableObject
{
private:
	AnimatedModel m_meshAnimation;
	ConstantBuffer<float4> m_cbuffer_color;

	std::shared_ptr<PipelineInstance> m_pipeInstance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_Animation);

private:

	void fillPipelineInstance();

	void _draw(const float4x4& matrix);
public:

	void setColor(float3 color);

	void update(float dt);

	bool load(std::string fbxAnimationMeshName);

	DrawableAnimation();

	void setAnimation(int id);
	void setNextAnimation(int id);
	int getCurrentAnimationId();
};

