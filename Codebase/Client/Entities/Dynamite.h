#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"

class Dynamite : public GameObject
{
private:
	DrawableMesh m_model;

	//-------- PhysX stuff --------//
	bool m_physicsActive;

	physx::PxRigidDynamic* m_actor;
	//std::vector<physx::PxShape*> m_collisionMeshes;
	//-----------------------------//

	void _draw(const float4x4& matrix) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void update(double dt) override;
	//void attachCollisionMesh(physx::PxShape& shape);
	void activatePhysics(physx::PxScene* scene, physx::PxPhysics* physics);
	void throwAway(float3 force);

	Dynamite();
	~Dynamite();
};

