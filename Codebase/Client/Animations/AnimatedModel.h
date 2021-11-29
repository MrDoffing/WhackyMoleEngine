#pragma once
#include "Mesh.h"
#include "Bone.h"
#include "Animation.h"
#include "PipelineState.h"

#define MAX_BONE_COUNT 4
#define MAX_BONE_MATRICES 64

class AnimatedModel : public Mesh
{
public: 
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
	ConstantBuffer<BoneBuffer> m_cbuffer_boneMatrices;

	std::shared_ptr<Bone> m_root = nullptr;
	int m_nrOfbones = 0;

	//Animations
	std::vector<Animation> m_animations;
	bool m_play = false;
	Animation* m_currentAnimation = nullptr;
	float m_currentAnimationTime = 0.f;
	int m_currentKeyframeIndex = 0; 
	
	Animation* m_blendAnimation = nullptr;
	float m_blendAnimationTime = 0.0f;
	int m_blendKeyframeIndex = 0;
	float m_blendMaxTime = 0.2f;

	bool m_blend = false;
	int m_nrOfFramesToBlend = 10;
	int m_framesBlended = 0;
 

public:
	AnimatedModel();
	~AnimatedModel();

	Bone* getRootBone();
	void setRootBone(std::shared_ptr<Bone>& root);
	int getBoneCount();
	void addBoneCount(int nrOfBones);

	void addBoneData(int cpIndex, float weight, int boneId);
	VertexBoneData& getBoneData(int pos);
	void reserveBoneVertexBuffer(const int size);
	void checkWeights();

	void addAnimation(std::vector<Keyframe>& keyframes, float length, std::string name);

	Animation getAnimation(int index);
	void setAnimation(int index);
	void setNextAnimation(const int index);
	Animation* getCurrentAnimation();
	int getCurrentAnimationId();

	void playAnimation();
	void playAnimation(int index);
	void update(float dt);

	bool load(std::string& fbxAnimationMeshName);
	void updateCBufferMatrices(Keyframe& keyframe);
	void updateCBufferMatrices(BoneBuffer& buffer);
	void setupFromData() override;
	void fillPipelineInstance(PipelineInstance& instance);

	void blendAnimation();
	void blendAnimation(Keyframe& currentFrame, Keyframe& blendFrame, float weight);

	float4x4 blendMatrix(float4x4& a, float4x4& b, float weight);


};