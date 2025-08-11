#pragma once
#include "AnimationRepository.h"
#include "Drawable.h"
#include "PipelineState.h"
#include "Outline.h"

enum RightArmAnimMode {
	Single,
	Looping,
	Freeze
};

class DrawableAnimation : public DrawableObject
{
public:
	enum RenderingSpace {
		ViewSpace = (1 << 0),
		WorldSpace = (1 << 1),
		ScanningSpace = (1 << 2)
	};
private:
	std::string m_fbxName = "";
	Resource<AnimatedModel> m_meshAnimation;
	
	bool m_renderingResourcesInitialized = false;
	ConstantBuffer<float4> m_cbuffer_color;
	std::shared_ptr<PipelineInstance> m_pipeInstance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_Animation);
	std::shared_ptr<PipelineInstance> m_pipeInstance_inViewspace = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_AnimationInViewspace);
	std::shared_ptr<PipelineInstance> m_pipeInstance_scanning = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_AnimationScanning);
	UINT m_renderingSpace = WorldSpace;

	ConstantBuffer<AnimatedModel::BoneBuffer> m_cbuffer_boneMatrices;
	
	//Animator variables
	Animation* m_currentAnimation = nullptr;
	float m_currentAnimationTime = 0.f;
	int m_currentKeyframeIndex = 0;
	float m_animationSpeed = 1.0f;
	float m_currentFrameTime = 0.f;
	Keyframe m_lastResult; 
	bool m_looping = false; // doesnt work for player specific implementation
	RightArmAnimMode m_rightArmMode = RightArmAnimMode::Single; // doesnt work for player specific implementation

	std::vector<Keyframe> m_currentKeyframes;

	Animation* m_blendAnimation = nullptr;
	float m_blendAnimationTime = 0.0f;
	int m_blendKeyframeIndex = 0;
	float m_blendMaxTime = 0.2f;

	Animation* m_mixAnimation = nullptr;
	float m_mixAnimationTime = 0.f;
	int m_mixKeyframeIndex = 0;
	Keyframe m_result;
	float m_timer = 0.f;
	float m_mixSpeed = 2.f;

	int m_boneIndex = 0;
	float4x4 m_boneMatrix;
	std::vector<int> m_childIndexes;
	bool m_moveBone = false;

	std::shared_ptr<OutlineRequest> m_outlineRequest = std::make_shared<OutlineRequest>();
	bool m_renderOutline = false;

	bool m_playerSpecificImplementation = false; // runs specific code if player animation

private:

	void fillPipelineInstance();

	float4x4 blendMatrix(const float4x4& a, const float4x4& b, float weight);
	void blendAnimation(const Keyframe& currentFrame, const Keyframe& blendFrame, float weight, Keyframe& result);

	void _draw(const float4x4& matrix);
public:
	DrawableAnimation();

	void setPlayerSpecificImplementation(bool state);

	void setColor(float3 color);
	void setColorAlpha(float visibility);
	void setLooping(bool looping);
	bool isLooping() const;
	bool isLoaded() const;
	/*
	Defines what space the geometry will be drawn in.
	Use enum DrawableAnimation::RenderingSpace to set space.
	RenderingSpace is default set to WorldSpace.
	*/
	void setRenderingSpace(UINT space);

	void update(double dt);
	void updateSimple(double dt); // simplified without animation transitions

	std::string getAnimationName() const;
	bool load(std::string fbxAnimationMeshName);

	bool isOngoing() const;

	void setAnimation(int id, float speed);
	void setAnimation(int id);
	void setAnimationTime(float time);
	float getAnimationTime() const;
	void setAnimationSpeed(float speed);
	float getAnimationSpeed() const;
	void setNextAnimation(int id, float speed);
	int getCurrentAnimationId();
	int getMixAnimationId();
	void moveBone(int index, float4x4 matrix);
	Bone* getBone(Bone* parentBone, int index);
	static void getChildIndices(Bone* parentBone, std::vector<int>& indexes);
	float getCurrentAnimationLastFrameTime() const;
	float getFrameTime() const;

	void setRightArmAnimation(int animId, float speed);
	void setRightArmMode(RightArmAnimMode mode);
	void resetRightArmAnimation();

	void setAnimationOnBone(int boneIndex, int animationIndex);
	std::shared_ptr<OutlineRequest> getOutline();
	void renderOutline(bool state);

	float4x4 getBoneMatrix(int boneId);
	float3 getBonePosition(int boneId);
	void getParentIndexes(Bone* childBone, std::vector<int>& indexes);

	void printMatrix(std::string name, float4x4 matrix );

	int interpolateAnimation(const Keyframe& currentFrame, const Keyframe& blendFrame, float weight, Keyframe& result);

	void imgui_properties();
};

