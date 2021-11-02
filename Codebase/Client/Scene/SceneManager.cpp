#include "pch.h"
#include "SceneManager.h"
#include "Graphics.h"
#include "Profiler.h"
#include "Controls.h"
#include "Client.h"
#include "MineralPlacer.h"
#include "ImpenetrableBox.h"

void SceneManager::gameModeUpdate(IO* io, float dt)
{
	Physics* physics = Physics::get();

	if (io->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE)
	{
		Camera& camera = Graphics::getInstance()->getCamera(0);

#if DEV_MODE
		if (IO::keyPressed(DirectX::Keyboard::G))
			m_cameraMode = !m_cameraMode;
#endif

		if (m_cameraMode == 1)
		{
			float3 forward = camera.getForward();
			forward.y = 0;
			forward.Normalize();
			float3 right = camera.getRight();

			// Movement
			float3 movement = float3(
				float(io->keyDown(DirectX::Keyboard::D) - io->keyDown(DirectX::Keyboard::A)),
				float(io->keyDown(DirectX::Keyboard::Space) - io->keyDown(DirectX::Keyboard::LeftShift)),
				float(io->keyDown(DirectX::Keyboard::W) - io->keyDown(DirectX::Keyboard::S)));

			camera.move(camera.getRight() * movement.x * m_cameraMovementSpeed * float(dt));
			camera.move(camera.getUp() * movement.y * m_cameraMovementSpeed * float(dt));
			camera.move(camera.getForward() * movement.z * m_cameraMovementSpeed * float(dt));

			// Rotation (delta time should not be applied here)
			DirectX::XMINT2 mouseMovement = io->getMouseMovement();
			float3 rotation = camera.getRotation();
			rotation.y += (mouseMovement.x * m_cameraRotationSpeed);
			rotation.x += (mouseMovement.y * m_cameraRotationSpeed);
			rotation.x = Clamp(rotation.x, 0.999f * -DirectX::XM_PI / 2, 0.999f * DirectX::XM_PI / 2);
			camera.setRotation(rotation);

			//Player movment - Player model moves after camera atm
			m_scene.m_player.setPosition(camera.getPosition());
		}
		else
			m_scene.m_player.update(dt);


		// Create dynamite
		m_bombTimer += dt;
		if (m_bombTimer > m_bombCoolDown)
		{
			if (Controls::controlPressed(Controls::THROW))
			{
				float3 dynamitePos = calcDynamitePos();
				m_scene.m_heldDynamite = m_scene.createGameObject<Dynamite>();
				m_scene.m_heldDynamite->InitPhysics();
				m_scene.m_heldDynamite->physicsActive(false);
				m_scene.m_heldDynamite->setRotation(camera.getRotation());
				m_scene.m_heldDynamite->setPosition(dynamitePos);
				m_scene.m_heldDynamite->setColor(Client::getInstance()->getMyColor());
				m_scene.m_heldDynamite->setOwner(Client::getInstance()->getId());
				m_scene.m_heldDynamite->setDynamiteId(std::stoi(std::to_string(Client::getInstance()->getId()) + std::to_string(m_dynamiteCounter++)));
				m_scene.m_heldDynamite->igniteFuse(m_bombFuseTime);

				Client::getInstance()->addToClientDynamites(m_scene.m_heldDynamite);
			}
			// Cook dynamite
			else if (m_scene.m_heldDynamite != nullptr && Controls::controlDown(Controls::THROW))
			{
				float3 dynamitePos = calcDynamitePos();

				m_scene.m_heldDynamite->setRotation(camera.getRotation());
				m_scene.m_heldDynamite->setPosition(dynamitePos);

				if (m_scene.m_heldDynamite->haveExploded())
					m_scene.m_heldDynamite.reset();
			}
			// Throw dynamite
			if (m_scene.m_heldDynamite != nullptr && Controls::controlReleased(Controls::THROW))
			{
				m_bombTimer = 0.0f;

				float3 dynamitePos = calcDynamitePos();
				float3 throwVec = camera.getForward() + camera.getUp() * 0.5f;

				m_scene.m_heldDynamite->physicsActive(true);
				m_scene.m_heldDynamite->setRotation(camera.getRotation());
				m_scene.m_heldDynamite->setPosition(dynamitePos);

				m_scene.m_heldDynamite->addForce(throwVec * 50.0f);

				// clear held dynamite
				m_scene.m_heldDynamite = nullptr;
			}
		}
	}

	m_scene.m_mc.update(dt);
}

void SceneManager::updateEnemies(double dt)
{
	std::vector<Enemy>* enemies = Client::getInstance()->getEnemies();

	bool enemyExists = false;
	for (int i = 0; i < enemies->size(); i++)
	{
		//Removed for now. Might be refined and readded later.
		//enemies->at(i).pos += enemies->at(i).dir * 60.f * (float)dt;

		enemyExists = false;
		for (int j = 0; j < m_scene.m_enemyDummies.size(); j++)
		{
			if (m_scene.m_enemyDummies.at(j)->getServerId() == enemies->at(i).id)
			{
				enemyExists = true;

				m_scene.m_enemyDummies.at(j)->setPosition(enemies->at(i).pos);
				m_scene.m_enemyDummies.at(j)->setRotation(enemies->at(i).rot);
				m_scene.m_enemyDummies.at(j)->setColor(enemies->at(i).color);
				m_scene.m_enemyDummies.at(j)->setDig(enemies->at(i).digging);
				m_scene.m_enemyDummies.at(j)->startGrapple(enemies->at(i).gd.startGrapple, enemies->at(i).gd.grapplePos, enemies->at(i).gd.grappleDir);
				m_scene.m_enemyDummies.at(j)->stopGrapple(enemies->at(i).gd.stopGrapple);
				m_scene.m_enemyDummies.at(j)->takeDamage(enemies->at(i).health, DirectX::SimpleMath::Vector3::Distance(m_scene.m_player.getPosition(), enemies->at(i).pos));
				m_scene.m_enemyDummies.at(j)->update(dt);
			}
		}

		if (!enemyExists && enemies->at(i).id != Client::getInstance()->getId())
		{
			std::shared_ptr<EnemyPlayer> newEnemy = std::make_shared<EnemyPlayer>(enemies->at(i).id, enemies->at(i).pos, enemies->at(i).rot, enemies->at(i).dir, enemies->at(i).color, enemies->at(i).health);
			m_scene.m_enemyDummies.push_back(newEnemy);
			m_scene.m_enemyDummies.back()->link(&m_scene);
			m_scene.m_enemyDummies.back()->initialize(&m_scene);
		}
	}

	for (int i = 0; i < m_scene.m_enemyDummies.size(); i++)
	{
		bool exists = false;
		for (int j = 0; j < enemies->size(); j++)
		{
			if (m_scene.m_enemyDummies.at(i)->getServerId() == enemies->at(j).id)
			{
				exists = true;
			}
		}
		if (!exists)
			m_scene.m_enemyDummies.erase(m_scene.m_enemyDummies.begin() + i);
	}
}

void SceneManager::updateBombs(double dt)
{
	std::shared_ptr<std::deque<BombData>> enemyBombs = Client::getInstance()->getEnemyBombData();
	std::shared_ptr<std::mutex> bombMutex = Client::getInstance()->getEnemyBombMutex();

	while (enemyBombs->size() > 0)
	{
		BombData bd = enemyBombs->front();

		bombMutex->lock();
		enemyBombs->pop_front();
		bombMutex->unlock();

		bool exists = false;

		for (int i = 0; i < m_activeEnemyDynamites.size(); i++)
		{
			if (bd.bombId == m_activeEnemyDynamites.at(i)->getDynamiteId())
			{
				if (bd.exploded)
				{
					m_activeEnemyDynamites.erase(m_activeEnemyDynamites.begin() + i);
				}
				else
				{
					m_activeEnemyDynamites.at(i)->setPosition(bd.position);
					m_activeEnemyDynamites.at(i)->setRotation(bd.rotation);
				}

				exists = true;
			}
		}

		if (!exists && !bd.exploded)
		{
			std::shared_ptr<Dynamite> tempBomb = m_scene.createGameObject<Dynamite>();
			tempBomb->setPosition(bd.position);
			tempBomb->physicsActive(false);
			tempBomb->setOwner(bd.ownerId);
			tempBomb->setDynamiteId(bd.bombId);
			tempBomb->igniteFuse(m_bombFuseTime);
			m_activeEnemyDynamites.push_back(tempBomb);
		}
	}

	for (size_t i = 0; i < m_scene.m_explodingLights.size(); i++)
	{
		m_scene.m_explodingLights.at(i).m_expTimer -= dt;

		if (m_scene.m_explodingLights.at(i).m_expTimer <= 0)
			m_scene.m_explodingLights.erase(m_scene.m_explodingLights.begin() + i);
	}
}

void SceneManager::updateDrops()
{
	std::shared_ptr<std::deque<DropEvent>> dropEvents = Client::getInstance()->getDropEvents();

	while (dropEvents->size() > 0)
	{
		DropEvent de = dropEvents->front();

		if (!de.remove)
		{
			float maxScale = 4;
			float minScale = 1.5;
			float scale = minScale + (float)(de.score * 0.1f);

			if (scale > maxScale)
			{
				scale = maxScale;
			}

			std::shared_ptr<MineralDrop> drop = std::make_shared<MineralDrop>(de.pos, scale, de.score);
			drop->setId(de.dropId);
			drop->setSource(de.sourceId);

			m_scene.addGameObject(drop);
		}
		else
		{
			const std::vector<std::shared_ptr<MineralDrop>>* mineraldrop = m_scene.getGameObjects<MineralDrop>();

			for (int i = 0; i < mineraldrop->size(); i++)
			{
				if (mineraldrop->at(i)->getDropId() == de.dropId)
				{
					mineraldrop->at(i)->markForDeletion();
					break;
				}
			}
		}

		dropEvents->pop_front();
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

			float distance = DirectX::SimpleMath::Vector3::Distance(m_scene.m_player.getPosition(), explosion->at(explosion->size() - 1).pos);
			m_digSoundID = AudioController::getInstance()->play("rock_hit");
			AudioController::getInstance()->scaleVolumeByDistance(m_digSoundID, distance, 1.0f, 20.f);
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

void SceneManager::updateNetworkMinerals()
{
	std::vector<MineralDamageEvent>* mineralEvents = Client::getInstance()->getMineralEvents();
	const std::vector<std::shared_ptr<Mineral>>* minerals = m_scene.getGameObjects<Mineral>();

	if (mineralEvents->size() > 0)
	{
		for (int i = 0; i < minerals->size(); i++)
		{
			for (int j = 0; j < mineralEvents->size(); j++)
			{
				if (minerals->at(i)->getNetworkId() == mineralEvents->at(j).mineralId
					&& mineralEvents->at(j).playerId != Client::getInstance()->getId())
				{
					minerals->at(i)->takeDamage(mineralEvents->at(j).dmg, true);
				}
			}
		}
	}

	mineralEvents->clear();
}

Scene& SceneManager::getScene()
{
	return m_scene;
}

void SceneManager::generateCave(int nrOfPlayers, uint32_t seed, int id)
{
	m_scene.m_mc.generateData_testCave(nrOfPlayers, seed);

	if (m_scene.m_EnableTerrainCollision)
		m_scene.m_mc.runAllMarchingCubes(*Physics::get());
	else
		m_scene.m_mc.runAllMarchingCubes();

	const std::vector<std::shared_ptr<DepositStation>>* depos = m_scene.getGameObjects<DepositStation>();
	for (size_t i = 0; i < depos->size(); i++)
		depos->at(i)->markForDeletion();

	// Create and place the deposit stations
	for (size_t i = 0; i < nrOfPlayers; i++)
	{
		float3 position = m_scene.m_mc.getPlayerSpawnPositions().at(i) + float3(0.5f, 0.0f, 0.0f);
		float3 forward = float3(0.f, -1.f, 0.f);
		float rayDistance = 10.f;
		float3 intersectionPoint, intersectionNormal;

		bool groundSpotFound = m_scene.m_mc.raycast(position, forward, rayDistance, intersectionPoint, intersectionNormal);
		if (groundSpotFound)
		{
			m_scene.addGameObject(std::make_shared<DepositStation>(intersectionPoint - float3(0, 0.09f, 0)));
			m_scene.m_mc.damageCylinder(intersectionPoint - float3(0, 0.1f, 0), 1, 1);
		}
		else
		{
			ErrorLogger::logWarning("Could not place deposit station");
		}
	}

	m_scene.m_player.setPosition(m_scene.m_mc.getPlayerSpawnPositions().at(id % nrOfPlayers));

	const std::vector<std::shared_ptr<Mineral>>* mineral = m_scene.getGameObjects<Mineral>();
	for (size_t i = 0; i < mineral->size(); i++)
		mineral->at(i)->markForDeletion();

	int nrOfMinerals = nrOfPlayers * NR_OF_MINERALS_PER_PLAYER;
	std::vector<std::shared_ptr<Mineral>> tempMinerals(nrOfMinerals);
	for (int i = 0; i < nrOfMinerals; i++)
	{
		tempMinerals[i] = m_scene.createGameObject<Mineral>();
		tempMinerals[i]->setNetworkId(i);
	}
	MineralPlacer::placeMinerals(m_scene.m_mc, nrOfMinerals, tempMinerals);

	/* borders */
	float3 scale = m_scene.m_mc.getScale();
	Physics* physics = Physics::get();
	createPhysicsPlane(physx::PxTransform(0.0f, 0.0f, 0.0f), float4(0.0f, 1.0f, 0.0f, 0.0f));
	createPhysicsPlane(physx::PxTransform(0.0f, scale.y - 0.5f, 0.0f), float4(0.0f, -1.0f, 0.0f, 0.0f));
	createPhysicsPlane(physx::PxTransform(0.0f, 0.0f, 0.0f), float4(1.0f, 0.0f, 0.0f, 0.0f));
	createPhysicsPlane(physx::PxTransform(scale.x - 0.5f, 0.0f, 0.0f), float4(-1.0f, 0.0f, 0.0f, 0.0f));
	createPhysicsPlane(physx::PxTransform(0.0f, 0.0f, 0.0f), float4(0.0f, 0.0f, 1.0f, 0.0f));
	createPhysicsPlane(physx::PxTransform(0.0f, 0.0f, scale.z - 0.5f), float4(0.0f, 0.0f, -1.0f, 0.0f));

	float3 boxPositions[6] = {
		float3(1,0,0),
		float3(0,1,0),
		float3(0,0,1),
		float3(-1,0,0),
		float3(0,-1,0),
		float3(0,0,-1),
	};
	for (size_t i = 0; i < 6; i++)
	{
		std::shared_ptr<ImpenetrableBox> box = m_scene.createGameObject<ImpenetrableBox>();
		box->setPosition(boxPositions[i] + float3(3.f));
		box->setScale(float3(1.f));
		box->setCollision();
	}
}

void SceneManager::createPhysicsPlane(physx::PxTransform pos, float4 normal)
{
	Physics* physics = Physics::get();
	m_ground = physics->getPhysicsBase()->createRigidStatic(pos);
	m_ground->attachShape(*physics->createPlane(normal, float3(0.5f, 0.5f, 0.9f)));
	m_ground->setName("Ground");
	m_ground->userData = nullptr;
	physics->addActor(m_ground);
}

float3 SceneManager::calcDynamitePos()
{
	Camera& camera = Graphics::getInstance()->getCamera(0);

	float3 dynamitePos = camera.getPosition() + camera.getUp() * -0.15f;
	float3 intersectionPoint;
	float3 intersectionNormal;
	float dynamiteHoldRange = 0.401f;
	float dist = dynamiteHoldRange;
	m_scene.m_mc.raycast(dynamitePos, camera.getForward(), dist, intersectionPoint, intersectionNormal);
	if (dist <= dynamiteHoldRange)
	{
		dynamitePos += camera.getForward() * (dist - 0.1f);
	}
	else
	{
		dynamitePos += camera.getForward() * (dynamiteHoldRange - 0.01f);
	}
	return dynamitePos;
}

void SceneManager::update(double dt)
{
	if ((Client::getInstance()->getNetworkActive() && !Client::getInstance()->isConnected()))
		return;

	IO* io = IO::get();
	Physics* physics = Physics::get();
	Client* networkClient = Client::getInstance();

	if (networkClient->getNetworkActive() && !m_syncedCaveCreated && networkClient->getSeed() != NULL)
	{
		generateCave(8, networkClient->getSeed(), networkClient->getId());
		m_syncedCaveCreated = true;
		m_caveCreated = false;
	}
	else if (!networkClient->getNetworkActive() && !m_caveCreated)
	{
		generateCave(8, rand(), 0);
		m_caveCreated = true;
		m_syncedCaveCreated = false;
	}

	Profiler::start("GameMode");
	gameModeUpdate(io, (float)dt);
	Profiler::stop();

	Profiler::start("Update network objects");
	updateEnemies(dt);
	updateBombs(dt);
	updateDrops();
	updateNetworkTerrainDamage();
	updateNetworkMinerals();
	Profiler::stop();

	Profiler::start("Update physics");
	physics->update(dt);
	physics->updatePvdInterface();
	Profiler::stop();

	GameTimeEvent event;
	event.timeLeft = Client::getInstance()->getGameTimeRemaining();
	event.dispatch();

	m_fpsTimer.update();
	m_frameCounter++;
	if (m_fpsTimer.getTimePassed() >= 1.0f)
	{
		m_fpsTimer.reset();
		FPSEvent fpsEvent;
		fpsEvent.fps = (int)m_frameCounter;
		fpsEvent.dispatch();
		m_frameCounter = 0;
	}

	//Don't run marching cubes while trying to connect to the server.
	if (!(networkClient->getNetworkActive() && !networkClient->isConnected()))
		m_scene.m_mc.runQueuedMarchingCubes(*physics);

	// Update all gameobjects in scene
	Profiler::start("GameObjects");
	for (size_t i = 0; i < m_scene.m_gameObjects.size(); i++)
		m_scene.m_gameObjects[i]->update(dt);
	m_scene.cleanGameObjectList(); // remove all gameobject marked for deletion

	m_stationLocaliser.update(dt);
	Profiler::stop();

#if DEV_MODE
	m_scene.imgui_properties();
#endif
}

void SceneManager::draw()
{
	Profiler::start("MarchingCube");
	m_scene.m_mc.draw();
	Profiler::stop();
	m_scene.m_player.draw();

	if (m_scene.m_heldDynamite != nullptr)
		m_scene.m_heldDynamite->draw();

	for (size_t i = 0; i < m_scene.m_enemyDummies.size(); i++)
		m_scene.m_enemyDummies[i]->draw();
	for (size_t i = 0; i < m_scene.m_explodingLights.size(); i++)
		m_scene.m_explodingLights.at(i).m_expLight.draw();

	/*--Borders--*/

	//float3 borderColor = float3(0.18f, 0.15f, 0.15f);
	//float3 scale = m_scene.m_mc.getScale();
	//// y BOX
	//Graphics::getInstance()->debugDraw_model("cube.fbx", float3(scale.x * 0.5f, scale.y * -0.5f, scale.z * 0.5f), float3(0.0f), scale, borderColor);
	////-y BOX
	//Graphics::getInstance()->debugDraw_model("cube.fbx", float3(scale.x * 0.5f, scale.y * 1.5f - 0.5f, scale.z * 0.5f), float3(0.0f), scale, borderColor);
	//// x BOX
	//Graphics::getInstance()->debugDraw_model("cube.fbx", float3(scale.x * -0.5f, scale.y * 0.5f, scale.z * 0.5f), float3(0.0f), scale, borderColor);
	////-x BOX
	//Graphics::getInstance()->debugDraw_model("cube.fbx", float3(scale.x * 1.5f - 0.5f, scale.y * 0.5f, scale.z * 0.5f), float3(0.0f), scale, borderColor);
	//// z BOX
	//Graphics::getInstance()->debugDraw_model("cube.fbx", float3(scale.x * 0.5f, scale.y * 0.5f, scale.z * -0.5f), float3(0.0f), scale, borderColor);
	////-z BOX
	//Graphics::getInstance()->debugDraw_model("cube.fbx", float3(scale.x * 0.5f, scale.y * 0.5f, scale.z * 1.5f - 0.5f), float3(0.0f), scale, borderColor);
	////*/

	// Draw all gameobjects in scene
	Profiler::start("GameObjects");
	for (size_t i = 0; i < m_scene.m_gameObjects.size(); i++)
		m_scene.m_gameObjects[i]->draw();
	Profiler::stop();
}

void SceneManager::drawUI()
{
	m_stationLocaliser.drawUI();
}

void SceneManager::load(std::string sceneName)
{

}

SceneManager::SceneManager()
{
	m_stationLocaliser.link(&m_scene);
}
