#include "pch.h"
#include "Dynamite.h"
#include "Graphics.h"
#include "Scene.h"

void Dynamite::_draw(const float4x4& matrix)
{
	Graphics::getInstance()->debugDraw_model(
		m_modelName,
		this->getPosition(),
		this->getRotation(),
		this->getScale(),
		m_currentColor);
}

void Dynamite::explode()
{
	m_ignited = false;
	m_detonationCountDown = 0.0;
	m_haveExploded = true;

	// TODO: check if player was within the explosion
	// TODO: if yes, calculate distance to explosion and add that to player health
	Scene* scene = SceneItem::getScene();
	scene->m_player.takeDamage(5.0f);
	scene->m_player.addMinerals(3);

	scene->m_mc.damageSphere(getPosition(), m_blastRadius, 180);
	markForDeletion(); // delete object

	float3 explosionDir;
	const std::vector<std::shared_ptr<GameObject>>* dynamites = scene->getGameObjects<Dynamite>();
	for (size_t iDyn = 0; iDyn < dynamites->size(); iDyn++)
	{
		Dynamite* dynamite = static_cast<Dynamite*>(dynamites->at(iDyn).get());
		if (dynamite == this || dynamite->isMarkedForDeletion())
			continue; // skip
		explosionDir = dynamites->at(iDyn)->getPosition() - getPosition();
		if (explosionDir.Length() <= m_blastRadius) {
			explosionDir.Normalize();
			dynamite->addForce(explosionDir * m_blastForce);
		}
	}
}

DirectX::BoundingBox Dynamite::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void Dynamite::update(double dt)
{
	if (m_physicsActive)
	{
		m_actor->wakeUp();
		physx::PxVec3 physPos = m_actor->getGlobalPose().p;
		physx::PxQuat physQuat = m_actor->getGlobalPose().q;
		float3 pos = float3(physPos.x, physPos.y, physPos.z);
		float4 quat = float4(physQuat.x, physQuat.y, physQuat.z, physQuat.w);
		float3 rot = ToEulerAngles(quat);
		setPosition(pos);
		setRotation(rot);
	}
	if (m_ignited)
	{
		m_detonationCountDown -= dt;

		if (m_flashingWarningColor) 
		{
			m_curFlashTime += dt;

			if (m_curFlashTime >= m_flashTime) 
			{
				m_currentColor = m_color;
				m_curFlashTime = 0.0f;
				m_flashingWarningColor = false;

				m_flashPoint /= 2.0f;
			}
		}
		else if (m_detonationTime != 0.0 && m_detonationCountDown / m_detonationTime <= m_flashPoint)
		{
			m_flashingWarningColor = true;
			m_currentColor = m_flashColor;
		}

		if (m_detonationCountDown <= 0.0)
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
	physx::PxMaterial* tempMat = physics->createMaterial(0.5f, 0.5f, 0.5f);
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
	m_currentColor = c;
}

float3 Dynamite::getColor() const
{
	return m_color;
}

void Dynamite::setOwner(int id)
{
	m_owner = id;
}

int Dynamite::getOwner() const
{
	return m_owner;
}

void Dynamite::igniteFuse(double detonationTime)
{
	m_detonationTime = detonationTime;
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
	m_flashingWarningColor = false;
	m_detonationCountDown = 0.0;
	m_detonationTime = 0.0;
	m_flashPoint = 0.5f;
	m_flashTime = 0.15f;
	m_curFlashTime = 0.0f;

	m_modelName = "Bomb.fbx";
	
	m_color = float3(1);
	m_currentColor = m_color;
	m_flashColor = float3(1.0f, 0.25f, 0.25f);

	Taggable::attachTag(Tag::Tag_Dynamite);
	Identifier::setupClassID<Dynamite>();
}

Dynamite::~Dynamite()
{
	if (m_scene != nullptr)
	{
		m_scene->removeActor(*m_actor);
	}
	// m_actor is not being realesed from physics scene?
}
