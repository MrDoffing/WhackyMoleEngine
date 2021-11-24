#include "GameObject.h"
#include "DrawableMesh.h"

#pragma once

class Powerup : public GameObject
{
public:
	enum PowerTypes { Cluster, SpiderMan, QuickPick, nr_powerups };

private:
	const float m_grabDistance = 0.6f;

private:
	void _draw(const float4x4& matrix) override;

public:
	Powerup();
	~Powerup();
	void update(double dt) override;
	DirectX::BoundingBox getLocalBoundingBox() const override;
};

class PowerupBox : public GameObject
{
private:
	const float m_maxHealth = 60;
	float m_health = m_maxHealth;

	DrawableMesh m_mesh;
	std::vector<std::string> m_meshFrameNames = { "cube.fbx","cube.fbx","cube.fbx" };

private:
	void _draw(const float4x4& matrix) override;
	void onTransformChange() override;
public:
	PowerupBox();
	~PowerupBox();

	void takeDamage(int damage, bool networkDamage = false);
	DirectX::BoundingBox getLocalBoundingBox() const override;
	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);
};