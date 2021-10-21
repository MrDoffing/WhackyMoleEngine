#include "pch.h"
#include "Events.h"
#include "PlayerClient.h"
#include "Graphics.h"
#include "Controls.h"
#include "Scene.h"

void PlayerClient::_draw(const float4x4& matrix)
{
	m_pickaxe.draw();

}

// Whenever player health gets changed we have to send out that information 
void PlayerClient::sendHealthToHUD()
{
	DelegatePlayerHealthEvent event;
	event.currentHealth = m_currentHealth;
	event.maxHealth = m_maxHealth;
	event.dispatch();
}

// Whenever player minerals gets changed we have to send out that information 
void PlayerClient::sendMineralsToHUD()
{
	DelegatePlayerInventoryEvent event;
	event.mineralAmount = m_minerals;
	event.dispatch();
}

PlayerClient::PlayerClient()
{
	m_onGround = false;
	m_alive = true;
	m_maxHealth = 100.0f;
	m_currentHealth = m_maxHealth;
	m_minerals = 0; // For testing purposes
	m_characterController = nullptr;

	m_pickaxe.setTransform(this->getPosition(), this->getRotation(), this->getScale());
	setId();
}

PlayerClient::~PlayerClient()
{
}

void PlayerClient::initialize()
{
	m_characterController = Physics::get()->createCharacterController(this, this);
	m_characterController->getActor()->userData = nullptr;
	m_characterController->getActor()->setName("Player");
}

void PlayerClient::update(double dt)
{
	m_pickaxe.setPosition(this->getPosition());
	m_pickaxe.update(dt);
	//scanForMinerals();
	onPickaxeSwing();
	
	//Debug for sweep
	//if (Controls::controlPressed(Controls::DIG))
	//{
	//	Camera& camera = Graphics::getInstance()->getCamera(0);
	//	 dir = camera.getForward();
	//	debugPlay = true;
	//	delta = 0;
	//	float3 pos = this->getPosition();
	//	float offset = m_pickaxe.getOffset();
	//	float3 offsetPos = pos + (dir * offset);
	//	debugPos = offsetPos;
	//	
	//}

	//if (debugPlay == true)
	//{
	//	float range = m_pickaxe.getRange();
	//	float radius = m_pickaxe.getRadius();
	//	delta += dt;
	//	if (delta > range)
	//	{
	//		debugPlay = false;
	//	}
	//	
	//	debugPos += (dir * dt);
	//	Graphics::getInstance()->debugDraw_model(
	//		"Sphere.fbx",
	//		debugPos,
	//		float3(0.f, 0.f, 0.f),
	//		float3(radius, radius, radius),
	//		float3(0.f, 0.f, 0.f));
	//}
	
}

std::string PlayerClient::getName()
{
	return m_name;
}

float PlayerClient::getCurrentHealth() const
{
	return m_currentHealth;
}

float PlayerClient::getMaxHealth() const
{
	return m_maxHealth;
}

int PlayerClient::getId()
{
	return m_playerId;
}

int PlayerClient::getMinerals()
{
	return m_minerals;
}

bool PlayerClient::isOnGround()
{
	return m_onGround;
}

bool PlayerClient::isAlive()
{
	return m_alive;
}

void PlayerClient::respawn(float3 position)
{
	m_currentHealth = m_maxHealth;
	m_minerals = 0;
	setPosition(position);
	m_alive = true;

	sendHealthToHUD();
	sendMineralsToHUD();
}

void PlayerClient::takeDamage(float damage)
{
	m_currentHealth = m_currentHealth - damage;
	if (m_currentHealth < 0.0f)
	{
		m_currentHealth = 0.0f;
		m_alive = false;
	}
	sendHealthToHUD();
}

void PlayerClient::setName(std::string name)
{
	m_name = name;
}

void PlayerClient::setHealth(float maxHealth)
{
	m_maxHealth = maxHealth;
	sendHealthToHUD();
}

void PlayerClient::addHealth(float health)
{
	m_currentHealth += health;
	if (m_currentHealth > m_maxHealth)
	{
		m_currentHealth = m_maxHealth;
	}

	sendHealthToHUD();
}

void PlayerClient::setMinerals(int nrOfMinerals)
{
	m_minerals = nrOfMinerals;
	sendMineralsToHUD();
}

void PlayerClient::addMinerals(int nrOfMinerals)
{
	m_minerals = m_minerals + nrOfMinerals;
	sendMineralsToHUD();
}

void PlayerClient::setId()
{
	m_playerId = Client::getInstance()->getId();
}


void PlayerClient::move(float3 dir, float dt, physx::PxControllerFilters filter)
{
	physx::PxVec3 disp(dir.x, dir.y, dir.z);
	
	const physx::PxU32 flags = m_characterController->move(disp, 0.0001f, dt, filter);	// filter properties is right now set to NULL. elapsedTime doesn't seem to do anything

	// ex. check landing
	if (flags & physx::PxControllerCollisionFlag::eCOLLISION_DOWN)
	{
		m_onGround = true;
	}
	else
	{
		m_onGround = false;
	}
	physx::PxControllerFilters();
	physx::PxExtendedVec3 newPosition = m_characterController->getPosition();
	Transformation::setPosition(float3((float)newPosition.x, (float)newPosition.y, (float)newPosition.z));
}

void PlayerClient::setPosition(float3 position)
{
	Transformation::setPosition(position);
	m_characterController->setPosition(physx::PxExtendedVec3(position.x, position.y, position.z));
}

void PlayerClient::onShapeHit(const physx::PxControllerShapeHit& hit)
{
}

void PlayerClient::onControllerHit(const physx::PxControllersHit& hit)
{
}

void PlayerClient::onObstacleHit(const physx::PxControllerObstacleHit& hit)
{
}

physx::PxControllerBehaviorFlags PlayerClient::getBehaviorFlags(const physx::PxShape& shape, const physx::PxActor& actor)
{
	return physx::PxControllerBehaviorFlags();
}

physx::PxControllerBehaviorFlags PlayerClient::getBehaviorFlags(const physx::PxController& controller)
{
	return physx::PxControllerBehaviorFlags();
}

physx::PxControllerBehaviorFlags PlayerClient::getBehaviorFlags(const physx::PxObstacle& obstacle)
{
	return physx::PxControllerBehaviorFlags();
}

physx::PxRaycastBuffer PlayerClient::hitscanRay()
{
	physx::PxScene* scene = Physics::get()->getScene();

	Camera& camera = Graphics::getInstance()->getCamera(0);
	bool hit;

	physx::PxRaycastHit hitBuffer[50];
	physx::PxRaycastBuffer raycastHit(hitBuffer, 50);
	//physx::PxSphereGeometry sweepSphere(m_pickaxe.getRadius());
	float3 pos = this->getPosition();
	float3 dir = camera.getForward();
	float offset = m_pickaxe.getOffset();
	float3 offsetPos = pos + (dir * offset);
	physx::PxVec3 startPos(physx::PxVec3(offsetPos.x, offsetPos.y, offsetPos.z));
	physx::PxVec3 direction(dir.x, dir.y, dir.z);
	float range = m_pickaxe.getRange();
	hit = scene->raycast(startPos, direction, range, raycastHit);

	return raycastHit;
}

physx::PxSweepBuffer PlayerClient::hitscanSphere()
{
	physx::PxScene* scene = Physics::get()->getScene();

	Camera& camera = Graphics::getInstance()->getCamera(0);
	bool hit;

	physx::PxSweepHit hitBuffer[50];
	physx::PxSweepBuffer sweepHit(hitBuffer, 50);
	physx::PxSphereGeometry sweepSphere(m_pickaxe.getRadius());
	float3 pos = this->getPosition();
	float3 dir = camera.getForward();
	float offset = m_pickaxe.getOffset();
	float3 offsetPos = pos + (dir * offset);
	physx::PxTransform startPos(physx::PxVec3(offsetPos.x, offsetPos.y, offsetPos.z));
	physx::PxVec3 direction(dir.x, dir.y, dir.z);
	float range = m_pickaxe.getRange();
	hit = scene->sweep(sweepSphere, startPos, direction, range, sweepHit);

	

	return sweepHit;
}

physx::PxSweepBuffer PlayerClient::hitscanSphere( float radius, float offset, float range)
{
	physx::PxScene* scene = Physics::get()->getScene();
	Camera& camera = Graphics::getInstance()->getCamera(0);
	bool hit;

	physx::PxSweepBuffer sweepHit;
	physx::PxSphereGeometry sweepSphere(radius);
	float3 pos = this->getPosition();
	float3 dir = camera.getForward();
	float3 offsetPos = pos + (dir * offset);
	physx::PxTransform startPos(physx::PxVec3(offsetPos.x, offsetPos.y, offsetPos.z));
	physx::PxVec3 direction(dir.x, dir.y, dir.z);
	hit = scene->sweep(sweepSphere, startPos, direction, range, sweepHit);

	return sweepHit;
}

void PlayerClient::startPickaxeAnimation(bool start)
{
	m_pickaxe.startAnimation(start);
}

void PlayerClient::onPickaxeSwing()
{
	//Swing pixaxe
	if (Controls::controlPressed(Controls::DIG))
	{
		Scene* scene = SceneItem::getScene();
		startPickaxeAnimation(true);
		destroyTerrain();

		physx::PxRaycastBuffer raycastInfo = hitscanRay();
		if (raycastInfo.hasAnyHits())// If anything was hit
		{

			for (unsigned int i = 0; i < raycastInfo.getNbTouches(); i++) //Go through all the hits
			{
				if (raycastInfo.getTouch(i).actor->getName()) //Get Name of actor for printing 
				{
					std::string stringId = raycastInfo.getTouch(i).actor->getName();


					if (stringId.compare("mineral") == 0) //Hit a mineral, spawn a shard
					{
						ErrorLogger::log(stringId + " was hit");
						physx::PxRigidActor* actor = raycastInfo.getTouch(i).actor;
						if (actor->getType() == physx::PxActorType::eRIGID_STATIC)
						{
							physx::PxRigidStatic* staticActor = (physx::PxRigidStatic*)actor;
							if (staticActor->userData != nullptr)
							{
								Mineral* tempMineral = (Mineral*)staticActor->userData; //Fetch the pointer to the mineral from userdata.
								if (!tempMineral->isMarkedForDeletion())
								{
									addMinerals(1);
									//tempMineral->spawnShard();
									tempMineral->takeDamage(10);
									if (tempMineral->getHealth() <= 0)
									{

										tempMineral->markForDeletion();

										////How many shards to spawn on mineral destruction
										//for (int k = 0; k < 5; k++)
										//{
										//	tempMineral->spawnShard();
										//}
									}
								}
							}
						}
					}
				}
			}
		}

		//ErrorLogger::log("Start sweeping");
		physx::PxSweepBuffer hitInfo = hitscanSphere();
		if (hitInfo.hasAnyHits())// If anything was hit
		{

			for (unsigned int i = 0; i < hitInfo.getNbTouches(); i++) //Go through all the hits
			{
				if (hitInfo.getTouch(i).actor->getName()) //Get Name of actor for printing 
				{
					std::string stringId = hitInfo.getTouch(i).actor->getName();
					

		//			if (stringId.compare("mineral") == 0) //Hit a mineral, spawn a shard
		//			{
		//				ErrorLogger::log(stringId + " was hit");
		//				physx::PxRigidActor* actor = hitInfo.getTouch(i).actor;
		//				if (actor->getType() == physx::PxActorType::eRIGID_STATIC)
		//				{
		//					physx::PxRigidStatic* staticActor = (physx::PxRigidStatic*)actor;
		//					if (staticActor->userData != nullptr)
		//					{
		//						Mineral* tempMineral = (Mineral*)staticActor->userData; //Fetch the pointer to the mineral from userdata.
		//						if (!tempMineral->isMarkedForDeletion())
		//						{
		//							addMinerals(1);
		//							//tempMineral->spawnShard();
		//							tempMineral->takeDamage(10);
		//							if (tempMineral->getHealth() <= 0)
		//							{
		//								
		//								tempMineral->markForDeletion();

		//								////How many shards to spawn on mineral destruction
		//								//for (int k = 0; k < 5; k++)
		//								//{
		//								//	tempMineral->spawnShard();
		//								//}
		//							}
		//						}
		//					}
		//				}
		//			}
					if(stringId.compare("EnemyPlayer") == 0)
					{
						//Get the player id, set in userData in actor, also cast to dynamic actor
						physx::PxRigidActor* actor = hitInfo.getTouch(i).actor;
						if (actor->getType() == physx::PxActorType::eRIGID_DYNAMIC)
						{
							physx::PxRigidDynamic* dynamicActor = (physx::PxRigidDynamic*)actor;

							//If actor has server Id. 
							if (dynamicActor->userData != nullptr)
							{
								int id = (int)(INT64)dynamicActor->userData;
								//ErrorLogger::log("Id: " + std::to_string(id));
								Client::getInstance()->dealDamageToPlayer(id, 15);

								for (int j = 0; j < scene->m_enemyDummies.size(); j++)
								{
									if (id == scene->m_enemyDummies.at(j).getServerId())
									{
										scene->m_enemyDummies.at(j).setHit(true);
									}
								}
							}
						}
					}
				}
			
				
			}
		}
	}
}

void PlayerClient::destroyTerrain()
{
	Camera& camera = Graphics::getInstance()->getCamera(0);
	ExplosionData pickaxeDestruction;
	pickaxeDestruction.pos = camera.getPosition() + camera.getForward() * 0.3f;
	pickaxeDestruction.pos += camera.getUp() * 0.15f;
	pickaxeDestruction.radius = 0.4f;

	Scene* scene = SceneItem::getScene();
	scene->m_mc.destroySphere(pickaxeDestruction.pos, pickaxeDestruction.radius);
	Client::getInstance()->addExplosion(pickaxeDestruction);
}

void PlayerClient::scanForMinerals()
{
	physx::PxSweepBuffer hitInfo = hitscanSphere( 0.5f, 0.f, 0.001f); //scan in a sphere around player
	if (hitInfo.hasAnyHits())// If anything was hit
	{
		for (unsigned int i = 0; i < hitInfo.getNbAnyHits(); i++) //Go through all the hits
		{
			if (hitInfo.getAnyHit(i).actor->getName()) //Get Name of actor for printing 
			{
				std::string stringId = hitInfo.getAnyHit(i).actor->getName();
				if (stringId.compare("shard") == 0) //Hit a shard, pick up
				{
					
					physx::PxRigidActor* actor = hitInfo.getAnyHit(i).actor;
					if (actor->getType() == physx::PxActorType::eRIGID_DYNAMIC)
					{
						physx::PxRigidDynamic* dynamicActor = (physx::PxRigidDynamic*)actor;

						//If actor has server Id. 
						if (dynamicActor->userData != nullptr)
						{
							MineralShard* temp = (MineralShard*)dynamicActor->userData;
							if (!temp->isMarkedForDeletion())
							{
								addMinerals(1);
								temp->markForDeletion();
							}
						}
					}
				}
			}
		}
	}
}
