#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"

struct Explosion
{
	float3 position = float3(0.0f, 0.0f, 0.0f);
	float blastRadius = 0.0f;
	float blastForce = 0.0f;
};

class Dynamite : public GameObject
{
private:
	DrawableMesh m_model;
	bool m_ignited;
	bool m_haveExploded;
	double m_detonationCountDown;
	float m_blastRadius;
	float m_blastForce;

	//-------- PhysX stuff --------//
	bool m_physicsActive;

	physx::PxRigidDynamic* m_actor;
	//std::vector<physx::PxShape*> m_collisionMeshes;
	//-----------------------------//

	void _draw(const float4x4& matrix) override;
	void explode();

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void update(double dt) override;
	//void attachCollisionMesh(physx::PxShape& shape);
	void activatePhysics(physx::PxScene* scene, physx::PxPhysics* physics);
	void throwAway(float3 force);
	void igniteFuse(double detonationTime);
	bool haveExploded(Explosion& explosion) const;

	Dynamite(float blastForce = 300.0f, float blastRadius = 1.0f);
	~Dynamite();
};

