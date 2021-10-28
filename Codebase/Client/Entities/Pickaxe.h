#pragma once
#include "GameObject.h"

struct meleeWeaponSettings
{
	float hitSphereRadius = 0.2f;
	float offset = 0.05f;
	float range = 0.6f;
};

//struct hitAnimation
//{
//	bool play = false;
//	bool rewind = false;
//	float t = 0;
//	float3 startRot = float3(-5.5f, 0.f, 0.f);
//	float3 endRot = float3(-4.5f, 0.f, 0.f);
//};

// --------------- Test Animation ---------------
struct AnimationNode
{
	//float3 position;
	float3 rotation;
	float speed = 1.0f;
};

struct Animation
{
	bool playing = false;
	bool rewind = false;
	float t = 0.0f;
	std::vector<AnimationNode> nodes;
};
// ----------------------------------------------

class Pickaxe : public GameObject
{
private:
	meleeWeaponSettings m_pickaxeSettings;
	//hitAnimation m_animationParameters;
	

	// --------------- Test Animation ---------------
	Animation m_swingAnimation;
	AnimationNode m_currentNode, m_nextNode;
	unsigned int m_nodeIndex;
	// ----------------------------------------------


	bool m_enemy = false;

	void _draw(const float4x4& matrix) override;
public:
	Pickaxe();
	~Pickaxe();

	DirectX::BoundingBox getLocalBoundingBox() const override;
	void update(double dt) override;

	void setTransform(float3 pos, float3 rot, float3 scale);
	void startAnimation(bool start);
	bool isAnimationPlaying() const;
	bool isAttacking() const;

	//Utility functions for weapon settings with default values
	void setPickaxeSettings(float hitSphereRadius = 0.2f, float offset = 0.5f, float range = 1.0f);
	void setPickaxeRadius(float hitSphereRadius = 0.2f);
	void setPickaxeoffset(float offset = 0.5f);
	void setPickaxeRange(float range = 1.0f);

	float getRadius();
	float getOffset();
	float getRange();

	//Mark that the pickaxe belongs to an enemy
	void setEnemy();

};