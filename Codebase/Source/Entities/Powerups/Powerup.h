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
	enum Message
	{
		Init,
		Remove
	};

	bool m_claimed = false;
	const float m_grabDistance = 0.6f;
	PowerupType m_powerupType = PowerupType::Nuke;
	float3 m_color = float3(1.f, 1.f, 1.f);
	DrawableMesh m_mesh;

	SoundEntity m_sound_pickup;

private:
	void _draw(const float4x4& matrix) override;
	void _update(float dt) override;

	void onInternalMessage(int type, DataStream& message) override;
	void updateAnimation(float dt);

	void setMesh(PowerupType type);
	void setPowerupType(PowerupType type);
	void setColorByType(PowerupType type);

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	PowerupType getPowerupType() const;
	static float3 getColorByType(PowerupType type);

	struct InitParams
	{
		PowerupType type;
	};
	void init(const InitParams& params);

	Powerup();
	~Powerup();
};

inline DataStream& operator<<(DataStream& stream, const Powerup::InitParams& params) {
	stream << (UINT32)params.type;
	return stream;
}
inline DataStream& operator>>(DataStream& stream, Powerup::InitParams& params) {
	UINT32 type;
	stream >> type;
	params.type = (PowerupType)type;
	return stream;
}

class PowerupBox : public GameObject
{
private:
	enum Message {
		Init,
		TakeDamage
	};

	const float m_maxHealth = 30.f;
	float m_health = m_maxHealth;
	
	DrawableMesh m_meshShell;
	DrawableMesh m_meshMineral;
	DrawableMesh m_meshPowerup;
	PointLight m_light;

	std::vector<std::string> m_meshFrameNamesShell = { "Geode_shell_0.fbx","Geode_shell_1.fbx","Geode_shell_2.fbx" };
	std::vector<std::string> m_meshFrameNamesMineral = { "Geode_mineral_0.fbx","Geode_mineral_0.fbx","Geode_mineral_0.fbx" };

	// Graphics
	struct ObjectBufferData //it uses the same shader as Mineral
	{
		float4 cb_topColor;
		float4 cb_bottomColor;
		float4 cb_shineColor;
		float4 cb_refractionSettings;
	};
	ConstantBuffer<ObjectBufferData> m_objectBuffer;
	Resource<Texture> m_texResource = TextureRepository::getInstance()->get("Crystal_normal_map.png", true);
	std::shared_ptr<PipelineInstance> m_pipelineInstance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_Mineral);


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

	PowerupType m_type = PowerupType::Nuke;

	size_t m_protectedAreaId = 0;

private:
	void _draw(const float4x4& matrix) override;
	void _update(float dt) override;  // updates rainbow color

	void onInternalMessage(int type, DataStream& message) override;

	void onTransformChange() override;
	void fillPipeLineInstances();
	void initConstantBuffer();
	void initLight();
	void updateColor(float3 color);
	void shake();

	void setMeshPowerup(PowerupType type);
	void setType(PowerupType type);

	void onDestruction() override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	float3 getCenterPosition() const;
	PowerupType getPowerupType();

	void takeDamage(float damage, bool networkDamage = false);
	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);

	struct InitParams
	{
		PowerupType type;
	};
	void init(const InitParams& params);

	PowerupBox();
	~PowerupBox();
};

inline DataStream& operator<<(DataStream& stream, const PowerupBox::InitParams& params) {
	stream << (UINT32)params.type;
	return stream;
}
inline DataStream& operator>>(DataStream& stream, PowerupBox::InitParams& params) {
	UINT32 type;
	stream >> type;
	params.type = (PowerupType)type;
	return stream;
}