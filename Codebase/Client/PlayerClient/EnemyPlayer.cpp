#include "pch.h"
#include "EnemyPlayer.h"
#include "Graphics.h"

EnemyPlayer::EnemyPlayer()
{
	m_modelName = "Sphere.fbx";
}

EnemyPlayer::~EnemyPlayer()
{
}

void EnemyPlayer::setId(int id)
{
	m_id = id;
}

void EnemyPlayer::setActorName()
{
	std::string stringId = std::to_string(m_id);
	m_actor->setName(stringId.c_str());
}

void EnemyPlayer::setData(int id, float3 pos, float3 rot, float3 dir, float3 color)
{
	m_id = id;
	this->setPosition(pos);
	this->setRotation(rot);

}

void EnemyPlayer::_draw(const float4x4& matrix)
{
	Graphics::getInstance()->debugDraw_model(
		m_modelName,
		this->getPosition(),
		this->getRotation(),
		this->getScale(),
		float3(0.f,0.f,0.f));
}

void EnemyPlayer::initActor(physx::PxPhysics* physics, physx::PxScene* scene)
{
	float3 position = this->getPosition();
	physx::PxVec3 pos(position.x, position.y, position.z);

	m_actor = physics->createRigidDynamic(physx::PxTransform(pos));
	physx::PxMaterial* tempMat = physics->createMaterial(0.5f, 0.5f, 0.6f);
	physx::PxShape* sphereCollisionMesh = physics->createShape(physx::PxSphereGeometry(0.1f), *tempMat, false);

	m_actor->attachShape(*sphereCollisionMesh);
	physx::PxRigidBodyExt::updateMassAndInertia(*m_actor, 10.0f);
	scene->addActor(*m_actor);
}

void EnemyPlayer::update(double dt)
{
}

DirectX::BoundingBox EnemyPlayer::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}
