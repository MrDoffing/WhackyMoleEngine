#include "pch.h"
#include "EnemyPlayer.h"
#include "Graphics.h"
#include "Camera.h"
#include "Physics.h"

EnemyPlayer::EnemyPlayer(int id, float3 pos, float3 rot, float3 dir, float3 color, float health) : GameObject(Identifier::GetClassID<EnemyPlayer>())
{
	m_modelName = "Player.fbx";
	m_id = id;
	this->setPosition(pos);
	this->setRotation(rot);
	m_dir = dir;
	m_color = color;
	m_scale = 1.0f;
	m_health = health;

	m_pickaxe.setTransform(this->getPosition(), this->getRotation(), this->getScale());
	m_pickaxe.setEnemy();
	m_grapplingHook.usePullForce(false);
}

EnemyPlayer::EnemyPlayer() : GameObject(Identifier::GetClassID<EnemyPlayer>())
{
	m_modelName = "Player.fbx";
	m_color = float3(1.f, 1.f, 1.f);
	m_scale = 0.5f;

	m_pickaxe.setTransform(this->getPosition(), this->getRotation(), this->getScale());
	m_pickaxe.setEnemy();
	m_grapplingHook.usePullForce(false);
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

void EnemyPlayer::setDig(bool state)
{
	m_digging = state;
}

void EnemyPlayer::setGrapple(bool state)
{
	m_grappling = state;
}

void EnemyPlayer::updateHealth(float newHealth)
{
	if (newHealth < m_health)
	{
		m_takeDamageSound = AudioController::getInstance()->play("squek");
	}
	m_health = newHealth;
}

void EnemyPlayer::takeDamage(float newHealth, float distanceToPlayer)
{
	if (newHealth < m_health)
	{
		//Damage taken
		AudioController* AO = AudioController::getInstance();
		m_takeDamageSound = AO->play("squeak");
		AO->scaleVolumeByDistance(m_takeDamageSound, distanceToPlayer, 1.f, 15.f);
	}
	m_health = newHealth;
}

void EnemyPlayer::_draw(const float4x4& matrix)
{
	Graphics::getInstance()->debugDraw_model(
		m_modelName,
		this->getPosition() + (float3(0, -0.28f, 0)),
		this->getRotation(),
		float3(m_scale, m_scale, m_scale),
		m_color);

	m_pickaxe.draw();
	m_grapplingHook.draw();
}

void EnemyPlayer::initActor()
{
	Physics* physics = Physics::get();
	physx::PxPhysics* physicsBase = physics->getPhysicsBase();

	float3 position = this->getPosition();
	physx::PxVec3 pos(position.x, position.y, position.z);

	m_actor = physicsBase->createRigidDynamic(physx::PxTransform(pos));
	physx::PxShape* sphereCollisionMesh = physics->createCapsule(0.1f, 0.15f, float3(0.5f, 0.5f, 0.6f));

	m_actor->attachShape(*sphereCollisionMesh);
	sphereCollisionMesh->release();

	physx::PxRigidBodyExt::updateMassAndInertia(*m_actor, 10.0f);
	setActorName();
	m_actor->userData = (void* POINTER_32)m_id;
	physics->addActor(m_actor);
}

void EnemyPlayer::initialize(Scene* sc)
{
	m_grapplingHook.link(sc);
}

void EnemyPlayer::update(double dt)
{
	//PxActor follow the dummy
	float3 pos = this->getPosition();
	float4 quat = ToQuaternion(this->getRotation());
	physx::PxTransform transform(physx::PxVec3(pos.x, pos.y, pos.z), physx::PxQuat(quat.x, quat.y, quat.z, quat.w));
	m_actor->setGlobalPose(transform);

	if (m_hit)
	{
		m_color = float3(0.0f, 1.f, 0.f); // should probably flash red but networks default color is red so use green for now
		m_timer -= (3.0f * (float)dt);

		if (m_timer < 0)
		{
			m_hit = false;
			m_timer = 1.f;
		}
	}

	//Pickaxe
	float3 groundpos = this->getPosition() + this->getUp() * float3(0, -0.28f, 0);
	m_pickaxe.setPosition(groundpos + this->getRight() * 0.15f + this->getUp() * 0.2f);
	m_pickaxe.setRotation(getRotation());
	
	if (m_digging)
		m_pickaxe.startAnimation(true);
	m_pickaxe.update(dt);

	// Grappling Hook
	m_grapplingHook.setPosition(groundpos + this->getRight() * 0.1f + this->getUp() * 0.4f + this->getForward() * -0.1f);
	m_grapplingHook.setRotation(getRotation());
	if (m_grappling)
	{
		m_grapplingHook.activate();

	}
	m_grapplingHook.update(dt);
}

DirectX::BoundingBox EnemyPlayer::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void EnemyPlayer::setColor(float3 color)
{
	m_color = color;
}

int EnemyPlayer::getId()
{
	return m_id;
}

void EnemyPlayer::setHit(bool hit)
{
	m_hit = hit;
}


