#include "pch.h"
#include "Dynamite.h"
#include "Graphics.h"

void Dynamite::_draw(const float4x4& matrix)
{
	//m_model.draw(matrix);
	Graphics::getInstance()->debugDraw_model(
		"sphere.fbx",
		this->getPosition(),
		this->getRotation(),
		float3(0.10f),
		m_color);
}

void Dynamite::explode()
{
	m_ignited = false;
	m_detonationCountDown = 0.0;
	m_haveExploded = true;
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
		setPosition(pos);
	}
	if (m_ignited)
	{
		m_detonationCountDown -= dt;
		if (m_detonationCountDown < 0.0)
			explode();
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
	//m_collisionMeshes.push_back(sphereCollisionMesh);

	m_actor->attachShape(*sphereCollisionMesh);
	physx::PxRigidBodyExt::updateMassAndInertia(*m_actor, 10.0f);
	scene->addActor(*m_actor);

	m_scene = scene;
}

void Dynamite::addForce(float3 force)
{
	physx::PxVec3 physForce(force.x, force.y, force.z);
	m_actor->addForce(physForce, physx::PxForceMode::eIMPULSE);
}

void Dynamite::setColor(float3 c)
{
	m_color = c;
}

void Dynamite::igniteFuse(double detonationTime)
{
	m_detonationCountDown = detonationTime;
	m_ignited = true;
}

bool Dynamite::haveExploded(Explosion& explosion)
{
	if (m_haveExploded)
	{
		explosion.position = getPosition();
		explosion.blastRadius = m_blastRadius;
		explosion.blastForce = m_blastForce;
	}

	return m_haveExploded;
}

Dynamite::Dynamite(float blastForce, float blastRadius)
{
	m_blastForce = blastForce;
	m_blastRadius = blastRadius;

	m_ignited = false;
	m_physicsActive = false;
	m_haveExploded = false;
	m_detonationCountDown = 0.0;

	setScale(0.1f);
	m_color = float3(1);
}

Dynamite::~Dynamite()
{
	if (m_scene != nullptr)
	{
		m_scene->removeActor(*m_actor);
	}
	// m_actor is not being realesed from physics scene?
}
