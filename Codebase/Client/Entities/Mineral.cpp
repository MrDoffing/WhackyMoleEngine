#include "pch.h"
#include "Mineral.h"
#include "Graphics.h"

Mineral::Mineral()
{
	m_health = 30;
	m_modelName = "Crystal1.fbx";
	this->setPosition(float3(0.f, 0.f, 0.f));
	this->setRotation(float3(0.f, 0.f, 0.f));
	m_color = float3(1.f, 1.f, 1.f);
}

Mineral::~Mineral()
{
	if (m_scene != nullptr)
	{
		m_scene->removeActor(*m_actor);
	}
}

void Mineral::_draw(const float4x4& matrix)
{
	Graphics::getInstance()->debugDraw_model(
		m_modelName,
		this->getPosition(),
		this->getRotation(),
		this->getScale(),
		m_color);
}

DirectX::BoundingBox Mineral::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void Mineral::update(double dt)
{
}

void Mineral::initActor(physx::PxPhysics* physics, physx::PxScene* scene)
{
	float3 position = this->getPosition();
	physx::PxVec3 pos(position.x, position.y, position.z);

	m_actor = physics->createRigidStatic(physx::PxTransform(pos));
	//m_actor->setRigidBodyFlag(physx::PxRigidBodyFlag::eKINEMATIC, true);
	physx::PxMaterial* tempMat = physics->createMaterial(0.5f, 0.5f, 0.6f);
	physx::PxShape* sphereCollisionMesh = physics->createShape(physx::PxSphereGeometry(0.2f), *tempMat, false);

	m_actor->attachShape(*sphereCollisionMesh);
	m_actor->setName("mineral");
	m_actor->userData = this;
	m_scene = scene;
	scene->addActor(*m_actor);
}

void Mineral::setModel(std::string modelName)
{
	m_modelName = modelName;
}

void Mineral::setColor(float3 color)
{
	m_color = color;
}

void Mineral::takeDamage(int damage)
{
	m_health -= damage;
}

int Mineral::getHealth()
{
	return m_health;
}

