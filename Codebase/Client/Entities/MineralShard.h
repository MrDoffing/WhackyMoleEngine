#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "PointLight.h"
#include "ParticleSystem.h"

class MineralShard : public GameObject
{
private:
	bool m_static = false;
	float3 m_velocity;
	float m_gravity = 9.81f;
	PointLight m_light;
	float2 m_lightRadiusRange = float2(1, 2);
	float m_lightTimerOffset = RandomFloat();
	float m_lightTimer = 0;
	float m_lightWavesPerSec = 1.f;

	const float m_bounceReflection = 0.5f;
	double m_dtAccumulation = 0;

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

