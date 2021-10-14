#include "pch.h"
#include "EnemyPlayer.h"
#include "Graphics.h"

EnemyPlayer::EnemyPlayer(int id, float3 pos, float3 rot, float3 dir, float3 color)
{
	m_modelName = "Sphere.fbx";
	m_id = id;
	this->setPosition(pos);
	this->setRotation(rot);
	m_dir = dir;
	m_color = color;
	m_scale = 0.5f;

}

EnemyPlayer::EnemyPlayer()
{
	m_modelName = "Player.fbx";
	m_color = float3(1.f, 1.f, 1.f);
	m_scale = 0.5f;
}

EnemyPlayer::~EnemyPlayer()
{
	//m_actor->release();
}

void EnemyPlayer::setId(int id)
{
	m_id = id;
}

void EnemyPlayer::setActorName()
{

	m_actor->setName("An EnemyPlayer");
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
		float3(m_scale, m_scale, m_scale),
		m_color);
}

void EnemyPlayer::initActor(physx::PxPhysics* physics, physx::PxScene* scene)
{
	float3 position = this->getPosition();
	physx::PxVec3 pos(position.x, position.y, position.z);

	m_actor = physics->createRigidDynamic(physx::PxTransform(pos));
	//m_actor->setRigidBodyFlag(physx::PxRigidBodyFlag::eKINEMATIC, true);
	physx::PxMaterial* tempMat = physics->createMaterial(0.5f, 0.5f, 0.6f);
	physx::PxShape* sphereCollisionMesh = physics->createShape(physx::PxSphereGeometry(m_scale), *tempMat, false);

	m_actor->attachShape(*sphereCollisionMesh);
	physx::PxRigidBodyExt::updateMassAndInertia(*m_actor, 10.0f);
	setActorName();
	scene->addActor(*m_actor);
}

void EnemyPlayer::update(double dt)
{
	if (!m_addForce) //PxActor should follow the dummy
	{
		float3 pos = this->getPosition();
		float4 quat = ToQuaternion(this->getRotation());
		physx::PxTransform transform(physx::PxVec3(pos.x, pos.y, pos.z), physx::PxQuat(quat.x, quat.y, quat.z, quat.w));
		m_actor->setGlobalPose(transform);
	}
	else
	{
		m_actor->wakeUp();
		physx::PxVec3 physPos = m_actor->getGlobalPose().p;
		physx::PxQuat physQuat = m_actor->getGlobalPose().q;
		float3 pos = float3(physPos.x, physPos.y, physPos.z);
		float4 quat = float4(physQuat.x, physQuat.y, physQuat.z, physQuat.w);
		float3 rot = ToEulerAngles(quat);
		this->setPosition(pos);
		this->setRotation(rot);
	}
}

DirectX::BoundingBox EnemyPlayer::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}
