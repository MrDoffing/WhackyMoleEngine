#pragma once
#include "GameObject.h"

class Mineral : public GameObject
{
private:
	int m_health;
	std::string m_modelName;
	float3 m_color;

	physx::PxRigidStatic* m_actor;
	physx::PxScene* m_scene;
	void _draw(const float4x4& matrix) override;
public:
	 Mineral();
	~Mineral();

	DirectX::BoundingBox getLocalBoundingBox() const override;
	void update(double dt) override;

	void initActor(physx::PxPhysics* physics, physx::PxScene* scene);
	void setModel(std::string modelName);
	void setColor(float3 color);
	void takeDamage(int damage);
	int getHealth();
};