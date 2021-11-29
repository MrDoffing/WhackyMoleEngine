#include "GameObject.h"
#include "DrawableMesh.h"
#include "AudioController.h"

#pragma once

class Powerup : public GameObject
{
public:
	//enum PowerTypes { Cluster, QuickGrapple, QuickPick, nr_powerups };

private:
	const float m_grabDistance = 0.6f;
	int m_powerupType = 0;
	float3 m_color = float3(1.f, 1.f, 1.f);

	int m_networkId = -1;
private:
	void _draw(const float4x4& matrix) override;

public:
	Powerup();
	~Powerup();
	void update(double dt) override;
	DirectX::BoundingBox getLocalBoundingBox() const override;

	int getNetworkId();
	void setNetworkId(int id);

	void setPowerupType(int type);
	int getPowerupType() const;
	void setColorByType();
};

class PowerupBox : public GameObject
{
private:
	const float m_maxHealth = 60;
	float m_health = m_maxHealth;

	DrawableMesh m_mesh;
	std::vector<std::string> m_meshFrameNames = { "cube.fbx","cube.fbx","cube.fbx" };
	//Audio stuff
	std::vector<std::string> m_soundNames = { "mineral_hit_1" ,"mineral_hit_2" ,"mineral_hit_3" };
	SoundID m_mineralSound = -1;

	int m_networkId = -1;

	int m_type;


private:
	void _draw(const float4x4& matrix) override;
	void onTransformChange() override;
public:
	PowerupBox();
	~PowerupBox();

	int getNetworkId();
	void setNetworkId(int id);

	int getPowerupType();
	void setType(int type);


	void takeDamage(int damage, bool networkDamage = false);
	DirectX::BoundingBox getLocalBoundingBox() const override;
	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);
};