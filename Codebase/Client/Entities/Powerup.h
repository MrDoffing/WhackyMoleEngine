#include "GameObject.h"
#include "DrawableMesh.h"

#pragma once

class Powerup : public GameObject
{
public:
	enum PowerTypes { Cluster, SpiderMan, QuickPick, nr_powerups };

private:

private:
	void _draw(const float4x4& matrix) override;

public:
	Powerup();
	~Powerup();
	DirectX::BoundingBox getLocalBoundingBox() const override {
		return DirectX::BoundingBox
		();
	};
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
public:
	PowerupBox();
	~PowerupBox();

	void fillPipelineInstances();

	void setHitBox();
	void takeDamage(int damage, bool networkDamage = false);
	DirectX::BoundingBox getLocalBoundingBox() const override {
		return m_mesh.getLocalBoundingBox();
	};

};