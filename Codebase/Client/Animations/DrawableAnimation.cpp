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
	m_timer += (float)dt;
	
	//Animator
	if (m_currentAnimation != nullptr)
	{
		//------------------- Update animationtime ------------------------------------------------
		m_currentAnimationTime += (float)dt * m_animationSpeed;
		std::vector<Keyframe>& keyframes = m_currentAnimation->getKeyframes();
		if (m_currentAnimationTime >= keyframes.back().timestamp)
		{
		

			if (m_currentAnimation->getId() == 9 
				|| m_currentAnimation->getId() == 14
				|| m_currentAnimation->getId() == 5 
				|| m_currentAnimation->getId() == 12
				|| m_currentAnimation->getId() == 7
				)// When take damage animation is done, change to idle 
			{
				setNextAnimation(4, 1.f);
			}
			else if (m_currentAnimation->getId() == 1) //Dead animation, freeze animation on last frame
			{
				m_currentAnimationTime -= (float)dt * m_animationSpeed;
				m_currentKeyframeIndex--;

			}
			else if (m_currentAnimation->getId() == 8)// start jumping 
			{
				setNextAnimation(2, 1.f); // Falling
			}
			else //Any other animation, loop
			{
				m_currentAnimationTime -= keyframes.back().timestamp;
				m_currentKeyframeIndex = 0;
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

				bool first = false;
				for (int j : m_childIndexes)
				{
					Bone* currentBone = m_meshAnimation.get()->getRootBone()->searchChild(j, m_meshAnimation.get()->getRootBone());
					if (currentBone != nullptr)
					{
						//Need to get the inverse bind transform for each child
						float4x4 inverseBindTransform = m_meshAnimation.get()->m_inverseBinds[j];

						if (first == false)
						{
							frame.transforms[j] =/* frame.transforms[j] **/ inverseBindTransform.Invert() * m_boneMatrix * inverseBindTransform;
							currentBone->setCurrentTransform(frame.transforms[j]);
							first = true;
						}
						else
						{

							Bone* parent = currentBone->getParent();
							if (parent != nullptr)
							{
								float4x4 parentTransform = parent->getCurrentTransform();

								frame.transforms[j] =/* frame.transforms[j] **/ inverseBindTransform.Invert() * inverseBindTransform * parentTransform;
								currentBone->setCurrentTransform(frame.transforms[j]);
							}

						}
					}

				}
				currentFrame = &frame;
			}
		}

		//-------------------- Blend animation ---------------------------------------------
		if (m_blendAnimation)
		{
			m_blendAnimationTime += (float)dt * m_animationSpeed;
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
			blendAnimation(*currentFrame, *currentBlendFrame, weight, m_result);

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
			m_result = *currentFrame;
			//m_meshAnimation->updateCBufferMatrices(*currentFrame, m_cbuffer_boneMatrices);
			m_currentKeyframeIndex = index;

		}

		//---Mix the current animation with annother animation on the right arm (For now hardcoded)-------------------------------------
		if (m_mixAnimation != nullptr) // If there is a animation to mix with 
		{
			m_mixAnimationTime += (float)dt * 4.0f; //Update the mix animations time
			std::vector<Keyframe>& mixKeyframes = m_mixAnimation->getKeyframes(); // get the keyframes of the mix animation
			if (m_mixAnimationTime >= mixKeyframes.back().timestamp) //Check if the mix animation has ended
			{
				//Reset mix animation to null
				m_mixAnimation = nullptr;
				m_mixAnimationTime = 0.f;
				m_mixKeyframeIndex = 0;
				//setNextAnimation(m_currentAnimation->getId(), 1.0f);
			}

			if (m_mixAnimation != nullptr)
			{
				//Check if mix animation need to change to next keyframe
				Keyframe* boneKeyframe = &mixKeyframes[m_mixKeyframeIndex];
				int mixIndex = 0;
				for (int i = m_mixKeyframeIndex; i < mixKeyframes.size(); i++)
				{
					Keyframe& frame = mixKeyframes[i];
					if (frame.timestamp <= m_mixAnimationTime)
					{
						mixIndex = i;
						boneKeyframe = &frame;
					}
				}
				m_mixKeyframeIndex = mixIndex;
				std::vector<int> childIndexes = { 12,13,14,15,16 };
				for (int i : childIndexes)
				{
					m_result.transforms[i] = boneKeyframe->transforms[i];
				}
			}
		}

		m_meshAnimation->updateCBufferMatrices(m_result, m_cbuffer_boneMatrices);
	}
}

void DrawableAnimation::updateForBone(double dt)
{

	//m_timer += (float)dt;

	////Animator
	//if (m_currentAnimation != nullptr)
	//{
	//	//------------------- Update animationtime ------------------------------------------------
	//	m_currentAnimationTime += (float)dt * m_animationSpeed;
	//	std::vector<Keyframe>& keyframes = m_currentAnimation->getKeyframes();
	//	if (m_currentAnimationTime >= keyframes.back().timestamp)
	//	{
	//			m_currentAnimationTime -= keyframes.back().timestamp;
	//			m_currentKeyframeIndex = 0;

	//	}

	//
	//	//------------------- Update current frame ---------------------------------------------
	//	Keyframe* currentFrame = &keyframes[m_currentKeyframeIndex];
	//	int index = 0;
	//	for (int i = m_currentKeyframeIndex; i < keyframes.size(); i++)
	//	{
	//		Keyframe& frame = keyframes[i];
	//		if (frame.timestamp <= m_currentAnimationTime)
	//		{
	//			index = i;
	//			
	//			for (int j : m_childIndexes)
	//			{

	//		
	//				//Need to get the inverse bind transform for each child
	//				float4x4 inverseBindTransform = m_meshAnimation.get()->m_inverseBinds[j];
	//				
	//				frame.transforms[j] = frame.transforms[j]* m_boneMatrix * inverseBindTransform;
	//			}
	//			currentFrame = &frame;
	//		}
	//	}

	//	 if (m_currentKeyframeIndex != index)
	//	{
	//		
	//		 m_result = *currentFrame;
	//		//m_meshAnimation->updateCBufferMatrices(*currentFrame, m_cbuffer_boneMatrices);
	//		m_currentKeyframeIndex = index;

	//	}

	//	m_meshAnimation->updateCBufferMatrices(m_result, m_cbuffer_boneMatrices);
	//}
}

bool DrawableAnimation::load(std::string fbxAnimationMeshName)
{
	std::shared_ptr<AnimationResource> resource = AnimationRepository::getInstance()->get(fbxAnimationMeshName);
	if (resource.get() != nullptr)
	{
		m_meshAnimation = resource->animation;
		setAnimation(4, 1.0);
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

	//m_currentKeyframes = m_currentAnimation->getKeyframes();

}

void DrawableAnimation::setNextAnimation(int id, float speed)
{
	if (m_timer > 0.5 && m_mixAnimation == nullptr && id == 9)
	{
		m_mixAnimation = m_meshAnimation->getAnimation(id);
		 m_mixAnimationTime = 0.f;
		 m_mixKeyframeIndex = 0;
		 m_timer = 0.f;

		 
	}
	else if(id != 9)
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
}

void DrawableAnimation::blendAnimation(Keyframe& currentFrame, Keyframe& blendFrame, float weight, Keyframe& result)
{
	Keyframe resultingKeyframe;
	float4x4 resultMat;
	for (int i = 0; i < m_meshAnimation->getBoneCount(); i++)
	{
		resultMat = blendMatrix(currentFrame.transforms[i], blendFrame.transforms[i], weight);
		result.transforms[i] = resultMat;
	}
	//m_meshAnimation->updateCBufferMatrices(resultingKeyframe, m_cbuffer_boneMatrices);
}

float4x4 DrawableAnimation::blendMatrix(float4x4& a, float4x4& b, float weight)
{
	float4x4 resultMat;
	DirectX::SimpleMath::Matrix::Lerp(a, b, weight, resultMat);

	
	//float3 scale;
	//float3 pos;
	//DirectX::SimpleMath::Quaternion rot;
	//a.Decompose(scale, rot, pos);

	//float3 scale2;
	//float3 pos2;
	//DirectX::SimpleMath::Quaternion rot2;
	//b.Decompose(scale2, rot2, pos2);

	//float3 scaleResult;
	//float3 posResult;
	//DirectX::SimpleMath::Quaternion rotResult;
	//DirectX::SimpleMath::Vector3::Lerp(scale, scale2, weight, scaleResult);
	//DirectX::SimpleMath::Vector3::Lerp(pos, pos2, weight, posResult);
	//DirectX::SimpleMath::Quaternion::Slerp(rot, rot2, weight, rotResult);

	//float4x4 scaleMat = float4x4::CreateScale(scaleResult);
	//float4x4 rotMat = float4x4::CreateFromQuaternion(rotResult);
	//float4x4 posMat = float4x4::CreateTranslation(posResult);
	//
	//float4x4 resultMat =  scaleMat * rotMat * posMat;

	return   resultMat;
}

int DrawableAnimation::getCurrentAnimationId()
{
	int id = m_currentAnimation->getId();
	return id;
}

int DrawableAnimation::getMixAnimationId()
{
	if (m_mixAnimation != nullptr)
	{
		return m_mixAnimation->getId();
	}
	else
	{
		return -1;
	}
}

void DrawableAnimation::moveBone(int index, float4x4 matrix)
{
	if (m_childIndexes.size() > 0)
	{
		m_childIndexes.clear();
	}
	//Keyframe currentKeyframe = m_currentAnimation->getKeyframe(m_currentKeyframeIndex);
	//currentKeyframe.transforms[index] *= matrix;

	//m_currentKeyframes[m_currentKeyframeIndex].transforms[index] *= matrix;

	Bone* currentBone = getBone(m_meshAnimation->getRootBone(), index);
	float4x4 bindMatrix = currentBone->getInverseBindTransform();
	//float3 scale;
	//float3 pos;
	//DirectX::SimpleMath::Quaternion rot;
	//bindMatrix.Decompose(scale, rot, pos);

	
	
	//float4x4 transform = float4x4::CreateTranslation(pos) * matrix * float4x4::CreateTranslation(-pos);
	float4x4 transform = /*bindMatrix**/  matrix;
	m_boneMatrix = transform;
	std::vector<int> childIndexes;
	m_childIndexes.push_back(currentBone->getIndex());
	getChildIndexes(currentBone, m_childIndexes);
	//for (int frameIndex = 0; frameIndex < m_currentKeyframes.size(); frameIndex++)
	//{
	//	m_currentKeyframes[frameIndex].transforms[index] *= transform;
	//	for (int i : childIndexes)
	//	{
	//		//currentKeyframe.transforms[i] *= matrix;
	//		m_currentKeyframes[frameIndex].transforms[i] *= transform;
	//		
	//	}
	//	m_meshAnimation->updateCBufferMatrices(m_currentKeyframes[frameIndex], m_cbuffer_boneMatrices);
	//}

	//m_timer += (float)dt;

	//Animator
	if (m_currentAnimation != nullptr)
	{
		//------------------- Update animationtime ------------------------------------------------
		m_currentAnimationTime += 0.1;
		std::vector<Keyframe>& keyframes = m_currentAnimation->getKeyframes();
	


		//------------------- Update current frame ---------------------------------------------
		Keyframe* currentFrame = &keyframes[m_currentKeyframeIndex];
		int index = 0;
		for (int i = m_currentKeyframeIndex; i < keyframes.size(); i++)
		{
			Keyframe& frame = keyframes[i];
			if (frame.timestamp <= m_currentAnimationTime)
			{
				index = i;

				bool first = false;
				for (int j : m_childIndexes)
				{
					Bone* currentBone = m_meshAnimation.get()->getRootBone()->searchChild(j, m_meshAnimation.get()->getRootBone());
					if (currentBone != nullptr)
					{
						//Need to get the inverse bind transform for each child
						float4x4 inverseBindTransform = m_meshAnimation.get()->m_inverseBinds[j];

						if (first == false)
						{
							frame.transforms[j] =/* frame.transforms[j] **/ inverseBindTransform.Invert() * m_boneMatrix * inverseBindTransform;
							currentBone->setCurrentTransform(frame.transforms[j]);
							first = true;
						}
						else
						{

							Bone* parent = currentBone->getParent();
							if (parent != nullptr)
							{
								float4x4 parentTransform = parent->getCurrentTransform();

								frame.transforms[j] =/* frame.transforms[j] **/ inverseBindTransform.Invert() * inverseBindTransform * parentTransform;
								currentBone->setCurrentTransform(frame.transforms[j]);
							}

						}
					}
					
				}
				currentFrame = &frame;
			}
		}

		

		m_result = *currentFrame;
	

		m_meshAnimation->updateCBufferMatrices(m_result, m_cbuffer_boneMatrices);
	}
	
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

void DrawableAnimation::setAnimationOnBone(int boneIndex, int animationIndex)
{
	Animation* boneAnimation = m_meshAnimation->getAnimation(animationIndex);
	std::vector <Keyframe> boneKeyframes = boneAnimation->getKeyframes();

	Bone* currentBone = getBone(m_meshAnimation->getRootBone(), boneIndex);
	std::vector<int> childIndexes;
	
	getChildIndexes(currentBone, childIndexes);
	

	for (int frameIndex = 0; frameIndex < m_currentKeyframes.size(); frameIndex++)
	{
		m_currentKeyframes[frameIndex].transforms[boneIndex] = boneKeyframes[frameIndex].transforms[boneIndex];
		for (int i : childIndexes)
		{
			if(m_currentKeyframes.size() >= i)
			m_currentKeyframes[frameIndex].transforms[i] = boneKeyframes[frameIndex].transforms[i];
			//float4x4 resulmat = blendMatrix(currentKeyframe.transforms[i], boneKeyframe.transforms[i], 1);
		}
	}


	//Keyframe currentKeyframe = m_currentAnimation->getKeyframe(m_currentKeyframeIndex);


	//Animation* boneAnimation = m_meshAnimation->getAnimation(animationIndex);
	//Keyframe boneKeyframe = boneAnimation->getKeyframe(15);


	//currentKeyframe.transforms[boneIndex] = boneKeyframe.transforms[boneIndex];
	////float4x4 resulmat = blendMatrix(currentKeyframe.transforms[boneIndex], boneKeyframe.transforms[boneIndex], 1);

	//Bone* currentBone = getBone(m_meshAnimation->getRootBone(), boneIndex);
	//std::vector<int> childIndexes;

	//getChildIndexes(currentBone, childIndexes);

	//for (int i : childIndexes)
	//{
	//	currentKeyframe.transforms[i] = boneKeyframe.transforms[i];
	//	//float4x4 resulmat = blendMatrix(currentKeyframe.transforms[i], boneKeyframe.transforms[i], 1);
	//}

	//m_meshAnimation->updateCBufferMatrices(currentKeyframe, m_cbuffer_boneMatrices);
}

std::shared_ptr<OutlineRequest> DrawableAnimation::getOutline()
{
	return m_outlineRequest;
}

void DrawableAnimation::renderOutline(bool state)
{
	m_renderOutline = state;
}


