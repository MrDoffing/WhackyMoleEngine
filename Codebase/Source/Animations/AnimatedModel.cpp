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
        VertexBoneData boneData = { {-1,-1,-1,-1 }, { 0,0,0,0 } };

        // copy existing data
        for (int i = 0; i < MAX_BONE_COUNT; i++)
        {
            boneData.boneIndexes[i] = m_boneVertexBuffer[index].boneIndexes[i];
            boneData.weights[i] = m_boneVertexBuffer[index].weights[i];
        }

        // accumulate if bone already exists
        bool updated = false;
        for (int i = 0; i < MAX_BONE_COUNT; i++)
        {
            if (boneData.boneIndexes[i] == boneId)
            {
                boneData.weights[i] += weight;
                updated = true;
                break;
            }
        }

        // insert in empty slot
        if (!updated)
        {
            for (int i = 0; i < MAX_BONE_COUNT; i++)
            {
                if (boneData.boneIndexes[i] == -1)
                {
                    boneData.boneIndexes[i] = boneId;
                    boneData.weights[i] = weight;
                    updated = true;
                    break;
                }
            }
        }

        // replace smallest weight if all slots used and the incoming weight is larger
        if (!updated)
        {
            int smallestIndex = 0;
            float smallestWeight = boneData.weights[0];
            for (int i = 1; i < MAX_BONE_COUNT; i++)
            {
                if (boneData.weights[i] < smallestWeight)
                {
                    smallestWeight = boneData.weights[i];
                    smallestIndex = i;
                }
            }
            if (weight > smallestWeight)
            {
                boneData.boneIndexes[smallestIndex] = boneId;
                boneData.weights[smallestIndex] = weight;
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
	constexpr VertexBoneData boneData = { .boneIndexes{-1,-1,-1,-1 }, .weights{ 0,0,0,0 } };
	m_boneVertexBuffer.resize(size, boneData);
	m_inverseBinds.resize(size);
}

Animation* AnimatedModel::getAnimation(int index)
{
	if (index >= 0 && index < m_animations.size())
		return &m_animations[index];
	else
		return nullptr;
}

int AnimatedModel::getAnimationCount() const
{
	return (int)m_animations.size();
}

void AnimatedModel::addAnimation(const std::vector<Keyframe>& keyframes, float length, std::string name)
{
	/*std::cout << "Animation Name: " << name << std::endl;
	std::cout << "Nr of keyframes: " << keyframes.size() << std::endl;*/
	int id = (int)m_animations.size();
	m_animations.push_back(Animation(id, name, keyframes, length));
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

	// for each animation
	//		for each bone
				//transforms = transformsLocal * previousboneTransform;



    checkWeights();
	m_boneVertexBuffer.updateBuffer();
}

void AnimatedModel::checkWeights()
{
	//To check if the weights add up to 1 and normalize if not. Not in use right now. 
    float totalWeight;
	for (int i = 0; i < m_boneVertexBuffer.size(); i++)
	{
        totalWeight = 0.0f;
        for (int j = 0; j < MAX_BONE_COUNT; j++)
        {
            if (m_boneVertexBuffer[i].weights[j] > 0.0f)
                totalWeight += m_boneVertexBuffer[i].weights[j];
        }

        if (totalWeight > 0.0f)
        {
            for (int j = 0; j < MAX_BONE_COUNT; j++)
            {
                if (m_boneVertexBuffer[i].weights[j] > 0.0f)
                    m_boneVertexBuffer[i].weights[j] /= totalWeight;
            }
        }
	}
}

void AnimatedModel::update(float dt)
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

void AnimatedModel::fillPipelineInstance(PipelineInstance& instance) const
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

