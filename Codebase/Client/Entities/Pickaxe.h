#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"

struct meleeWeaponSettings
{
	float hitSphereRadius = 0.2f;
	float offset = 0.05f;
	float range = 0.6f;
};

struct AnimationNode
{
	//float3 position;
	DirectX::SimpleMath::Quaternion rotation;
	float speed = 1.0f;
};

struct PickaxeAnimation
{
	bool playing = false;
	float t = 0.0f;
	float speed = 1.0f;
	std::vector<AnimationNode> nodes;
};

class Pickaxe : public DrawableObject, public SceneItem
{
private:
	DrawableMesh m_mesh;
	meleeWeaponSettings m_pickaxeSettings;
	PickaxeAnimation m_swingAnimation;
	AnimationNode m_currentNode, m_nextNode;
	unsigned int m_nodeIndex;

	bool m_enemy; // (Default: false)

	void _draw(const float4x4& matrix) override;

public:
	Pickaxe();
	~Pickaxe();

	DirectX::BoundingBox getLocalBoundingBox() const override;

	void setTransform(float3 pos, DirectX::SimpleMath::Quaternion rot, float3 scale);
	void startAnimation(bool start);
	void load(std::string meshName);
	bool isAnimationPlaying() const;
	bool isAttacking() const;

	//Utility functions for weapon settings with default values
	void setPickaxeSettings(float hitSphereRadius, float offset, float range);
	void setPickaxeRadius(float hitSphereRadius);
	void setPickaxeoffset(float offset);
	void setPickaxeRange(float range);

	float getRadius();
	float getOffset();
	float getRange();

	//Mark that the pickaxe belongs to an enemy
	void setEnemy(bool state = true);

	void update(double dt);
};