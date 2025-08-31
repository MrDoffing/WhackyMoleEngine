#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "PointLight.h"
#include "ParticleSystem.h"
#include "EnemyPlayer.h"
#include "TextureRepository.h"

class MineralShard : public GameObject
{
private:
	enum Message {
		Init,
		Transform,
		Force,
		Claim
	};
	bool m_initialized = false;
	bool m_claimed = false; // determines if shard is claimed by player (locally)
	bool m_static = false;
	float3 m_velocity;
	float m_gravity = 5;// 9.81
	PointLight m_light;
	float2 m_lightIntensityRange = float2(0.1f, 0.15f);
	float m_lightTimerOffset = RandomFloat();
	float m_lightTimer = 0;
	float m_lightWavesPerSec = 1.f;

	const float m_friction = 1.0f; // friction coefficient
	float m_slowdown = 1.f;
	double m_dtAccumulation = 0;

	const float m_pullDistance = 1.25f;
	const float m_grabDistance = 0.6f;

	std::shared_ptr<GameObject> m_targetEnemyPlayer;
	bool m_clientPlayerLocked = false;
	bool m_targetAquired = false;

	bool m_sleeping = false;

	std::string m_modelName = "";

	bool m_bugTarget = false;

	double m_claimableTimer = 0.0;
	double m_claimableDelay = 0.0;

	std::shared_ptr<ParticleSystem> m_sparkle;

	DrawableMesh m_mesh;

	// network syncing params
	float3 m_syncPosition; // position received from network (will interpolate to position)
	float m_syncTimer = 0.f;
	const float m_syncInterval = 1.f / 15.f;

	// Graphics
	struct ObjectBufferData	//it uses the same shader as Mineral
	{
		float4 cb_topColor;
		float4 cb_bottomColor;
		float4 cb_shineColor;
		float4 cb_refractionSetting;
	};
	std::shared_ptr<PipelineInstance> m_pipelineInstance;
	ConstantBuffer<ObjectBufferData> m_objectBuffer;
	Resource<Texture> m_texResource = TextureRepository::getInstance()->get("Crystal_normal_map.png", true);

	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

	void fillPipelineInstances();

	bool raycastWorld(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);

	void updatePhysics(double dt);

	void attemptToClaimForPlayer(I_Player* player, float3 position);

	void onInternalMessage(int type, DataStream& message) override;
	void onExternalMessage(int type, NetworkID networkId_sender, DataStream& message) override;

public:
	MineralShard(float3 pos = float3(0.f));
	DirectX::BoundingBox getLocalBoundingBox() const override;
	void onDestruction() override;

	void addForce(float3 force);
	void setVelocity(float3 velocity);
	float3 getVelocity() const;

	void setModel(std::string modelName);
	void setColor(Color color);
	std::string getModelName() const;
	Color getColor() const;

	void init(std::string modelName, float3 color);

	void wakeUp();
	bool isSleeping();

	bool isTargetForBug() const;
	void markAsBugTarget(bool state);

	void setClaimableDelay(double delay);
};

