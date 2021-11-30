#include "GameObject.h"
#include "DrawableMesh.h"
#include "AudioController.h"
#include "TextureRepository.h"


#pragma once

class Powerup : public GameObject
{
public:
	enum PowerTypes { Cluster, QuickGrapple, QuickPick, nr_powerups };

private:
	const float m_grabDistance = 0.6f;
	PowerTypes m_powerupType = nr_powerups;
	float3 m_color = float3(1.f, 1.f, 1.f);
private:
	void _draw(const float4x4& matrix) override;

public:
	Powerup();
	~Powerup();
	void update(double dt) override;
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void setPowerupType(PowerTypes type);
	void setPowerupType(int type);
	PowerTypes getPowerupType() const;
	void setColorByType();
	static float3 getColorByType(PowerTypes type);
};

class PowerupBox : public GameObject
{
private:
	struct ObjectBufferData
	{
		float4 cb_color;
		float4 cb_refractionSettings;
	};
	Powerup::PowerTypes m_pickupType;
	const float m_maxHealth = 60;
	float m_health = m_maxHealth;
	
	DrawableMesh m_meshShell;
	DrawableMesh m_meshMineral;
	DrawableMesh m_meshPowerup;

	std::vector<std::string> m_meshFrameNamesShell = { "Geode_shell_0.fbx","Geode_shell_1.fbx","Geode_shell_2.fbx" };
	std::vector<std::string> m_meshFrameNamesMineral = { "Geode_mineral_0.fbx","Geode_mineral_0.fbx","Geode_mineral_0.fbx" };
	std::vector<std::string> m_meshFrameNamesPowerup = { "Sphere.fbx","Sphere.fbx","Sphere.fbx" };

	// Graphics
	std::shared_ptr<TextureResource> m_resource = TextureRepository::getInstance()->get("Crystal_normal_map.png");
	std::shared_ptr<PipelineInstance> m_pipelineInstance;
	ConstantBuffer<ObjectBufferData> m_objectBuffer;


	//Audio stuff
	std::vector<std::string> m_soundNames = { "mineral_hit_1" ,"mineral_hit_2" ,"mineral_hit_3" };
	SoundID m_mineralSound = -1;


private:
	void _draw(const float4x4& matrix) override;
	void onTransformChange() override;
	void fillPipeLineInstances();
	void initConstantBuffer();

public:
	PowerupBox();
	~PowerupBox();

	void setPowerupType(Powerup::PowerTypes type);
	Powerup::PowerTypes getPowerupType() const;
	void takeDamage(int damage, bool networkDamage = false);
	DirectX::BoundingBox getLocalBoundingBox() const override;
	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);
};