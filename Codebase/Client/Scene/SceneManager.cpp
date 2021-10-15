#include "pch.h"
#include "SceneManager.h"
#include "Graphics.h"
#include "Controls.h"

#include "Client.h"

void SceneManager::gameModeUpdate(IO* io, float dt)
{
	if (io->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE)
	{
		Camera& camera = Graphics::getInstance()->getCamera(0);
		// Movement
		float3 movement = float3(
			float(io->keyDown(DirectX::Keyboard::D) - io->keyDown(DirectX::Keyboard::A)),
			float(io->keyDown(DirectX::Keyboard::Space) - io->keyDown(DirectX::Keyboard::LeftShift)),
			float(io->keyDown(DirectX::Keyboard::W) - io->keyDown(DirectX::Keyboard::S)));

		float3 playerMovement = float3(
			float(io->keyDown(DirectX::Keyboard::D) - io->keyDown(DirectX::Keyboard::A)),
			float(io->keyDown(DirectX::Keyboard::Space)),
			float(io->keyDown(DirectX::Keyboard::W) - io->keyDown(DirectX::Keyboard::S)));
		float3 forward = camera.getForward();
		forward.y = 0;
		forward.Normalize();
		float3 right = camera.getRight();
		const float playerMovementSpeed = 3.f;

		float3 displacement = forward * playerMovement.z * playerMovementSpeed +
			right * playerMovement.x * playerMovementSpeed;


		static bool cameraMode = true;
		if (IO::keyPressed(DirectX::Keyboard::G))
			cameraMode = !cameraMode;

		if (cameraMode)
		{
			// for jumping
			static float verticalVector = 0;
			if (playerMovement.y && m_scene.m_player.isOnGround())
			{
				verticalVector = 4.f;
			}
			else if (m_scene.m_player.isOnGround())
			{
				verticalVector = 0.f;
			}
			else
			{
				float gravity = 9.82f;
				verticalVector -= gravity * (float)dt;
			}
			displacement.y = verticalVector;

			// all movement
			m_scene.m_player.move(displacement * (float)dt, (float)dt);
			camera.setPosition(m_scene.m_player.getPosition());
		}
		else
		{
			camera.move(camera.getRight() * movement.x * m_cameraMovementSpeed * float(dt));
			camera.move(camera.getUp() * movement.y * m_cameraMovementSpeed * float(dt));
			camera.move(camera.getForward() * movement.z * m_cameraMovementSpeed * float(dt));

			//Player movment - Player model moves after camera atm
			float3 camPos = camera.getPosition();
			m_scene.m_player.setPosition(float3(camPos));
		}



		// Rotation (delta time should not be applied here)
		DirectX::XMINT2 mouseMovement = io->getMouseMovement();
		float3 rotation = camera.getRotation();
		rotation.y += (mouseMovement.x * m_cameraRotationSpeed);
		rotation.x += (mouseMovement.y * m_cameraRotationSpeed);
		rotation.x = Clamp(rotation.x, 0.999f * -DirectX::XM_PI / 2, 0.999f * DirectX::XM_PI / 2);
		camera.setRotation(rotation);
		//Rotate player with the camera
		//m_scene.m_player.setRotation(rotation);


		// Create dynamite
		if (Controls::controlPressed(Controls::THROW))
		{
			float3 dynamitePos = camera.getPosition() + camera.getForward() / 2.f;
			m_scene.m_heldDynamite = std::make_shared<Dynamite>();
			m_scene.m_heldDynamite->setPosition(dynamitePos);
			m_scene.m_heldDynamite->setColor(m_scene.m_player.getColor());
			m_scene.m_heldDynamite->setOwner(m_scene.m_player.getId());
			//m_scene.m_testDynamite.setPosition(dynamitePos);
		}
		// Cook dynamite
		else if (m_scene.m_heldDynamite != nullptr && Controls::controlDown(Controls::THROW))
		{
			float3 dynamitePos = camera.getPosition() + camera.getForward() / 2.f;
			m_scene.m_heldDynamite->setPosition(dynamitePos);
		}
		// Throw dynamite
		if (Controls::controlReleased(Controls::THROW))
		{
			float3 forwardVec = camera.getForward();
			float3 dynamitePos = camera.getPosition() + forwardVec / 2.f;
			m_scene.m_heldDynamite->setPosition(dynamitePos);
			m_scene.m_heldDynamite->activatePhysics(m_scene.m_physics.getScene(), m_scene.m_physics.getPhysics());
			m_scene.m_heldDynamite->addForce(forwardVec * 0.2f);
			m_scene.m_heldDynamite->igniteFuse(3.0);
			m_scene.m_dynamites.push_back(m_scene.m_heldDynamite);

			m_scene.m_heldDynamite = nullptr;

			BombMovement bomb;
			bomb.positions = dynamitePos;
			bomb.directions = forwardVec;

			Client::getInstance()->addBomb(bomb);
		}


		// Death laser
		/*if (IO::mouseDown(IO::MouseButton::RIGHT))
		{
			float3 laserDir = camera.getForward();
			laserDir.Normalize();
			float3 laserPos = camera.getPosition();
			float radius = 0.4f;
			for (float i = 0; i < 15; i++)
			{
				m_scene.m_mc.destroySphere(laserPos, radius);
				laserPos += laserDir * 0.05f;
			}
		}*/
		// Heat ray
		//if (IO::mouseDown(IO::MouseButton::LEFT))
		//{
		//	float3 laserDir = camera.getForward();
		//	laserDir.Normalize();
		//	float3 laserPos = camera.getPosition();
		//	float radius = 0.4f;
		//	double b = 0.99;

		//	const float meltCoolDown = 0.005f;
		//	static float meltCoolDownTimer = 0;
		//	meltCoolDownTimer -= (float)dt;
		//	if (meltCoolDownTimer < 0)
		//	{
		//		meltCoolDownTimer += meltCoolDown;
		//		for (double i = 0; i < 15; i++)
		//		{
		//			m_scene.m_mc.damageSphere(laserPos, radius, (char)2);
		//			//m_scene.m_mc.damageSphere(laserPos, radius, (char)(dt * (30.0 + 80.0 / ((i - b) * (i - b)))));
		//			laserPos += laserDir * 0.05f;
		//		}
		//	}
		//}
	}
}

void SceneManager::cheeseSlicer()
{
	if (IO::keyPressed(DirectX::Keyboard::K))
		m_scene.m_slicer.m_interValue = 0;
}

void SceneManager::updateEnemies(double dt)
{
	std::vector<Enemy>* enemies = Client::getInstance()->getEnemies();

	bool enemyExists = false;
	for (int i = 0; i < enemies->size(); i++)
	{
		enemies->at(i).pos += enemies->at(i).dir * 60.f * (float)dt;

		enemyExists = false;
		for (int j = 0; j < m_scene.m_enemyDummies.size(); j++)
		{
			if (m_scene.m_enemyDummies.at(j).getID() == enemies->at(i).id)
			{
				enemyExists = true;

				m_scene.m_enemyDummies.at(j).setPosition(enemies->at(i).pos);
				m_scene.m_enemyDummies.at(j).setRotation(enemies->at(i).rot);
				m_scene.m_enemyDummies.at(j).setColor(enemies->at(i).color); //This feels stupid
				m_scene.m_enemyDummies.at(j).update(dt);
			}
		}

		if (!enemyExists && enemies->at(i).id != m_scene.m_player.getId())
		{
			EnemyPlayer newEnemy(enemies->at(i).id, enemies->at(i).pos, enemies->at(i).rot, enemies->at(i).dir, enemies->at(i).color);
			newEnemy.initActor(m_scene.m_physics.getPhysics(), m_scene.m_physics.getScene());
			m_scene.m_enemyDummies.push_back(newEnemy);
		}
	}
}

void SceneManager::updateBombs(double dt)
{
	std::vector<BombMovement>* bombs = Client::getInstance()->getBombPositions();
	int k = 0;

	while (bombs->size() > 0)
	{
		if (bombs->at(bombs->size() - 1).bombId != Client::getInstance()->getId())
		{
			std::shared_ptr<Dynamite> tempBomb = std::make_shared<Dynamite>();
			float3 pos = bombs->at(bombs->size() - 1).positions;
			pos.y -= 0.1f; //More natural, only for demo so... !REMOVE ME!
			tempBomb->setPosition(pos);
			tempBomb->activatePhysics(m_scene.m_physics.getScene(), m_scene.m_physics.getPhysics());
			tempBomb->setColor(bombs->at(bombs->size() - 1).color);
			tempBomb->setOwner(bombs->at(bombs->size() - 1).bombId);
			tempBomb->addForce(bombs->at(bombs->size() - 1).directions * 0.2f);
			tempBomb->igniteFuse(3.0f);

			m_scene.m_dynamites.push_back(tempBomb);
		}

		bombs->pop_back();

		k++;
		if (k > 50)
		{
			ErrorLogger::logWarning("Warning! Testing State -> updateBombs(), Too many iterations from while loop! Clearing vector.");
			bombs->clear();
			break;
		}
	}

	Explosion explosion;
	auto it = m_scene.m_dynamites.begin();
	while (it != m_scene.m_dynamites.end())
	{
		(*it)->update(dt);
		if ((*it)->haveExploded(explosion))
		{
			Scene::ExplodingLight expLight;
			expLight.m_expLight.setDiffuseColor((*it)->getColor() * 2.0f);
			expLight.m_expLight.setSpecularColor(float3(1.f, 1.f, 1.f));
			expLight.m_expLight.setPosition(explosion.position);
			expLight.m_expLight.setRadius(5.f);
			m_scene.m_explodingLights.push_back(expLight);

			// TODO: check if player was within the explosion
			// TODO: if yes, calculate distance to explosion and add that to player health
			m_scene.m_player.takeDamage(5.0f);
			m_scene.m_player.addMinerals(3);

			if ((*it)->getOwner() == Client::getInstance()->getId())
			{
				m_scene.m_mc.damageSphere(explosion.position, explosion.blastRadius, 180);

				//Send the explosion to the server
				ExplosionData exp;
				exp.pos = explosion.position;
				exp.radius = explosion.blastRadius;
				Client::getInstance()->addExplosion(exp);
			}

			it = m_scene.m_dynamites.erase(it);

			float3 explosionDir;
			for (unsigned int i = 0; i < m_scene.m_dynamites.size(); i++)
			{
				explosionDir = m_scene.m_dynamites[i]->getPosition() - explosion.position;
				if (explosionDir.Length() <= explosion.blastRadius)
				{
					explosionDir.Normalize();
					m_scene.m_dynamites[i]->addForce(explosionDir * explosion.blastForce);
				}
			}
		}
		else
			++it;
	}

	for (size_t i = 0; i < m_scene.m_explodingLights.size(); i++)
	{
		m_scene.m_explodingLights.at(i).m_expTimer -= dt;

		if (m_scene.m_explodingLights.at(i).m_expTimer <= 0)
		{
			m_scene.m_explodingLights.erase(m_scene.m_explodingLights.begin() + i);
		}
	}
}

void SceneManager::updateNetworkTerrainDamage()
{
	std::vector<ExplosionData>* explosion = Client::getInstance()->getExplosionPositions();

	int k = 0;
	while (explosion->size() > 0)
	{
		if (explosion->at(explosion->size() - 1).explosionId != Client::getInstance()->getId())
		{
			m_scene.m_mc.destroySphere(explosion->at(explosion->size() - 1).pos, explosion->at(explosion->size() - 1).radius);
		}
		explosion->pop_back();

		k++;
		if (k > 50)
		{
			ErrorLogger::logWarning("Warning! Testing State -> updateMC(), Too many iterations from while loop! Clearing vector.");
			explosion->clear();
			break;
		}
	}
}

void SceneManager::updateShards(double dt)
{
	for (size_t i = 0; i < m_scene.m_shards.size(); i++)
	{
		m_scene.m_shards.at(i)->update(dt);
	}

}

void SceneManager::onPickaxeSwing()
{
	if (Controls::controlPressed(Controls::DIG))
	{
		m_scene.m_player.startPickaxeAnimation(true);
		Camera& camera = Graphics::getInstance()->getCamera(0);
		ErrorLogger::log("Start sweeping");
		physx::PxSweepBuffer hitInfo = m_scene.m_player.hitscanSphere(m_scene.m_physics.getScene());

		ExplosionData pickaxeDestruction;
		pickaxeDestruction.pos = camera.getPosition() + camera.getForward() * 0.2f;
		pickaxeDestruction.radius = 0.5f;
		m_scene.m_mc.destroySphere(pickaxeDestruction.pos, pickaxeDestruction.radius);
		Client::getInstance()->addExplosion(pickaxeDestruction);

		if (hitInfo.hasAnyHits())// If anything was hit
		{
			for (unsigned int i = 0; i < hitInfo.getNbAnyHits(); i++) //Go through all the hits
			{
				if (hitInfo.getAnyHit(i).actor->getName()) //Get Name of actor for printing 
				{
					std::string stringId = hitInfo.getAnyHit(i).actor->getName();
					ErrorLogger::log(stringId + " was hit");

					if (stringId.compare("mineral")== 0) //Hit a mineral, spawn a shard
					{
						physx::PxVec3 pos = hitInfo.getAnyHit(i).position;
						float3 position(pos.x, pos.y, pos.z);

						//Spawn a shard
						MineralShard* temp = new MineralShard(position);
						temp->initActor(m_scene.m_physics.getPhysics(), m_scene.m_physics.getScene());
						m_scene.m_shards.push_back(temp);


						physx::PxRigidActor* actor = hitInfo.getAnyHit(i).actor;
						if (actor->getType() == physx::PxActorType::eRIGID_STATIC)
						{
							physx::PxRigidStatic* staticActor = (physx::PxRigidStatic*)actor;

							//If actor has server Id. 
							if (staticActor->userData != nullptr)
							{
								Mineral* temp = (Mineral*)staticActor->userData;

								for (int j = 0; j < m_scene.m_minerals.size(); j++)
								{
									if (temp->getID() == m_scene.m_minerals.at(j)->getID())
									{
										m_scene.m_minerals.at(j)->takeDamage(10);
										if (m_scene.m_minerals.at(j)->getHealth() <= 0)
										{
						
											delete m_scene.m_minerals.at(j);
											m_scene.m_minerals.erase(m_scene.m_minerals.begin()+j);

											
										}
									}
								}

							}
						}
					}
				}
				else
				{
					ErrorLogger::log("Something was hit");
				}


				//Get the player id, set in userData in actor, also cast to dynamic actor
				physx::PxRigidActor* actor = hitInfo.getAnyHit(i).actor;
				if (actor->getType() == physx::PxActorType::eRIGID_DYNAMIC)
				{
					physx::PxRigidDynamic* dynamicActor = (physx::PxRigidDynamic*)actor;

					//If actor has server Id. 
					if (dynamicActor->userData != nullptr)
					{
						int id = (int)dynamicActor->userData;
						ErrorLogger::log("Id: " + std::to_string(id));
						Client::getInstance()->dealDamageToPlayer(id, 15);

						for (int j = 0; j < m_scene.m_enemyDummies.size(); j++)
						{
							if (id == m_scene.m_enemyDummies.at(j).getId())
							{
								m_scene.m_enemyDummies.at(j).setHit(true);
							}
						}


					}

					//If actor is not kinematic, apply some force for visual effect of hit
					if (dynamicActor->getRigidBodyFlags() != physx::PxRigidBodyFlag::eKINEMATIC)
					{
						float force = dynamicActor->getMass() * 1000.f;
						dynamicActor->addForce(physx::PxVec3(0.f, force, 0.f));
						 
					}
				}
			}
		}
	}
}

void SceneManager::scanForShards()
{
	physx::PxSweepBuffer hitInfo = m_scene.m_player.hitscanSphere(m_scene.m_physics.getScene(), 1.f, 0.f, 0.01f);
	if (hitInfo.hasAnyHits())// If anything was hit
	{
		for (unsigned int i = 0; i < hitInfo.getNbAnyHits(); i++) //Go through all the hits
		{
			if (hitInfo.getAnyHit(i).actor->getName()) //Get Name of actor for printing 
			{
				std::string stringId = hitInfo.getAnyHit(i).actor->getName();
				

				if (stringId.compare("shard") == 0) //Hit a shard, pick up
				{
					m_scene.m_player.addMinerals(1);
					physx::PxRigidActor* actor = hitInfo.getAnyHit(i).actor;
					if (actor->getType() == physx::PxActorType::eRIGID_DYNAMIC)
					{
						physx::PxRigidDynamic* dynamicActor = (physx::PxRigidDynamic*)actor;

						//If actor has server Id. 
						if (dynamicActor->userData != nullptr)
						{
							MineralShard* temp = (MineralShard*)dynamicActor->userData;
							
							for (int j = 0; j < m_scene.m_shards.size(); j++)
							{
								if (temp->getID() == m_scene.m_shards.at(j)->getID())
								{
									delete m_scene.m_shards.at(j);
									m_scene.m_shards.erase(m_scene.m_shards.begin()+j);
								}
							}
						}
					}
				}
			}
		}
	}
}

void SceneManager::update(double dt)
{
	IO* io = IO::get();

	gameModeUpdate(io, (float)dt);
	cheeseSlicer();


	m_scene.m_player.update(dt);
	updateEnemies(dt);
	updateBombs(dt);
	updateNetworkTerrainDamage();
	updateShards(dt);


	if (!m_synchedCaveCreated && Client::getInstance()->getSeed() != NULL)
	{
		int nrOfPlayers = 8;
		m_scene.m_mc.generateData_testCave(nrOfPlayers, Client::getInstance()->getSeed());
		if (m_scene.m_EnableTerrainCollision)
			m_scene.m_mc.runAllMarchingCubes(m_scene.m_physics);
		else
			m_scene.m_mc.runAllMarchingCubes();

		m_synchedCaveCreated = true;
	}
	if (IO::keyPressed(DirectX::Keyboard::T))
	{
		int nrOfPlayers = 8;
		m_scene.m_mc.generateData_testCave(nrOfPlayers);
		if (m_scene.m_EnableTerrainCollision)
			m_scene.m_mc.runAllMarchingCubes(m_scene.m_physics);
		else
			m_scene.m_mc.runAllMarchingCubes();
	}
	if (IO::keyPressed(DirectX::Keyboard::Y))
	{
		int nrOfPlayers = 8;
		unsigned int seed = 43110;
		m_scene.m_mc.generateData_testCave(nrOfPlayers, seed);
		if (m_scene.m_EnableTerrainCollision)
			m_scene.m_mc.runAllMarchingCubes(m_scene.m_physics);
		else
			m_scene.m_mc.runAllMarchingCubes();
	}

	m_scene.m_slicer.update(dt);
	if (0 < m_scene.m_slicer.m_interValue && m_scene.m_slicer.m_interValue < 1)
		m_scene.m_slicer.slice(m_scene.m_mc);

	Profiler::start("Update physics");
	m_scene.m_physics.update(dt);
	Profiler::stop();



	//Swing pixaxe
	onPickaxeSwing();
	scanForShards();

	m_scene.m_mc.runQueuedMarchingCubes(m_scene.m_physics);
}

void SceneManager::draw()
{
	m_scene.m_physics.draw();
	m_scene.m_mc.draw();
	m_scene.m_obj.draw();
	m_scene.m_player.draw();


	if (m_scene.m_heldDynamite != nullptr)
		m_scene.m_heldDynamite->draw();
	for (size_t i = 0; i < m_scene.m_dynamites.size(); i++)
	{
		m_scene.m_dynamites[i]->draw();
	}
	for (size_t i = 0; i < m_scene.m_lights.size(); i++)
	{
		m_scene.m_lights[i].draw();
	}
	for (size_t i = 0; i < m_scene.m_enemyDummies.size(); i++)
	{
		m_scene.m_enemyDummies[i].draw();
	}
	for (size_t i = 0; i < m_scene.m_explodingLights.size(); i++)
	{
		m_scene.m_explodingLights.at(i).m_expLight.draw();
	}
	for (size_t i = 0; i < m_scene.m_minerals.size(); i++)
	{
		m_scene.m_minerals.at(i)->draw();
	}
	for (size_t i = 0; i < m_scene.m_shards.size(); i++)
	{
		m_scene.m_shards.at(i)->draw();
	}

	m_scene.m_slicer.m_object.draw();

	Graphics::getInstance()->debugDraw_model(
		"cube.fbx",
		float3(8.0f, -15.0f, 8.0f),
		float3(0.0f),
		float3(30.0f),
		float3(0.5f, 0.2f, 0.7f));
}

void SceneManager::load(std::string sceneName)
{
}
