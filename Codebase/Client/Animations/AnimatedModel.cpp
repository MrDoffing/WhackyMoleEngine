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

void AnimatedModel::addInverseBind(float4x4 mat, int index)
{
	m_inverseBinds[index] = mat;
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
	m_inverseBinds.reserve(size);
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
		m_inverseBinds.push_back(float4x4());
	}
}

Animation* AnimatedModel::getAnimation(int index)
{
	return &m_animations[index];
}

int AnimatedModel::getAnimationCount() const
{
	return m_animations.size();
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

void AnimatedModel::updateCBufferMatrices(Keyframe& keyframe, ConstantBuffer<AnimatedModel::BoneBuffer>& cbuffer_boneMatrices)
{
	BoneBuffer boneMatrices;
	//Once matrix per bone in the model
	for (int i = 0; i < m_nrOfbones; i++) //Maybe change to memcpy
	{
		boneMatrices.boneMatrices[i] = keyframe.transforms[i];
	}

	cbuffer_boneMatrices.set(boneMatrices);
	cbuffer_boneMatrices.updateBuffer();
}

void AnimatedModel::setupFromData()
{
	Mesh::setupFromData();
	m_boneVertexBuffer.updateBuffer();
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

void AnimatedModel::update(double dt)
{
}

bool AnimatedModel::load(std::string& fbxAnimationMeshName)
{
	//std::string path = "Assets/Models/" + fbxAnimationMeshName;
	std::string path = fbxAnimationMeshName;
	if (FbxLoader::loadAnimation(*this, path))
	{
		setupFromData();
		return true;
	}
	return false;
}

void AnimatedModel::fillPipelineInstance(PipelineInstance& instance)
{
	instance.setVertexBuffer(2, m_boneVertexBuffer);

	Mesh::fillPipelineInstance(instance);
}


float4x4 AnimatedModel::blendMatrix(float4x4& a, float4x4& b, float weight)
{
	//NOT IN USE ATM 

	//Will possibly need this, lerp shoudlnt work but it does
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
	//DirectX::SimpleMath::Matrix::Lerp(a, b, weight, resultMat);

	return   resultMat;
}

