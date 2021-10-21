#include "pch.h"
#include "Dynamite.h"
#include "Graphics.h"
#include "Profiler.h"
#include "Physics.h"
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

	markForDeletion(); // delete object

	Scene* scene = SceneItem::getScene();

	float3 explosionPosition = getPosition();

	Scene::ExplodingLight expLight;
	expLight.m_expLight.setDiffuseColor(getColor() * 2.0f);
	expLight.m_expLight.setSpecularColor(float3(1.f, 1.f, 1.f));
	expLight.m_expLight.setPosition(explosionPosition);
	expLight.m_expLight.setRadius(5.f);
	scene->m_explodingLights.push_back(expLight);

	if (getOwner() == Client::getInstance()->getId())
	{
		scene->m_mc.damageSphere(explosionPosition, m_blastRadius, 180);

		//Send the explosion to the server
		ExplosionData exp;
		exp.pos = explosionPosition;
		exp.radius = m_blastRadius;
		Client::getInstance()->addExplosion(exp);
	}

	// If player is within explosition raditus
	float bombDistance = DirectX::SimpleMath::Vector3::Distance(scene->m_player.getPosition(), explosionPosition);
	if (bombDistance <= m_blastRadius)
	{
		// Player takes damage based on how close they where to the bomb
		float damage = m_blastRadius - bombDistance;
		scene->m_player.takeDamage(damage * 50.0f);
	}

	checkForMinerals();

	float3 explosionDir;
	const std::vector<std::shared_ptr<Dynamite>>* dynamites = scene->getGameObjects<Dynamite>();
	for (size_t iDyn = 0; iDyn < dynamites->size(); iDyn++)
	{
		Dynamite* dynamite = dynamites->at(iDyn).get();
		if (dynamite == this || dynamite->isMarkedForDeletion())
			continue; // skip
		explosionDir = dynamite->getPosition() - getPosition();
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

void Dynamite::activatePhysics()
{
	m_physicsActive = true;

	float3 position = getPosition();
	physx::PxVec3 pos(position.x, position.y, position.z);

	m_actor = Physics::get()->getPhysicsBase()->createRigidDynamic(physx::PxTransform(pos));
	physx::PxShape* sphereCollisionShape = Physics::get()->createSphere(0.1f, float3(0.5f, 0.5f, 0.5f));

	m_actor->attachShape(*sphereCollisionShape);
	physx::PxRigidBodyExt::updateMassAndInertia(*m_actor, 10.0f);
	m_actor->setName("Dynamite");
	m_actor->userData = this;
	Physics::get()->addActor(m_actor);
	sphereCollisionShape->release();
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

physx::PxSweepBuffer Dynamite::hitscanSphere()
{
	physx::PxScene* scene = Physics::get()->getScene();

	Camera& camera = Graphics::getInstance()->getCamera(0);
	bool hit;

	physx::PxSweepHit hitBuffer[50];
	physx::PxSweepBuffer sweepHit(hitBuffer, 50);
	physx::PxSphereGeometry sweepSphere(m_blastRadius);
	float3 pos = this->getPosition();
	float3 dir = this->getForward();

	physx::PxTransform startPos(physx::PxVec3(pos.x, pos.y, pos.z));
	physx::PxVec3 direction(dir.x, dir.y, dir.z);
	float range = 0;
	hit = scene->sweep(sweepSphere, startPos, direction, range, sweepHit);
	return sweepHit;
}

void Dynamite::checkForMinerals()
{
	physx::PxSweepBuffer hitInfo = hitscanSphere();
	if (hitInfo.hasAnyHits())// If anything was hit
	{
		for (unsigned int i = 0; i < hitInfo.getNbTouches(); i++) //Go through all the hits
		{
			if (hitInfo.getTouch(i).actor != nullptr)
			{
				if (hitInfo.getTouch(i).actor->userData != nullptr) //Get Name of actor for printing 
				{
					GameObject* temp = (GameObject*)hitInfo.getTouch(i).actor->userData;

					if (temp->getClassID() != -1)
					{
						if (temp->getClassID() == Identifier::GetClassID<Mineral>())
						{
							Mineral* tempMineral = (Mineral*)hitInfo.getTouch(i).actor->userData; //Fetch the pointer to the mineral from userdata.

							if (!tempMineral->isMarkedForDeletion())
							{
								giveMineralToPlayer();
								tempMineral->takeDamage(40);
								if (tempMineral->getHealth() <= 0)
								{
									tempMineral->markForDeletion();
									return;
								}
							}
						}
					}
				
					//std::string stringId = hitInfo.getTouch(i).actor->getName();


					//if (stringId.compare("mineral") == 0) //Hit a mineral, spawn a shard
					//{
						//ErrorLogger::log(stringId + " was hit");
						//physx::PxRigidActor* actor = hitInfo.getTouch(i).actor;
						//if (actor->getType() == physx::PxActorType::eRIGID_STATIC)
						//{
						//	physx::PxRigidStatic* staticActor = (physx::PxRigidStatic*)actor;
						//	if (staticActor->userData != nullptr)
						//	{
						//		Mineral* tempMineral = (Mineral*)staticActor->userData; //Fetch the pointer to the mineral from userdata.
						//		if (!tempMineral->isMarkedForDeletion())
						//		{
						//			giveMineralToPlayer();
						//			tempMineral->takeDamage(30);
						//			if (tempMineral->getHealth() <= 0)
						//			{
						//				tempMineral->markForDeletion();
						//			}
						//		}
						//	}
						//}
					//}
				}
			}
		}
	}

}

void Dynamite::giveMineralToPlayer()
{

	Scene* scene = SceneItem::getScene();
	int id = getOwner();

	if (id == scene->m_player.getId())
	{
		scene->m_player.addMinerals(1);
	}
}

Dynamite::Dynamite(float blastForce, float blastRadius) : GameObject(Identifier::GetClassID<Dynamite>())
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

	Taggable::attachTag(Tag::Tag_Pushable);
}



Dynamite::~Dynamite()
{
	physx::PxScene* scene = Physics::get()->getScene();
	if (scene != nullptr)
		Physics::get()->removeActor(m_actor);
}
