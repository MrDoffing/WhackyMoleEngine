#pragma once
#include "Mesh.h"
#include "Bone.h"
#include "Animation.h"
#define MAX_BONE_COUNT 4

class AnimatedModel : public Mesh
{
public: 
	//Additions for the vertex buffer, need to match the vertex list.
	struct BoneData
	{
		int boneIds[MAX_BONE_COUNT]; //The bone ids of the bones affecting the vertex. 3 or 4?
		float weights[MAX_BONE_COUNT]; //The weights for the 4 bones 
	};
private:

	VertexBuffer<BoneData> m_boneVertexBuffer;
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
	void addBoneData(int cpIndex, float weight, float boneId);
	BoneData getBoneData(int pos);
	void reserveBoneVertexBuffer();
	Animation getAnimation();
	void setAnimation(Animation animation);
	void addKeyframes(std::vector<Keyframe> keyframes, float length);


	void playAnimation();
	void update(float dt);

	void calculateCurrentPose();
	void interpolate();
	void calculateCurrentTime();
	void getNextKeyframe();
	void getLastKeyframe();
	void applyTransform(float4x4 currentPose, Bone* childBone, float4x4 currentTransform);


};