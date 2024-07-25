#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "AudioController.h"
#include "NetworkUtility.h"
#include "TextureRepository.h"
#include "PointLight.h"
#include "SoundEntity.h"

class Powerup : public GameObject
{
public:
	static const std::vector<std::string> m_meshFrameNamesPowerup;

private:
	const float m_grabDistance = 0.6f;
	PowerupType m_powerupType = PowerupType::FastPick;
	float3 m_color = float3(1.f, 1.f, 1.f);
	DrawableMesh m_mesh;

	NetworkID m_networkId = NETWORK_ID_NULL;

	SoundEntity m_sound_pickup;

private:
	void _draw(const float4x4& matrix) override;

public:
	Powerup();
	~Powerup();
	
	void update(double dt) override;  // updates rotation
	DirectX::BoundingBox getLocalBoundingBox() const override;

	NetworkID getNetworkId();
	void setNetworkId(NetworkID id);

	void setPowerupType(PowerupType type);
	PowerupType getPowerupType() const;
	void setColorByType();
	static float3 getColorByType(PowerupType type);
};

class PowerupBox : public GameObject
{
private:
	struct ObjectBufferData
	{
		float4 cb_color;
		float4 cb_refractionSettings;
	};
	PowerupType m_pickupType;
	const float m_maxHealth; // max health is given from contructor. Note that server handles how much health a geode has (currently set in Lobby.cpp).
	float m_health;
	
	DrawableMesh m_meshShell;
	DrawableMesh m_meshMineral;
	DrawableMesh m_meshPowerup;
	PointLight m_light;

	std::vector<std::string> m_meshFrameNamesShell = { "Geode_shell_0.fbx","Geode_shell_1.fbx","Geode_shell_2.fbx" };
	std::vector<std::string> m_meshFrameNamesMineral = { "Geode_mineral_0.fbx","Geode_mineral_0.fbx","Geode_mineral_0.fbx" };

	// Graphics
	Resource<Texture> m_texResource = TextureRepository::getInstance()->get("Crystal_normal_map.png", true);
	std::shared_ptr<PipelineInstance> m_pipelineInstance;
	ConstantBuffer<ObjectBufferData> m_objectBuffer;


	// Audio stuff
	std::vector<std::string> m_soundNames = { "mineral_hit_1" ,"mineral_hit_2" ,"mineral_hit_3" };

	// Rainbow
	float m_rainbowInterpValue = 0.f;
	float m_rainbowSpeed = 2.f;
	UINT m_rainbowInterpSource = 0;
	const float c_lightIntensityOrigin = 1.f;

	// box shake variables
	float m_shakeDuration = 0;
	float m_shakeIntensity = 0;
	float m_shakeFade = 0;
	float3 m_shake = float3(0, 0, 0);

	NetworkID m_networkId = NETWORK_ID_NULL;

	PowerupType m_type = PowerupType::FastPick;


private:
	void _draw(const float4x4& matrix) override;
	void onTransformChange() override;
	void fillPipeLineInstances();
	void initConstantBuffer();
	void initLight();
	void updateColor(float3 color);
	void shake();

public:
	PowerupBox(float maxHealth = 1.f);
	~PowerupBox();
		
	void update(double dt) override;  // updates rainbow color

	float3 getCenterPosition() const;
	NetworkID getNetworkId();
	void setNetworkId(NetworkID id);

	PowerupType getPowerupType();
	void setType(PowerupType type);

	void takeDamage(int damage, bool networkDamage = false);
	DirectX::BoundingBox getLocalBoundingBox() const override;
	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);
};