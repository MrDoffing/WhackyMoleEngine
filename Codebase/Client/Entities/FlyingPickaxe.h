#pragma once
#include "gameobject.h"
#include "DrawableMesh.h"

class FlyingPickaxe : public GameObject
{
private:
	DrawableMesh m_mesh;

	float m_rotZ = 0.f;
	float3 m_velocity;
	float3 m_direction;
	float m_speedThrow = 12.f;
	float m_speedReturn = 8.f;
	float m_spinSpeed = 25.f;

	float3 m_returnDirection;
	float m_returnDist = 0.f;

	bool m_isReturning = false;

	GameObject* m_source = nullptr;

	ClientID m_clientId = CLIENT_ID_NULL; // owner

	struct LineParticle {
		float3 position;
		float lifetime;
	};
	std::vector<LineParticle> m_linesParticles;
	float m_lineSpawnRate = 100.f; // x per sec
	float m_spawnTimer = 0.f;
	const float m_lineLifetime = 0.25f;

	float3 getPickHeadPos() {
		return float3::Transform(float3(0, 11.5f, -7.4f) * 0.02f, m_mesh.getMatrix() * getMatrix());
	}

private:
	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void onCollision(GameObject* object) override;

	void init(float3 pos, float3 dir, GameObject* source, ClientID ownerId);

	FlyingPickaxe();
};