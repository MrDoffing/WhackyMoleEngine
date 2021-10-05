#include "pch.h"
#include "Dynamite.h"

void Dynamite::_draw(const float4x4& matrix)
{
	m_model.draw(matrix);
}

DirectX::BoundingBox Dynamite::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void Dynamite::update(double dt)
{
	if (m_physicsActive) 
	{
		physx::PxVec3 physPos = m_actor->getGlobalPose().p;
		float3 pos = float3(physPos.x, physPos.y, physPos.z);
		m_model.setPosition(pos);
	}
}

//void Dynamite::attachCollisionMesh(physx::PxShape& shape)
//{
//	m_actor->attachShape(shape);
//	m_collisionMeshes.push_back(&shape);
//}

void Dynamite::activatePhysics(physx::PxScene* scene, physx::PxPhysics* physics)
{
	m_physicsActive = true;

	float3 position = getPosition();
	physx::PxVec3 pos(position.x, position.y, position.z);

	m_actor = physics->createRigidDynamic(physx::PxTransform(pos));
	physx::PxMaterial* tempMat = physics->createMaterial(0.5f, 0.5f, 0.6f);
	physx::PxShape* sphereCollisionMesh = physics->createShape(physx::PxSphereGeometry(0.1f), *tempMat, false);
	m_collisionMeshes.push_back(sphereCollisionMesh);

	m_actor->attachShape(*sphereCollisionMesh);
	physx::PxRigidBodyExt::updateMassAndInertia(*m_actor, 10.0f);
	scene->addActor(*m_actor);
}

Dynamite::Dynamite()
{
	m_physicsActive = false;
	m_model.load("sphere.fbx");
	setScale(0.1f);
	GameObject::createCollisionMesh("cube.fbx");
}
