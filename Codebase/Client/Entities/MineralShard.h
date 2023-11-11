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
	bool m_static = false;
	float3 m_velocity;
	float m_gravity = 5;// 9.81
	PointLight m_light;
	float2 m_lightRadiusRange = float2(0.4f, 0.7f);
	float m_lightTimerOffset = RandomFloat();
	float m_lightTimer = 0;
	float m_lightWavesPerSec = 1.f;

	float3 m_targetPos = float3(0, 0, 0);

	const float m_friction = 0.8f;
	float m_slowdown = 1.f;
	double m_dtAccumulation = 0;

	const float m_pullDistance = 1.25f;
	const float m_grabDistance = 0.6f;

	std::shared_ptr<GameObject> m_targetEnemyPlayer;
	bool m_clientPlayerLocked = false;
	bool m_targetAquired = false;

	bool m_sleeping = false;
	bool m_useCollision = true;

	std::string m_modelName = "";
	ClientID m_ownerId = CLIENT_ID_NULL;
	NetworkID m_dropId = NETWORK_ID_NULL;

	bool m_bugTarget = false;

	std::shared_ptr<ParticleSystem> m_sparkle;

	DrawableMesh m_mesh;

	// Graphics
	struct ObjectBufferData
	{
		float4 cb_color;
		float4 cb_refractionSetting;
	};
	std::shared_ptr<PipelineInstance> m_pipelineInstance;
	ConstantBuffer<ObjectBufferData> m_objectBuffer;
	std::shared_ptr<TextureResource> m_resource = TextureRepository::getInstance()->get("Crystal_normal_map.png");

	void _draw(const float4x4& matrix) override;

	void fillPipelineInstances();

	bool raycastWorld(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);

public:
	MineralShard(float3 pos = float3(0.f));
	void onDestruction() override;

	void update(double dt) override;

	void lerpToPos(float3 pos);
	void jumpToPos(float3 pos);

	DirectX::BoundingBox getLocalBoundingBox() const override;

	void addForce(float3 force);
	void setVelocity(float3 velocity);

	void setModel(std::string modelName);
	void setColor(float3 color);
	void setDropId(NetworkID id);
	void setOwnerId(ClientID id);
	NetworkID getDropId() const;
	ClientID getOwnerId() const;
	std::string getModelName() const;
	float3 getColor() const;
	void init(std::string modelName, float3 color);

	void wakeUp();
	bool isSleeping();

	bool isTargetForBug() const;
	void markAsBugTarget(bool state);

};

