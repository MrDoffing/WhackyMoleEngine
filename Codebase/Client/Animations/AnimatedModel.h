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
private:

	VertexBuffer<VertexBoneData> m_boneVertexBuffer;
	ConstantBuffer<BoneBuffer> m_cbuffer_boneMatrices;
	Bone* m_root = nullptr;
	int m_nrOfbones = 0;

	bool m_play = false;
	std::vector<Animation> m_animations;
	float m_currentAnimationTime = 0;
 

public:
	AnimatedModel();
	~AnimatedModel();

	Bone* getRootBone();
	void setRootBone(Bone* root);
	void addBoneData(int cpIndex, float weight, int boneId);
	VertexBoneData getBoneData(int pos);
	void reserveBoneVertexBuffer();
	Animation getAnimation();
	void setAnimation(Animation animation);
	void addKeyframes(std::vector<Keyframe> keyframes, float length);
	int getBoneCount();
	void addBoneCount(int nrOfBones);
	void updateCBufferMatrices(/*Keyframe keyframe*/);
	void setupFromData() override;

	void playAnimation();
	void update(float dt);

	void calculateCurrentPose();
	void interpolate();
	void calculateCurrentTime();
	void getNextKeyframe();
	void getLastKeyframe();
	void applyTransform(float4x4 currentPose, Bone* childBone, float4x4 currentTransform);

	bool load(std::string fbxAnimationMeshName);

	void fillPipelineInstance(PipelineInstance& instance);

};