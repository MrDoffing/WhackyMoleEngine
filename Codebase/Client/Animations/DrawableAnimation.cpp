#include "pch.h"
#include "DrawableAnimation.h"
#include "Graphics.h"
#include "AnimationRepository.h"

void DrawableAnimation::fillPipelineInstance()
{
	m_cbuffer_color.init();
	m_cbuffer_boneMatrices.init();

	m_pipeInstance->setConstantBuffer(0, DrawableObject::getMatrixBuffer(), PipelineStage::Stage_Vertex);
	m_pipeInstance->setConstantBuffer(0, m_cbuffer_color, PipelineStage::Stage_Fragment);
	m_pipeInstance->setConstantBuffer(2, m_cbuffer_boneMatrices, PipelineStage::Stage_Vertex);
	m_meshAnimation->fillPipelineInstance(*m_pipeInstance.get());
}

void DrawableAnimation::_draw(const float4x4& matrix)
{
	DrawableObject::updateMatrixBuffer(matrix);

	if (m_renderOutline)
	{
		m_outlineRequest->fillPipelineInstances_animation(DrawableObject::getMatrixBuffer(), m_cbuffer_boneMatrices);
		Graphics::getInstance()->pushOutlineRequest(m_outlineRequest);
	}

	Graphics::getInstance()->pushPipelineInstance(m_pipeInstance, RenderingSection::OpaqueRendering);
}

void DrawableAnimation::setColor(float3 color)
{
	m_cbuffer_color.set(float4(color.x, color.y, color.z, 1));
	m_cbuffer_color.updateBuffer();
}

void DrawableAnimation::update(double dt)
{
	//Animator
	if (m_currentAnimation != nullptr)
	{
		//------------------- Update animationtime ------------------------------------------------
		m_currentAnimationTime += (float)dt * m_animationSpeed;
		std::vector<Keyframe>& keyframes = m_currentAnimation->getKeyframes();
		if (m_currentAnimationTime >= keyframes.back().timestamp)
		{
			m_currentAnimationTime -= keyframes.back().timestamp;
			m_currentKeyframeIndex = 0;

			if (m_currentAnimation->getId() == 2)
			{
				setNextAnimation(1, 1.f);
			}

		}

		//------------------- Update current frame ---------------------------------------------
		Keyframe* currentFrame = &keyframes[m_currentKeyframeIndex];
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
			m_blendAnimationTime += (float)dt* m_animationSpeed;
			std::vector<Keyframe>& keyframesBlend = m_blendAnimation->getKeyframes();
			int blendIndex = 0;
			Keyframe* currentBlendFrame = &keyframesBlend[m_blendKeyframeIndex];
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
			m_meshAnimation->updateCBufferMatrices(*currentFrame, m_cbuffer_boneMatrices);
			m_currentKeyframeIndex = index;
		}
	}
}

bool DrawableAnimation::load(std::string fbxAnimationMeshName)
{
	std::shared_ptr<AnimationResource> resource = AnimationRepository::getInstance()->get(fbxAnimationMeshName);
	if (resource.get() != nullptr)
	{
		m_meshAnimation = resource->animation;
		setAnimation(1, 1.0);
		fillPipelineInstance();

		m_outlineRequest->setMesh(m_meshAnimation);

		return true;
	}
	else
		return false;
}

DrawableAnimation::DrawableAnimation()
{
	m_cbuffer_color.set(float4(1.f));
}

void DrawableAnimation::setAnimation(int id, float speed)
{
	m_currentAnimation = m_meshAnimation->getAnimation(id);
	m_currentAnimationTime = 0.f;
	m_currentKeyframeIndex = 0;
	m_animationSpeed = speed;
}

void DrawableAnimation::setNextAnimation(int id, float speed)
{
	if (m_blendAnimation == m_meshAnimation->getAnimation(id))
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
		m_animationSpeed = speed;
	}

	m_blendAnimation = m_meshAnimation->getAnimation(id);
	m_blendAnimationTime = 0.0f;
	m_blendKeyframeIndex = 0;
	m_animationSpeed = speed;
}

void DrawableAnimation::blendAnimation(Keyframe& currentFrame, Keyframe& blendFrame, float weight)
{
	Keyframe resultingKeyframe;
	float4x4 resultMat;
	for (int i = 0; i < m_meshAnimation->getBoneCount(); i++)
	{
		resultMat = blendMatrix(currentFrame.transforms[i], blendFrame.transforms[i], weight);
		resultingKeyframe.transforms[i] = resultMat;
	}

	m_meshAnimation->updateCBufferMatrices(resultingKeyframe, m_cbuffer_boneMatrices);
}

float4x4 DrawableAnimation::blendMatrix(float4x4& a, float4x4& b, float weight)
{
	float4x4 resultMat;
	DirectX::SimpleMath::Matrix::Lerp(a, b, weight, resultMat);

	return   resultMat;
}

int DrawableAnimation::getCurrentAnimationId()
{
	int id = m_currentAnimation->getId();
	return id;
}

void DrawableAnimation::moveBone(int index, float4x4 matrix)
{
	Keyframe currentKeyframe = m_currentAnimation->getKeyframe(m_currentKeyframeIndex);
	currentKeyframe.transforms[index] *= matrix;

	Bone* currentBone = getBone(m_meshAnimation->getRootBone(), index);
	std::vector<int> childIndexes;

	getChildIndexes(currentBone, childIndexes);

	for (int i : childIndexes)
	{
		currentKeyframe.transforms[i] *= matrix;
	}

	m_meshAnimation->updateCBufferMatrices(currentKeyframe, m_cbuffer_boneMatrices);
}

Bone* DrawableAnimation::getBone(Bone* parentBone, int index)
{
	if (parentBone->getIndex() == index)
	{
		return parentBone;
	}

	for (Bone* child : parentBone->getChildren())
	{
		Bone* result = getBone(child, index);
		if (result != nullptr)
			return result;
	}

	return nullptr;
}

void DrawableAnimation::getChildIndexes(Bone* parentBone, std::vector<int>& indexes)
{
	if (parentBone->getNrOfChildren() == 0)
	{
		return;
	}

	for (int i = 0; i < parentBone->getNrOfChildren(); i++)
	{
		Bone * child = parentBone->getChild(i);
		
		if(child != nullptr)
		{
			indexes.push_back(child->getIndex());
			getChildIndexes(child, indexes);
		}
	}

}

std::shared_ptr<OutlineRequest> DrawableAnimation::getOutline()
{
	return m_outlineRequest;
}

void DrawableAnimation::renderOutline(bool state)
{
	m_renderOutline = state;
}


