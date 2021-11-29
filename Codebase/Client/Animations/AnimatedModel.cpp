#include "pch.h"
#include "AnimatedModel.h"
#include "FbxLoader.h"

AnimatedModel::AnimatedModel()
{
}

AnimatedModel::~AnimatedModel()
{
}

Bone* AnimatedModel::getRootBone()
{
	return m_root.get();
}

void AnimatedModel::setRootBone(std::shared_ptr<Bone>& root)
{
	m_root = root;
}

void AnimatedModel::addBoneData(int cpIndex, float weight, int boneId)
{
	std::vector<int> bufferIndex = getControllPointMapping(cpIndex);
	for (int index : bufferIndex)
	{
		VertexBoneData boneData = { {-1,-1,-1,-1 }, { 0,0,0,0 }};
	
		for (int i = 0; i < MAX_BONE_COUNT; i++)
		{
			boneData.boneIndexes[i] = m_boneVertexBuffer[index].boneIndexes[i];
			boneData.weights[i] = m_boneVertexBuffer[index].weights[i];
			//If there is a bone weight that is not set yet, set this bone/cluster
			if (boneData.boneIndexes[i] == -1)
			{
				boneData.weights[i] = weight;
				boneData.boneIndexes[i] = boneId;
				break;
			}
		}
		m_boneVertexBuffer[index] = boneData;
	}
}

AnimatedModel::VertexBoneData& AnimatedModel::getBoneData(int pos)
{
	return m_boneVertexBuffer[pos];
}

void AnimatedModel::reserveBoneVertexBuffer(const int size)
{
	m_boneVertexBuffer.reserve(size);
	for (int i = 0; i < size; i++)
	{
		VertexBoneData boneWeights;
		for (int i = 0; i < MAX_BONE_COUNT; i++)
		{
			boneWeights.boneIndexes[i] =  -1;
			boneWeights.weights[i] =  0;
		}
		m_boneVertexBuffer.push_back(boneWeights);
	}
}

Animation AnimatedModel::getAnimation(int index)
{
	return m_animations[index];
}

void AnimatedModel::setAnimation(int index)
{
	m_currentAnimation = &m_animations[index];
	m_currentAnimationTime = 0.f;
	m_currentKeyframeIndex = 0;
}

void AnimatedModel::setNextAnimation(const int index)
{
	if (m_blendAnimation == &m_animations[index]) return;
	
	if (m_blendAnimation != nullptr)
	{
		if (index == m_blendAnimation->getId()) 
			return;
		m_currentAnimation = m_blendAnimation;
		m_currentAnimationTime = m_blendAnimationTime;
		m_currentKeyframeIndex = m_blendKeyframeIndex;
	}

	m_blendAnimation = &m_animations[index];
	m_blendAnimationTime = 0.0f;
	m_blendKeyframeIndex = 0;



}

Animation* AnimatedModel::getCurrentAnimation()
{
	return m_currentAnimation;
}

int AnimatedModel::getCurrentAnimationId()
{
	return m_currentAnimation->getId();
}

void AnimatedModel::addAnimation(std::vector<Keyframe>& keyframes, float length, std::string name)
{
	Animation animation;
	m_animations.push_back(animation);
	m_animations.back().addKeyframes(keyframes);
	m_animations.back().setLength(length);
	m_animations.back().setName(name);
	m_animations.back().setId((int)m_animations.size()-1);
}

int AnimatedModel::getBoneCount()
{
	return m_nrOfbones;
}

void AnimatedModel::addBoneCount(int nrOfBones)
{
	m_nrOfbones += nrOfBones;
}

void AnimatedModel::updateCBufferMatrices(Keyframe& keyframe)
{
	BoneBuffer boneMatrices;
	//Once matrix per bone in the model
	for (int i = 0; i < m_nrOfbones; i++) //Maybe change to memcpy
	{
		boneMatrices.boneMatrices[i] = keyframe.transforms[i];
	}

	m_cbuffer_boneMatrices.set(boneMatrices);
	setupFromData();
}



void AnimatedModel::setupFromData()
{
	Mesh::setupFromData();
	m_boneVertexBuffer.updateBuffer();
	m_cbuffer_boneMatrices.updateBuffer();
}

void AnimatedModel::checkWeights()
{
	//To check if the weights add up to 1 and normalize if not. Not in use right now. 
	float totalWeight; 
	for (int i= 0; i < m_boneVertexBuffer.size(); i++)
	{
		totalWeight = 0;
		for (int j = 0; j < MAX_BONE_COUNT; j++)
		{
			if(m_boneVertexBuffer[i].weights[j] >= 0)
			totalWeight += m_boneVertexBuffer[i].weights[j];
		}
		
		for (int j = 0; j < MAX_BONE_COUNT; j++)
		{
			if (m_boneVertexBuffer[i].weights[j] >= 0)
			m_boneVertexBuffer[i].weights[j] /= totalWeight;
		}

		totalWeight = 0;
		for (int j = 0; j < MAX_BONE_COUNT; j++)
		{
			if (m_boneVertexBuffer[i].weights[j] >= 0)
				totalWeight += m_boneVertexBuffer[i].weights[j];
		}
		if(totalWeight < 0.99)
			std::cout << totalWeight << std::endl;
	}
}

void AnimatedModel::playAnimation()
{

}

void AnimatedModel::playAnimation(int index)
{

}

void AnimatedModel::update(float dt)
{
	// UPDATE ANIMATION TIME
	m_currentAnimationTime += dt;
	std::vector<Keyframe>& keyframes = m_currentAnimation->getKeyframes();
	if (m_currentAnimationTime >= keyframes.back().timestamp)
	{
		m_currentAnimationTime -= keyframes.back().timestamp;
		m_currentKeyframeIndex = 0;

	}

	// CURRENT FRAME SHITE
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
	

	// BLEND ANIMATIONS IF EXISTS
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
	// UPDATE BUFFER WITH NORMAL ANIMATION
	else if (m_currentKeyframeIndex != index)
	{
		updateCBufferMatrices(*currentFrame);
		m_currentKeyframeIndex = index;
	}
}

bool AnimatedModel::load(std::string& fbxAnimationMeshName)
{
	std::string path = "Assets/Models/" + fbxAnimationMeshName;
	if (FbxLoader::loadAnimation(*this, path))
	{
		setupFromData();
		setAnimation(1);
		return true;
	}
	return false;
}

void AnimatedModel::fillPipelineInstance(PipelineInstance& instance)
{
	instance.setVertexBuffer(2, m_boneVertexBuffer);
	instance.setConstantBuffer(2, m_cbuffer_boneMatrices, PipelineStage::Stage_Vertex);

	Mesh::fillPipelineInstance(instance);
}

void AnimatedModel::blendAnimation()
{
	float weight = m_framesBlended * (1.0f/m_nrOfFramesToBlend);

	Keyframe& currentKeyframe = m_currentAnimation->getKeyframe(m_currentKeyframeIndex);
	Keyframe& blendKeyframe = m_blendAnimation->getKeyframe(m_blendKeyframeIndex);

	Keyframe resultingKeyframe;
	float4x4 resultMat;
	for (int i = 0; i < m_nrOfbones; i++)
	{
		//blendMatrix(resultMat, currentKeyframe.transforms[i], blendKeyframe.transforms[i], weight);
		resultMat = blendMatrix(currentKeyframe.transforms[i], blendKeyframe.transforms[i], weight);
		resultingKeyframe.transforms[i] = resultMat;
	}
	
	updateCBufferMatrices(resultingKeyframe);

	if (m_framesBlended >= m_nrOfFramesToBlend)
	{
		m_blend = false;
	}

}

void AnimatedModel::blendAnimation(Keyframe& currentFrame, Keyframe& blendFrame, float weight)
{
	Keyframe resultingKeyframe;
	float4x4 resultMat;
	for (int i = 0; i < m_nrOfbones; i++)
	{
		resultMat = blendMatrix(currentFrame.transforms[i], blendFrame.transforms[i], weight);
		resultingKeyframe.transforms[i] = resultMat;
	}

	updateCBufferMatrices(resultingKeyframe);
}

float4x4 AnimatedModel::blendMatrix(float4x4& a, float4x4& b, float weight)
{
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
	//float4x4 resultMat = float4x4() * scaleMat * rotMat * posMat;

	float4x4 resultMat; 
	DirectX::SimpleMath::Matrix::Lerp(a, b, weight, resultMat);

	return   resultMat;
}

