#include "pch.h"
#include "MineralShard.h"
#include "Graphics.h"
#include "Physics.h"

MineralShard::MineralShard() : GameObject(Identifier::GetClassID<MineralShard>(), PhysicsType::Dynamic)
{
	m_modelName = "Cube.fbx";
	m_color = float3(0.f, 0.f, 1.f);
	Taggable::attachTag(Tag::Tag_Pushable);
}

MineralShard::MineralShard(float3 pos) : GameObject(Identifier::GetClassID<MineralShard>(), PhysicsType::Dynamic)
{
	m_modelName = "Cube.fbx";
	this->setPosition(pos);
	this->setScale(float3(0.05f, 0.05f, 0.05f));
	m_color = float3(0.f, 0.f, 1.f);
	Taggable::attachTag(Tag::Tag_Pushable);
}

MineralShard::~MineralShard()
{
	physx::PxScene* scene = Physics::get()->getScene();
	if (scene != nullptr)
		Physics::get()->removeActor(m_actor);
}

void MineralShard::_draw(const float4x4& matrix)
{
	Graphics::getInstance()->debugDraw_model(
		m_modelName,
		this->getPosition(),
		this->getRotation(),
		this->getScale(),
		m_color);
}

DirectX::BoundingBox MineralShard::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void MineralShard::update(double dt)
{
	//m_actor->wakeUp();
	physx::PxVec3 physPos = m_actor->getGlobalPose().p;
	physx::PxQuat physQuat = m_actor->getGlobalPose().q;
	float3 pos = float3(physPos.x, physPos.y, physPos.z);
	float4 quat = float4(physQuat.x, physQuat.y, physQuat.z, physQuat.w);
	float3 rot = ToEulerAngles(quat);
	setPosition(pos);
	setRotation(rot);
}

void MineralShard::initActor()
{
	float3 position = this->getPosition();
	physx::PxVec3 pos(position.x, position.y, position.z);

	m_actor = Physics::get()->getPhysicsBase()->createRigidDynamic(physx::PxTransform(pos));

	physx::PxShape* boxCollisionShape = Physics::get()->createBox(float3(0.05f / 2, 0.05f / 2, 0.05f / 2), float3(0.5f, 0.5f, 0.5f));

	m_actor->attachShape(*boxCollisionShape);
	physx::PxRigidBodyExt::updateMassAndInertia(*m_actor, 10.0f);
	m_actor->setName("shard");
	m_actor->userData = this;

	Physics::get()->addActor(m_actor);
	boxCollisionShape->release();
}

void MineralShard::setModel(std::string modelName)
{
	m_modelName = modelName;
}

void MineralShard::setColor(float3 color)
{
	m_color = color;
}



