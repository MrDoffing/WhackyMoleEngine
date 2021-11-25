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
	struct BoneBuffer {
		float4x4 boneMatrices[MAX_BONE_MATRICES];
	};
	std::vector< VertexBoneData> connections;
	std::vector< BoneBuffer> transforms;

private:

	VertexBuffer<VertexBoneData> m_boneVertexBuffer;
	ConstantBuffer<BoneBuffer> m_cbuffer_boneMatrices;
	Bone* m_root = nullptr;
	int m_nrOfbones = 0;

	
	std::vector<Animation> m_animations;

	bool m_play = false;
	Animation* m_currentAnimation = nullptr;
	float m_currentAnimationTime = 0.f;
	int m_currentKeyframeIndex = 0; 
	float m_currentTimeStamp = 0.f; 
 

public:
	AnimatedModel();
	~AnimatedModel();

	Bone* getRootBone();
	void setRootBone(Bone* root);
	int getBoneCount();
	void addBoneCount(int nrOfBones);

	void addBoneData(int cpIndex, float weight, int boneId);
	VertexBoneData getBoneData(int pos);
	void reserveBoneVertexBuffer(const int size);
	void checkWeights();

	Animation getAnimation();
	void setAnimation(int index);

	void addKeyframes(std::vector<Keyframe>& keyframes, float length, std::string name);

	void playAnimation();
	void update(float dt);

	void calculateCurrentPose();
	void interpolate();
	void calculateCurrentTime();
	void getNextKeyframe();
	void getLastKeyframe();
	void applyTransform(float4x4& currentPose, Bone* childBone, float4x4& currentTransform);

	bool load(std::string& fbxAnimationMeshName);
	void updateCBufferMatrices(Keyframe& keyframe);
	void setupFromData() override;
	void fillPipelineInstance(PipelineInstance& instance);

};