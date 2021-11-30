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

void DrawableAnimation::update(float dt)
{
	//Animator
	if (m_currentAnimation != nullptr)
	{
		//------------------- Update animationtime ------------------------------------------------
		m_currentAnimationTime += dt;
		std::vector<Keyframe>& keyframes = m_currentAnimation->getKeyframes();
		if (m_currentAnimationTime >= keyframes.back().timestamp)
		{
			m_currentAnimationTime -= keyframes.back().timestamp;
			m_currentKeyframeIndex = 0;

		}

		//------------------- Update current frame ---------------------------------------------
		Keyframe* currentFrame = nullptr;
		int index = 0;
		for (int i = m_currentKeyframeIndex; i < keyframes.size(); i++)
		{
			Keyframe& frame = keyframes[i];
			if (frame.timestamp <= m_currentAnimationTime)
			{
				index = i;
				currentFrame = &frame;
			}
		}

		//-------------------- Blend animation ---------------------------------------------
		if (m_blendAnimation)
		{
			m_blendAnimationTime += dt;
			std::vector<Keyframe>& keyframesBlend = m_blendAnimation->getKeyframes();
			int blendIndex = 0;
			Keyframe* currentBlendFrame = nullptr;
			for (int i = m_blendKeyframeIndex; i < keyframesBlend.size(); i++)
			{
				Keyframe& frame = keyframesBlend[i];
				if (frame.timestamp <= m_blendAnimationTime)
				{
					blendIndex = i;
					currentBlendFrame = &frame;
				}
			}
			m_blendKeyframeIndex = blendIndex;

			float weight = m_blendAnimationTime * (1.0f / m_blendMaxTime);

			blendAnimation(*currentFrame, *currentBlendFrame, weight);
			if (m_blendAnimationTime >= m_blendMaxTime)
			{

				m_currentAnimation = m_blendAnimation;
				m_currentAnimationTime = m_blendAnimationTime;
				m_currentKeyframeIndex = m_blendKeyframeIndex;
				m_blendAnimation = nullptr;
				m_blendAnimationTime = 0.0f;
				m_blendKeyframeIndex = 0;
			}

		}
		//------ If no blend needed, just update current animation -----------------------------------
		else if (m_currentKeyframeIndex != index)
		{
			m_meshAnimation.updateCBufferMatrices(*currentFrame);
			m_currentKeyframeIndex = index;
		}
	}
	//m_meshAnimation.update(dt);
}

bool DrawableAnimation::load(std::string fbxAnimationMeshName)
{
	bool success = m_meshAnimation.load(fbxAnimationMeshName);
	fillPipelineInstance();
	return success;
}

DrawableAnimation::DrawableAnimation()
{
	m_cbuffer_color.set(float4(1.f));
}

void DrawableAnimation::setAnimation(int id)
{
	
	m_currentAnimation = m_meshAnimation.getAnimation(id);
	m_currentAnimationTime = 0.f;
	m_currentKeyframeIndex = 0;

	//m_meshAnimation.setAnimation(id);
}

void DrawableAnimation::setNextAnimation(int id)
{
	
	if (m_blendAnimation == m_meshAnimation.getAnimation(id))
	{
		return;
	}

	if (m_blendAnimation != nullptr)
	{
		if (id == m_blendAnimation->getId())
			return;
		m_currentAnimation = m_blendAnimation;
		m_currentAnimationTime = m_blendAnimationTime;
		m_currentKeyframeIndex = m_blendKeyframeIndex;
	}

	
	m_blendAnimation = m_meshAnimation.getAnimation(id);
	m_blendAnimationTime = 0.0f;
	m_blendKeyframeIndex = 0;

	//m_meshAnimation.setNextAnimation(id);
}

void DrawableAnimation::blendAnimation(Keyframe& currentFrame, Keyframe& blendFrame, float weight)
{
	Keyframe resultingKeyframe;
	float4x4 resultMat;
	for (int i = 0; i < m_meshAnimation.getBoneCount(); i++)
	{
		resultMat = blendMatrix(currentFrame.transforms[i], blendFrame.transforms[i], weight);
		resultingKeyframe.transforms[i] = resultMat;
	}

	m_meshAnimation.updateCBufferMatrices(resultingKeyframe);
}

float4x4 DrawableAnimation::blendMatrix(float4x4& a, float4x4& b, float weight)
{
	float4x4 resultMat;
	DirectX::SimpleMath::Matrix::Lerp(a, b, weight, resultMat);

	return   resultMat;
}

int DrawableAnimation::getCurrentAnimationId()
{
	int returnId = 0;
	int id = m_meshAnimation.getCurrentAnimationId();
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


