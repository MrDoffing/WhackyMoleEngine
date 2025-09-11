#pragma once
#include "Mesh.h"
#include "Bone.h"
#include "Animation.h"
#include "PipelineState.h"

#define MAX_BONE_COUNT 4
#define MAX_BONE_MATRICES 99 //Should be nrOfBones instead, the mole has 87 bones atm and is our largest object.

class AnimatedModel : public Mesh
{
public: 
	std::vector<float4x4> m_inverseBinds;
	//Additions for the vertex buffer, need to match the vertex list.
	struct VertexBoneData
	{
		int boneIndexes[MAX_BONE_COUNT]; //The bone ids of the bones affecting the vertex. 3 or 4?
		float weights[MAX_BONE_COUNT]; //The weights for the 4 bones 
	};
	struct BoneBuffer
	{
		float4x4 boneMatrices[MAX_BONE_MATRICES];
	};
	
private:
	VertexBuffer<VertexBoneData> m_boneVertexBuffer;
	//ConstantBuffer<BoneBuffer> m_cbuffer_boneMatrices;

	std::shared_ptr<Bone> m_root = nullptr;
	int m_nrOfbones = 0;

	//Animations
	std::vector<Animation> m_animations;


public:
	AnimatedModel();
	~AnimatedModel();

	Bone* getRootBone();
	void setRootBone(std::shared_ptr<Bone>& root);
	int getBoneCount();
	void addBoneCount(int nrOfBones);

	void addInverseBind(float4x4 mat, int index);
	void addBoneData(int cpIndex, float weight, int boneId);
	VertexBoneData& getBoneData(int pos);
	void reserveBoneVertexBuffer(const int size);
	void checkWeights();

	void addAnimation(const std::vector<Keyframe>& keyframes, float length, std::string name);
	Animation* getAnimation(int index);
	int getAnimationCount() const;

	void update(float dt);

	bool load(std::string& fbxAnimationMeshName);
	void updateCBufferMatrices(Keyframe& keyframe, ConstantBuffer<AnimatedModel::BoneBuffer>& cbuffer_boneMatrices);
	void setupFromData() override;
	void fillPipelineInstance(PipelineInstance& instance) const;

	float4x4 blendMatrix(float4x4& a, float4x4& b, float weight);


};