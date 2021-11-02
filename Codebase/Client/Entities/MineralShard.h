#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "PointLight.h"
#include "ParticleSystem.h"
#include "EnemyPlayer.h"

class MineralShard : public GameObject
{
private:
	bool m_static = false;
	float3 m_velocity;
	float m_gravity = 5;// 9.81
	PointLight m_light;
	float2 m_lightRadiusRange = float2(1, 2);
	float m_lightTimerOffset = RandomFloat();
	float m_lightTimer = 0;
	float m_lightWavesPerSec = 1.f;

	const float m_friction = 0.5f;
	float m_slowdown = 1.f;
	double m_dtAccumulation = 0;

	const float m_pullDistance = 2.f;
	const float m_grabDistance = 0.5f;

	std::shared_ptr<GameObject> m_targetEnemyPlayer;
	bool m_clientPlayerLocked = false;
	bool m_targetAquired = false;

	bool m_sleeping = false;
	bool m_useCollision = true;

	std::shared_ptr<ParticleSystem> m_sparkle;

	DrawableMesh m_mesh;
	void _draw(const float4x4& matrix) override;

public:
	MineralShard(float3 pos = float3(0.f));
	~MineralShard();

	DirectX::BoundingBox getLocalBoundingBox() const override;
	void update(double dt) override;

	void addForce(float3 force);
	void setVelocity(float3 velocity);

	void setModel(std::string modelName);
	void setColor(float3 color);
	void init(std::string modelName, float3 color);

};

