#include "pch.h"
#include "SceneManager.h"
#include "AnimationRepository.h"
#include "Graphics.h"
#include "Profiler.h"
#include "Controls.h"
#include "Client.h"
#include "MineralPlacer.h"
#include "DecorationPlacer.h"
#include "ImpenetrableBox.h"
#include "Mineralhotspot.h"
#include "Powerup.h"
#include "ClusterBomb.h"
#include "Worm.h"
#include "Controls.h"

void SceneManager::gameModeUpdate(IO* io, float dt)
{
	Physics* physics = Physics::get();
	GP* gp = GP::getInstance();

	if (m_scene.m_heldDynamiteInstanceId == INSTANCE_ID_NULL || m_scene.getGameObject(m_scene.m_heldDynamiteInstanceId) == nullptr || m_scene.m_heldDynamite->haveExploded())
	{
		m_scene.m_heldDynamite = nullptr;
		m_scene.m_heldDynamiteInstanceId = INSTANCE_ID_NULL;
		m_bombCoolDownPercentage = 0.0f;
	}

	if (io->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE)
	{
		Camera& camera = Graphics::getInstance()->getCamera(0);

#if DEV_MODE
		if (IO::keyPressed(DirectX::Keyboard::G) || gp->gamePadPressed(GamePadButton::LS))
		{
			m_godMode = !m_godMode;
			m_scene.m_player.hideTools(m_godMode);
		}
#endif

		if (Client::getInstance()->m_gameState == ClientGameState::spectateGame)
		{
			if (io->scrollWheel() < m_scrollStep)
				m_orbitDistance += 7.0f * dt;
			else if (io->scrollWheel() > m_scrollStep)
				m_orbitDistance -= 7.0f * dt;
			m_scrollStep = io->scrollWheel();

			m_godMode = true;
			m_orbitPoint = camera.getPosition() + camera.getForward() * m_orbitDistance;
		}

		if (m_godMode)
		{
			if (m_orbit)
			{
				const std::vector<std::shared_ptr<EnemyPlayer>>* enemies = &m_scene.m_enemyDummies;
				if (m_orbitTarget >= enemies->size()
					|| io->keyDown(DirectX::Keyboard::W)
					|| io->keyDown(DirectX::Keyboard::A)
					|| io->keyDown(DirectX::Keyboard::S)
					|| io->keyDown(DirectX::Keyboard::D)
					|| io->keyDown(DirectX::Keyboard::Space)
					|| io->keyDown(DirectX::Keyboard::LeftShift))
				{
					m_orbit = false;
				}
				else
				{
					float travelSpeed = 5.0f;
					float3 targetPoint = enemies->at(m_orbitTarget)->getPosition();
					float3 travelDir = targetPoint - m_orbitPoint;
					float dist = travelDir.Length();
					travelDir.Normalize();
					m_orbitPoint += travelDir * dist * travelSpeed * dt;

					DirectX::XMINT2 mouseMovement = io->getMouseMovement();
					float3 rotation = VectorToEulerAngles(camera.getForward());
					float controllerRotationSpeed = float(dt) * 6.0f * gp->getControllerSensitivity();
					rotation.y += (mouseMovement.x * m_cameraRotationSpeed * io->getMouseSensitivity()) + (gp->rightStickX() * controllerRotationSpeed);
					rotation.x += (mouseMovement.y * m_cameraRotationSpeed * io->getMouseSensitivity()) + (gp->rightStickY() * -controllerRotationSpeed);
					rotation.x = Clamp(rotation.x, 0.999f * -DirectX::XM_PI / 2, 0.999f * DirectX::XM_PI / 2);
					camera.setYawPitchRoll(rotation.y, rotation.x, rotation.z);

					camera.setPosition(m_orbitPoint - camera.getForward() * m_orbitDistance);
				}
			}
			else if (m_benchmark)
			{
				updateBenchmark(dt);
			}
			else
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

				movement += float3(gp->leftStickX(), float(gp->gamePadDown(GamePadButton::A) - gp->gamePadDown(GamePadButton::X)), gp->leftStickY());

				float camMoveSpeed = m_cameraMovementSpeed * (io->keyDown(DirectX::Keyboard::LeftControl) ? 0.3f : 1.f);
				camera.move(camera.getRight() * movement.x * camMoveSpeed * float(dt));
				camera.move(camera.getUp() * movement.y * camMoveSpeed * float(dt));
				camera.move(camera.getForward() * movement.z * camMoveSpeed * float(dt));

				// Rotation (delta time should not be applied here)
				DirectX::XMINT2 mouseMovement = io->getMouseMovement();
				float3 rotation = VectorToEulerAngles(camera.getForward());
				float controllerRotationSpeed = float(dt) * 6.0f * gp->getControllerSensitivity();
				rotation.y += (mouseMovement.x * m_cameraRotationSpeed * io->getMouseSensitivity()) + (gp->rightStickX() * controllerRotationSpeed);
				rotation.x += (mouseMovement.y * m_cameraRotationSpeed * io->getMouseSensitivity()) + (gp->rightStickY() * -controllerRotationSpeed);
				rotation.x = Clamp(rotation.x, 0.999f * -DirectX::XM_PI / 2, 0.999f * DirectX::XM_PI / 2);
				camera.setYawPitchRoll(rotation.y, rotation.x, rotation.z);

				//Player movment - Player model moves after camera atm
				m_scene.m_player.setPosition(camera.getPosition());
			}
		}

		if (Client::getInstance()->m_gameState != ClientGameState::spectateGame)
		{
			// Create dynamite
			if (m_bombTimer > 0.0f)
			{
				m_bombTimer -= dt;
				m_bombCoolDownPercentage = m_bombTimer / m_bombCoolDown;
			}
			else
			{
				if (Controls::controlPressed(Controls::THROW) && Client::getInstance()->m_playerHealth > 0.0f)
				{
					float3 dynamitePos = calcDynamitePos();
					if (m_scene.m_player.isPowerupActive(PowerupType::Cluster)) {
						std::shared_ptr<GameObject> bombPtr = m_scene.createNetworkGameObject(Scene::NetworkClass::NOT_ClusterBomb, dynamitePos);
						m_scene.m_heldDynamiteInstanceId = bombPtr->getID();
						m_scene.m_heldDynamite = static_cast<Dynamite*>(bombPtr.get());
						m_scene.m_heldDynamite->init(Client::getInstance()->getClientId(), Dynamite::BombType::Cluster);
					}
					else {
						std::shared_ptr<GameObject> bombPtr = m_scene.createNetworkGameObject(Scene::NetworkClass::NOT_Bomb, dynamitePos);
						m_scene.m_heldDynamiteInstanceId = bombPtr->getID();
						m_scene.m_heldDynamite = static_cast<Dynamite*>(bombPtr.get());
						m_scene.m_heldDynamite->init(Client::getInstance()->getClientId(), Dynamite::BombType::Bomb);
					}

					m_scene.m_heldDynamite->physicsActive(false);
					m_scene.m_heldDynamite->setRotation(camera.getRotation());
					m_scene.m_heldDynamite->setPosition(dynamitePos);
					m_scene.m_heldDynamite->setHeld(true);
					m_scene.m_heldDynamite->setColor(Client::getInstance()->m_playerColor);
					m_scene.m_heldDynamite->ignite(m_bombFuseTime);

				}
				// Cook dynamite
				else if (m_scene.m_heldDynamite != nullptr && Controls::controlDown(Controls::THROW))
				{
					m_bombCoolDownPercentage = 1.0f;
					float3 dynamitePos = calcDynamitePos();

					m_scene.m_heldDynamite->setRotation(camera.getRotation());
					m_scene.m_heldDynamite->setPosition(dynamitePos);
				}
				// Throw dynamite
				if (m_scene.m_heldDynamite != nullptr && (Controls::controlReleased(Controls::THROW) || Client::getInstance()->m_playerHealth <= 0.0f))
				{
					m_bombTimer = m_bombCoolDown;
					float3 dynamitePos = calcDynamitePos();
					float3 throwVec = camera.getForward() + float3(0.0f, 0.4f, 0.0f);
					throwVec.Normalize();

					m_scene.m_heldDynamite->physicsActive(true);
					m_scene.m_heldDynamite->setHeld(false);
					m_scene.m_heldDynamite->setRotation(camera.getRotation());
					m_scene.m_heldDynamite->setPosition(dynamitePos);

					m_scene.m_heldDynamite->addForce(throwVec * 500.0f);

					// clear held dynamite
					m_scene.m_heldDynamite = nullptr;
					m_scene.m_heldDynamiteInstanceId = INSTANCE_ID_NULL;

				}
			}
			BombCooldownEvent event;
			event.percentage = m_bombCoolDownPercentage;
			event.dispatch();
		}
	}

	if (!m_godMode)
		m_scene.m_player.update(dt);

	m_scene.m_mc->update(dt);
}

void SceneManager::updateEnemies(double dt)
{
	std::vector<Enemy>* enemies = &Client::getInstance()->m_enemies;

	bool enemyExists = false;
	for (int i = 0; i < enemies->size(); i++)
	{
		const Enemy& enemyData = enemies->at(i);

		//Removed for now. Might be refined and readded later.
		//enemies->at(i).pos += enemies->at(i).dir * 60.f * (float)dt;

		bool isHostOfLobby = (Client::getInstance()->m_playerStats.size() > 0 && Client::getInstance()->getClientId() == Client::getInstance()->getPlayerStats(0).id);
		if (isHostOfLobby && enemies->at(i).isBot) {
			const std::vector<std::shared_ptr<BotPlayer>>* botPlayers = m_scene.getGameObjects<BotPlayer>();
			if (botPlayers) {
				std::shared_ptr<BotPlayer> bot;
				for (size_t iBot = 0; iBot < botPlayers->size(); iBot++)
				{
					if (botPlayers->at(iBot)->getClientId() == enemyData.id) {
						bot = botPlayers->at(iBot);
						break;
					}
				}
				if (bot.get() == nullptr) { // bot doesnt exist
					// create bot
					bot = std::make_shared<BotPlayer>(enemyData.id, enemyData.name, enemyData.color);
					m_scene.addGameObject(bot);
					bot->setPosition(m_scene.m_mc->getPlayerSpawnPositions()[rand() % m_scene.m_mc->getPlayerSpawnPositions().size()]); // pick random spawn location
				}
				else { // bot exists.
					bot->updateFromEnemyData(enemyData);
				}
			}
		}
		else {
			enemyExists = false;
			for (int j = 0; j < m_scene.m_enemyDummies.size(); j++)
			{
				if (m_scene.m_enemyDummies.at(j)->getServerId() == enemyData.id)
				{
					enemyExists = true;

					if (enemyData.pos.z >= 0)// To keep the animated model on the death-spot for death animation
					{

						m_scene.m_enemyDummies.at(j)->lerpToPos(enemyData.pos);
						m_scene.m_enemyDummies.at(j)->setRotation(enemyData.rot);
						m_scene.m_enemyDummies.at(j)->setColor(enemyData.color);
					}

					m_scene.m_enemyDummies.at(j)->startGrapple(enemyData.gd.startGrapple, enemyData.gd.grapplePos, enemyData.gd.grappleDir);
					m_scene.m_enemyDummies.at(j)->stopGrapple(enemyData.gd.stopGrapple);
					m_scene.m_enemyDummies.at(j)->takeDamage(enemyData.health, DirectX::SimpleMath::Vector3::Distance(m_scene.m_player.getPosition(), enemyData.pos));
					m_scene.m_enemyDummies.at(j)->update(dt);
					m_scene.m_enemyDummies.at(j)->setAnimation(enemyData.animation);
					m_scene.m_enemyDummies.at(j)->setScoreInv(enemyData.scoreInventory);
					if (enemyData.animation.type == NetShared::AnimationEvent::Dig)
						m_scene.m_enemyDummies.at(j)->setDig(true);
					else
						m_scene.m_enemyDummies.at(j)->setDig(false);
				}
			}

			if (!enemyExists && enemyData.id != Client::getInstance()->getClientId())
			{
				std::shared_ptr<EnemyPlayer> newEnemy = std::make_shared<EnemyPlayer>(enemyData.id, enemyData.name, enemyData.pos, enemyData.rot, enemyData.dir, enemyData.color, enemyData.health);
				m_scene.m_enemyDummies.push_back(newEnemy);
				m_scene.m_enemyDummies.back()->link(&m_scene);
				m_scene.m_enemyDummies.back()->jumpToPos(enemyData.pos);
				m_scene.m_enemyDummies.back()->initialize(&m_scene);

			}
		}
	}

	//Remove any disconnected enemies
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


	/*std::shared_ptr<std::deque<NetShared::AnimationEvent>> animations = Client::getInstance()->m_animationEvents;
	std::shared_ptr<std::mutex> animationMutex = Client::getInstance()->m_animationMutex;

	while (animations->size() > 0)
	{
		NetShared::AnimationEvent animation = animations->front();

		animationMutex->lock();
		animations->pop_front();
		animationMutex->unlock();

		for (int j = 0; j < m_scene.m_enemyDummies.size(); j++)
		{
			if (m_scene.m_enemyDummies.at(j)->getServerId() == animation.playerId)
			{
				m_scene.m_enemyDummies.at(j)->setAnimation(animation);
			}
		}
	}*/
}

void SceneManager::updateDrops()
{
	std::shared_ptr<std::deque<NetShared::PlayerDrop>> dropEvents = Client::getInstance()->m_dropEvents;

	while (dropEvents->size() > 0)
	{
		NetShared::PlayerDrop de = dropEvents->front();

		if (!de.remove)
		{
			float maxScale = 4;
			float minScale = 1.5;
			float scale = minScale + (float)(de.score * 0.1f);

			if (scale > maxScale)
			{
				scale = maxScale;
			}

			std::shared_ptr<MineralDrop> drop = std::make_shared<MineralDrop>(de.position, scale, de.score);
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

void SceneManager::updatePowerups(double dt)
{
	// BOXES
	std::shared_ptr<std::deque<NetworkPowerupBox>> boxes = Client::getInstance()->m_powerupBoxEvents;
	while (boxes->size() > 0)
	{
		NetworkPowerupBox b = boxes->front();
		if (b.dmg == 0)
		{
			generatePowerupBox(b.networkId, (PowerupType)b.type, (float)b.health);
		}
		else
		{
			const std::vector<std::shared_ptr<PowerupBox>>* vec = m_scene.getGameObjects<PowerupBox>();
			for (int i = 0; i < vec->size(); i++)
			{
				if (vec->at(i)->getNetworkId() == b.networkId)
				{
					vec->at(i)->takeDamage(b.dmg);
					break;
				}
			}
		}

		boxes->pop_front();
	}


	// POWERUPS
	std::shared_ptr<std::deque<NetworkPowerup>> powerUps = Client::getInstance()->m_powerupEvents;

	while (powerUps->size() > 0)
	{
		NetworkPowerup p = powerUps->front();
		if (p.type != -1) {
			if (p.messageType == NetworkPowerup::MessageType::Spawn)
			{
				std::shared_ptr<Powerup> pu = m_scene.createGameObject<Powerup>();
				pu->setPowerupType((PowerupType)p.type);
				pu->setPosition(p.position);
				pu->setNetworkId(p.networkId);
			}
			else if (p.messageType == NetworkPowerup::MessageType::Claim)
			{
				const std::vector<std::shared_ptr<Powerup>>* vec = m_scene.getGameObjects<Powerup>();

				//Remove the token from the map
				for (int i = 0; i < vec->size(); i++)
				{
					if (vec->at(i)->getNetworkId() == p.networkId)
					{
						vec->at(i)->markForDeletion();
						break;
					}
				}

				// Store powerup
				bool isLocalClient = (p.claimId == Client::getInstance()->getClientId());
				if (isLocalClient) {
					if (m_storedPowerups.size() < m_powerupStorageCapacity) // if has capacity
						m_storedPowerups.push_back(p);
					bool hasCapacity = (m_storedPowerups.size() < m_powerupStorageCapacity);
					m_scene.m_player.setPowerupPickUp(hasCapacity); // can only pickup powerups if have capacity
				}

				// dispatch event
				Event_PickedUpPowerup pickUpPowerupEvent;
				pickUpPowerupEvent.type = p.type;
				pickUpPowerupEvent.clientId = p.claimId;
				pickUpPowerupEvent.dispatch();

			}
			else if (p.messageType == NetworkPowerup::MessageType::Activate) {
				// Create powerup effect instance
				m_powerupEffectInstances.push_back(PowerupEffectInstance(p, m_powerupsDuration[p.type]));

				// Dispatch event
				Event_PowerupEffect powerupEvent;
				powerupEvent.type = p.type;
				powerupEvent.clientId = p.claimId;
				powerupEvent.duration = m_powerupsDuration[p.type];
				powerupEvent.isActivated = true;
				powerupEvent.dispatch();

				bool isLocalClient = (Client::getInstance()->getClientId() == p.claimId);
				if (isLocalClient) {
					// Play Sound
					AudioController::getInstance()->quickPlay("mineral_pickup", 1.0f, 0.5f); // TODO: unikt ljud

					// enable powerup pickup
					m_scene.m_player.setPowerupPickUp(true);
				}
			}
		}

		powerUps->pop_front();
	}

	// Activate stored powerup
	if (Controls::controlPressed(Controls::ControlFunction::ACTIVATEPOWERUP) && m_storedPowerups.size() > 0) {
		NetworkPowerup p = m_storedPowerups.front();
		m_storedPowerups.erase(m_storedPowerups.begin());

		p.messageType = NetworkPowerup::MessageType::Activate;

		// send message to server
		Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::PowerUpEvent, p);
	}

	// Update powerup effect instances
	std::list<PowerupEffectInstance>::iterator iter = m_powerupEffectInstances.begin();
	while (iter != m_powerupEffectInstances.end())
	{
		bool remove = false;
		PowerupEffectInstance& instance = *iter;
		if (instance.update(dt)) {
			// dispatch event
			Event_PowerupEffect powerupEvent;
			powerupEvent.type = instance.info.type;
			powerupEvent.clientId = instance.info.claimId;
			powerupEvent.duration = m_powerupsDuration[instance.info.type];
			powerupEvent.isActivated = false;
			powerupEvent.dispatch();
			// remove powerup effect instance
			remove = true;
		}
		if (remove)
			iter = m_powerupEffectInstances.erase(iter); // dont need to increment if removing element in list
		else
			++iter;
	}
}

void SceneManager::updateDecorDestruction()
{
	std::shared_ptr<std::deque<NetworkDecor>> netIds = Client::getInstance()->m_decorDestructionEvents;
	while (netIds->size() > 0)
	{
		NetworkDecor pack = netIds->front();

		const std::vector<std::shared_ptr<DecorationObject>>* vec = m_scene.getGameObjects<DecorationObject>();
		for (int i = 0; i < vec->size(); i++)
		{
			if (vec->at(i)->getDecorId() == pack.decorId)
			{
				vec->at(i)->takeDamage(pack.byBomb, true);
				break;
			}
		}

		netIds->pop_front();
	}
}

void SceneManager::updateNetworkMinerals()
{
	std::vector<NetShared::MineralDamage>* mineralEvents = &Client::getInstance()->m_receivedMineralDamage;
	const std::vector<std::shared_ptr<Mineral>>* minerals = m_scene.getGameObjects<Mineral>();

	if (mineralEvents->size() > 0)
	{
		for (int i = 0; i < minerals->size(); i++)
		{
			for (int j = 0; j < mineralEvents->size(); j++)
			{
				if (minerals->at(i)->getNetworkId() == mineralEvents->at(j).mineralId
					&& mineralEvents->at(j).playerId != Client::getInstance()->getClientId())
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

void SceneManager::generateCave(float scale, int nrOfPlayers, uint32_t seed, int id)
{
	const float density = 130 / 20;
	int size = (int)density * (int)scale;
	m_scene.m_mc->init(size, size, size, scale);

	m_scene.m_mc->generateData_testCave(nrOfPlayers, seed);

	if (m_scene.m_EnableTerrainCollision)
		m_scene.m_mc->runAllMarchingCubes(*Physics::get());
	else
		m_scene.m_mc->runAllMarchingCubes();

	const std::vector<std::shared_ptr<DepositStation>>* depos = m_scene.getGameObjects<DepositStation>();
	for (size_t i = 0; i < depos->size(); i++)
		depos->at(i)->markForDeletion();

	// Create the deposit stations
	int nrOfStations = nrOfPlayers > 3 ? 2 : 1;
	for (size_t i = 0; i < nrOfStations; i++)
		m_scene.addGameObject(std::make_shared<DepositStation>(float3(-5.0f), m_scene.m_mc->getScale().y, i));

	m_scene.m_player.setPosition(m_scene.m_mc->getPlayerSpawnPositions().at(id % nrOfPlayers));

	if (Client::getInstance()->m_gameState == ClientGameState::spectateGame)
		Graphics::getInstance()->getCamera(0).setPosition(float3(Client::getInstance()->m_lobbySettings.mapsize * 0.5f, Client::getInstance()->m_lobbySettings.mapsize * 0.5f, -5));

	// mineral generation and placement
	const std::vector<std::shared_ptr<Mineral>>* mineral = m_scene.getGameObjects<Mineral>();
	for (size_t i = 0; i < mineral->size(); i++)
		mineral->at(i)->markForDeletion();

	const std::vector<std::shared_ptr<MineralShard>>* mineralShards = m_scene.getGameObjects<MineralShard>();
	for (size_t i = 0; i < mineralShards->size(); i++)
		mineralShards->at(i)->markForDeletion();

	int nrOfMinerals = nrOfPlayers * NR_OF_MINERALS_PER_PLAYER;
	if (Client::getInstance()->m_networkActive && Client::getInstance()->m_gameState != ClientGameState::offline)
	{
		nrOfMinerals = Client::getInstance()->m_lobbySettings.mineralDensity * int(Client::getInstance()->m_lobbySettings.mapsize);
	}

	std::vector<std::shared_ptr<Mineral>> tempMinerals(nrOfMinerals);
	for (int i = 0; i < nrOfMinerals; i++)
	{
		tempMinerals[i] = m_scene.createGameObject<Mineral>();
		tempMinerals[i]->setNetworkId(m_mineralNetIDCount++);
	}
	MineralPlacer::placeMinerals(*m_scene.m_mc.get(), nrOfMinerals, tempMinerals);
	for (int i = 0; i < tempMinerals.size(); i++)
	{
		//float3 rgbColor = 1.25f * Normalize(m_scene.m_mc->sampleTerrainColor(tempMinerals[i]->getPosition()));
		float3 rgbColor = m_scene.m_mc->sampleTerrainColor(tempMinerals[i]->getPosition());
		rgbColor.x = Clamp<float>(rgbColor.x, 0, 1);
		rgbColor.y = Clamp<float>(rgbColor.y, 0, 1);
		rgbColor.z = Clamp<float>(rgbColor.z, 0, 1);
		float3 hsvColor = rgb2hsv(rgbColor);
		float3 mineralColor = hsv2rgb(float3(hsvColor.x, 0.9f, hsvColor.z));
		float3 lightColor = hsv2rgb(float3(hsvColor.x, 0.6f, hsvColor.z));
		tempMinerals[i]->setColor(mineralColor);
		tempMinerals[i]->setLightColor(lightColor);
		//tempMinerals[i]->setColor(m_scene.m_mc->sampleTerrainColor(tempMinerals[i]->getPosition()));

	}

	// decorative objects generation and placement
	const std::vector<std::shared_ptr<DecorationObject>>* decor = m_scene.getGameObjects<DecorationObject>();
	for (size_t i = 0; i < decor->size(); i++)
		decor->at(i)->markForDeletion();

	float decorMul = 3.f;
	int nrOfDecors = (int)(NR_OF_MINERALS_PER_PLAYER * decorMul);
	if (Client::getInstance()->m_networkActive && Client::getInstance()->m_gameState != ClientGameState::offline)
	{
		float sizeFactor = pow(Client::getInstance()->m_lobbySettings.mapsize / 20.f, 1.5f);
		nrOfDecors = (int)(NR_OF_MINERALS_PER_PLAYER * decorMul * sizeFactor);
	}

	std::vector<std::shared_ptr<DecorationObject>> tempDecors(nrOfDecors);
	for (int i = 0; i < nrOfDecors; i++)
	{
		tempDecors[i] = m_scene.createGameObject<DecorationObject>();
		tempDecors[i]->setDecorId(i);
	}
	DecorationPlacer::placeDecorObjects(m_scene.m_mc.get(), nrOfDecors, tempDecors);


	/* borders */
	float3 boxPositions[6] = {
		float3(1,0,0),
		float3(0,1,0),
		float3(0,0,1),
		float3(-1,0,0),
		float3(0,-1,0),
		float3(0,0,-1),
	};
	float boxWallWidth = 0.001f;
	float3 boxScales[6] = {
		float3(boxWallWidth,1,1),
		float3(1,boxWallWidth,1),
		float3(1,1,boxWallWidth),
		float3(boxWallWidth,1,1),
		float3(1,boxWallWidth,1),
		float3(1,1,boxWallWidth),
	};
	float4x4 mcMatrix =	m_scene.m_mc->getMatrix();
	for (size_t i = 0; i < 6; i++)
	{
		float3 pos = float3::Transform(float3(0.5f) + boxPositions[i] * 0.5f, mcMatrix);
		float3 scale = boxScales[i] * m_scene.m_mc->getScale();
		std::shared_ptr<ImpenetrableBox> box = std::make_shared<ImpenetrableBox>(pos, scale);
		m_scene.addGameObject(box);
	}

	// generate terrain meshes
	if (m_scene.m_EnableTerrainCollision)
		m_scene.m_mc->runAllMarchingCubes(*Physics::get());
	else
		m_scene.m_mc->runAllMarchingCubes();

	// place decor
	m_scene.m_mc->placeDecor();
}

void SceneManager::generateHotSpot()
{
	callSrand();
	int nrExtraMinerals = 8; // Maybe base on Client::getInstance()->m_lobbySettings.mineralDensity somehow
	int nrOfMinerals = 1 + nrExtraMinerals;

	std::vector<std::shared_ptr<Mineral>> tempMinerals(nrOfMinerals);
	tempMinerals[0] = m_scene.createGameObject<MineralHotspot>();
	tempMinerals[0]->setNetworkId(m_mineralNetIDCount++);

	for (int i = 1; i < nrOfMinerals; i++)
	{
		tempMinerals[i] = m_scene.createGameObject<Mineral>();
		tempMinerals[i]->setNetworkId(m_mineralNetIDCount++);
	}
	MineralPlacer::placeHotspot(*m_scene.m_mc.get(), tempMinerals);
}

void SceneManager::generatePowerupBox(NetworkID id, PowerupType type, float health)
{
	callSrand();
	std::shared_ptr<PowerupBox> box = std::make_shared<PowerupBox>(health);
	m_scene.addGameObject(box);

	// Find position in cave
	float3 pos;
	float3 dir = float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1));
	dir.Normalize();
	float3 scale = m_scene.m_mc->getScale();
	do
	{
		pos = RandomFloat3(0.f, 1.f) * scale;
	} while (m_scene.m_mc->isInGround(pos));

	float dist = 10;
	float3 intersectPosition, intersectNormal;
	float3 rayDir = float3(RandomFloat(-1.f, 1.f), -0.5, RandomFloat(-1.f, 1.f));

	if (m_scene.m_mc->raycast(pos, rayDir, dist, intersectPosition, intersectNormal)) {
		pos = intersectPosition;
		dir = intersectNormal;
	}

	box->setPosition(pos);
	box->lookTo(dir);	// Set rotation based on terrain normal
	box->rotateByAxis(dir, RandomFloat(0.f, (float)M_PI * 2));	// Rotate along normal

	box->setNetworkId(id);
	box->setType(type);
}

void SceneManager::generatePowerup(float3 pos)
{
	//Client* networkClient = Client::getInstance();
	//if (networkClient->m_networkActive && networkClient->m_lobbySettings.seed != NULL)
		//srand(networkClient->m_lobbySettings.seed + m_powerupsSpawned);
	//int random = rand() % Powerup::PowerTypes::nr_powerups;

	// set powerup type, either with subclasses or power id
	//std::shared_ptr<Powerup> pu = m_scene.createGameObject<Powerup>();
	//pu->setPowerupType(random);
	//pu->setPosition(pos);

	//todo: set networkID

	//m_powerupsSpawned++;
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

uint32_t SceneManager::getSeed() const
{
	Client* networkClient = Client::getInstance();
	if (networkClient->m_networkActive && networkClient->m_lobbySettings.seed != NULL)
		return Client::getInstance()->m_lobbySettings.seed;
	else
		return rand();
}

void SceneManager::callSrand()
{
	uint32_t seed = getSeed() + m_srandTimesCalled++;
	srand(seed);
}

void SceneManager::createWorms(size_t wormCount)
{
	size_t wormCounter = wormCount;
	const std::vector<CaveCarver::StructurePoint> structurePoints = m_scene.m_mc->getStructurePoints();
	size_t iterationLimit = wormCount * 2;
	while (structurePoints.size() > 0 && wormCounter > 0 && iterationLimit > 0)
	{
		float3 rPos = structurePoints[rand() % structurePoints.size()].pos; // pick random structure point
		float3 rDir = RandomFloat3(-1, 1);
		rDir.Normalize();
		float distance = 100;
		float3 intersectionPosition, intersectionNormal;
		if (m_scene.m_mc->raycast(rPos, rDir, distance, intersectionPosition, intersectionNormal))
		{
			float3 forward = intersectionNormal.Cross(float3::Up);
			forward.Normalize();
			float3 left = intersectionNormal.Cross(forward);
			left.Normalize();
			float4x4 rotMat = float4x4(left, intersectionNormal, forward);
			DirectX::SimpleMath::Quaternion rotation = DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(rotMat);
			rotation = rotation * DirectX::SimpleMath::Quaternion::CreateFromAxisAngle(intersectionNormal, RandomFloat(0, DirectX::XM_2PI));

			m_scene.createNetworkGameObject(Scene::NetworkClass::NOT_Worm, intersectionPosition, rotation);
			wormCounter--;
		}
		iterationLimit--; // will abort while loop if taking too many attempts
	}
	if (wormCounter > 0) {
		// failed placing all worms
		ErrorLogger::logWarning("(SceneManager::createWorms) Failed creating all worms. Placed (" + std::to_string(wormCounter) + "/" + std::to_string(wormCount) + ").");
	}
}

float3 SceneManager::calcDynamitePos()
{
	Camera& camera = Graphics::getInstance()->getCamera(0);

	float3 dynamitePos = camera.getPosition() + camera.getUp() * -0.12f;
	float3 intersectionPoint;
	float3 intersectionNormal;
	float dynamiteHoldRange = 0.301f;
	float dist = dynamiteHoldRange;
	m_scene.m_mc->raycast(dynamitePos, camera.getForward(), dist, intersectionPoint, intersectionNormal);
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

void SceneManager::moveDepositStation(int stationId)
{
	callSrand();

	const std::vector<std::shared_ptr<DepositStation>>* depos = m_scene.getGameObjects<DepositStation>();

	for (std::shared_ptr<DepositStation> d : *depos)
	{
		if (d->getStationId() == stationId)
		{		
			// Find position in cave
			float3 pos;
			float3 scale = m_scene.m_mc->getScale();
			do
			{
				pos = RandomFloat3(0.1f, 0.9f) * scale;
			} while (m_scene.m_mc->isInGround(pos));


			float3 forward = float3(0.f, -1.f, 0.f);
			float rayDistance = 10.f;
			float3 intersectionPoint, intersectionNormal;

			bool groundSpotFound = m_scene.m_mc->raycast(pos, forward, rayDistance, intersectionPoint, intersectionNormal);
			if (groundSpotFound)
				pos = intersectionPoint;
			else
				ErrorLogger::logWarning("Could not place deposit station on ground");

			d->setTargetPosition(pos - float3(0, 0.09f, 0));
			d->initSpotLights();
			m_scene.m_mc->damageCylinder(pos - float3(0, 0.1f, 0), 1, 1);
		}
	}
}

void SceneManager::drawUI_textAboveHeads()
{
	Camera& camera = Graphics::getInstance()->getActiveCamera();
	// enemy player within radius
	const std::vector<std::shared_ptr<EnemyPlayer>>* enemies = &m_scene.m_enemyDummies;
	for (size_t i = 0; i < enemies->size(); i++)
	{
		if (Client::getInstance()->m_gameState == ClientGameState::spectateGame)
		{
			drawTextAboveEnemy(enemies->at(i));
		}
		else
		{
			float distance = (enemies->at(i)->getPosition() - camera.getPosition()).Length();
			float3 rayPoint = camera.getPosition();
			float3 rayDir = enemies->at(i)->getPosition() - rayPoint;
			rayDir.Normalize();
			float3 intersectionPoint, intersectionNormal;
			float rayLength = distance;
			bool occluded = m_scene.m_mc->raycast(rayPoint, rayDir, rayLength, intersectionPoint, intersectionNormal) && rayLength < distance;
			if (occluded)
				continue;
			if (distance < m_hoveringText_visibleRadius) // is withing radius and not occluded
				drawTextAboveEnemy(enemies->at(i));
			float planeMappedDistance = tan(acos(rayDir.Dot(camera.getForward()))) * distance; // distance to target on plane
			if (planeMappedDistance < m_hoveringText_lookAtVisibilityThreshold) // is looking at 
				drawTextAboveEnemy(enemies->at(i));
		}
	}

	// bot player within radius
	const std::vector<std::shared_ptr<BotPlayer>>* bots = m_scene.getGameObjects<BotPlayer>();
	for (size_t i = 0; i < bots->size(); i++)
	{
		if (Client::getInstance()->m_gameState == ClientGameState::spectateGame)
		{
			drawTextAboveBot(bots->at(i));
		}
		else
		{
			float distance = (bots->at(i)->getPosition() - camera.getPosition()).Length();
			float3 rayPoint = camera.getPosition();
			float3 rayDir = bots->at(i)->getPosition() - rayPoint;
			rayDir.Normalize();
			float3 intersectionPoint, intersectionNormal;
			float rayLength = distance;
			bool occluded = m_scene.m_mc->raycast(rayPoint, rayDir, rayLength, intersectionPoint, intersectionNormal) && rayLength < distance;
			if (occluded)
				continue;
			if (distance < m_hoveringText_visibleRadius) // is withing radius and not occluded
				drawTextAboveBot(bots->at(i));
			float planeMappedDistance = tan(acos(rayDir.Dot(camera.getForward()))) * distance; // distance to target on plane
			if (planeMappedDistance < m_hoveringText_lookAtVisibilityThreshold) // is looking at 
				drawTextAboveBot(bots->at(i));
		}
	}
}

void SceneManager::drawTextAboveEnemy(std::shared_ptr<EnemyPlayer> enemy)
{
	Camera& camera = Graphics::getInstance()->getActiveCamera();
	float3 position = enemy->getPosition() + float3::Transform(m_hoveringText_offset, enemy->getRotationMatrix()) * 1;
	float distance = (position - camera.getPosition()).Length();
	// transform to screen coord
	float4x4 viewMat = Graphics::getInstance()->getActiveCamera().getViewMatrix();
	float4x4 perspectiveMat = Graphics::getInstance()->getActiveCamera().getPerspectiveMatrix();
	float4 hPos = float4::Transform(float4(position.x, position.y, position.z, 1), perspectiveMat);
	if (hPos.w > 0)
	{
		hPos /= hPos.w;
		float2 uv = float2(Map(hPos.x, -1, 1, 0, 1), 1 - Map(hPos.y, -1, 1, 0, 1)); // transform [-1, 1] -> [0, 1]
		float2 fSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
		float2 screenCoord = uv * fSize;
		m_UI_hoveringPlayerName->setTranslation(screenCoord.x, screenCoord.y);
		float scale = Clamp<float>(distance, m_hoveringText_distanceRange.x, m_hoveringText_distanceRange.y);
		scale = Map(scale, m_hoveringText_distanceRange.x, m_hoveringText_distanceRange.y, m_hoveringText_scaleRange.y, m_hoveringText_scaleRange.x);
		m_UI_hoveringPlayerName->setScale(scale);
		m_UI_hoveringPlayerName->setText(toWideString(enemy->getPlayerName()));
		m_UI_hoveringPlayerName->render();
	}
}

void SceneManager::drawTextAboveBot(std::shared_ptr<BotPlayer> bot)
{
	Camera& camera = Graphics::getInstance()->getActiveCamera();
	float3 position = bot->getPosition() + float3::Transform(m_hoveringText_offset_bot, bot->getRotationMatrix()) * 1;
	float distance = (position - camera.getPosition()).Length();
	// transform to screen coord
	float4x4 viewMat = Graphics::getInstance()->getActiveCamera().getViewMatrix();
	float4x4 perspectiveMat = Graphics::getInstance()->getActiveCamera().getPerspectiveMatrix();
	float4 hPos = float4::Transform(float4(position.x, position.y, position.z, 1), perspectiveMat);
	if (hPos.w > 0)
	{
		hPos /= hPos.w;
		float2 uv = float2(Map(hPos.x, -1, 1, 0, 1), 1 - Map(hPos.y, -1, 1, 0, 1)); // transform [-1, 1] -> [0, 1]
		float2 fSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
		float2 screenCoord = uv * fSize;
		m_UI_hoveringPlayerName->setTranslation(screenCoord.x, screenCoord.y);
		float scale = Clamp<float>(distance, m_hoveringText_distanceRange.x, m_hoveringText_distanceRange.y);
		scale = Map(scale, m_hoveringText_distanceRange.x, m_hoveringText_distanceRange.y, m_hoveringText_scaleRange.y, m_hoveringText_scaleRange.x);
		m_UI_hoveringPlayerName->setScale(scale);
		m_UI_hoveringPlayerName->setText(toWideString(bot->getName()));
		m_UI_hoveringPlayerName->render();
	}
}

void SceneManager::update(double dt)
{
	if ((Client::getInstance()->m_networkActive && Client::getInstance()->m_gameState == ClientGameState::offline))
		return;

	// DEBUG change intensity of all minerals
	//if (ImGui::Begin("Light Debug")) {
	//	static float2 lightIntensityRange;
	//	ImGui::InputFloat2("Intensity Range", (float*)&lightIntensityRange);
	//	if (ImGui::Button("Update Lights")) {
	//		const std::vector<std::shared_ptr<Mineral>>* minerals = m_scene.getGameObjects<Mineral>();
	//		if (minerals) {
	//			for (size_t i = 0; i < minerals->size(); i++)
	//			{
	//				std::shared_ptr<Mineral> mineral = minerals->at(i);
	//				mineral->setLightColor(mineral->getColor());
	//				mineral->setLightIntensity(RandomFloat(lightIntensityRange.x, lightIntensityRange.y));
	//			}
	//		}
	//	}
	//}
	//ImGui::End();


	IO* io = IO::get();
	Physics* physics = Physics::get();

	// Update all gameobjects in scene
	Profiler::start("GameObjects");
	m_scene.update(dt); // important to update early in update call
	m_stationLocaliser.update(dt);
	m_bombWarnings.update(dt);
	m_enemyHealthBars.update(dt);
	Profiler::stop();

	Profiler::start("GameMode");
	gameModeUpdate(io, (float)dt);
	Profiler::stop();

	Profiler::start("Update network objects");
	updateEnemies(dt);
	updateDrops();
	updatePowerups(dt);
	updateNetworkMinerals();
	updateDecorDestruction();
	Profiler::stop();

	Profiler::start("Update physics");
	physics->update(dt);
	Profiler::stop();

	GameTimeEvent event;
	event.timeLeft = Client::getInstance()->m_gameTimeLimit;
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

	m_scene.m_mc->runQueuedMarchingCubes(*physics);
	Profiler::start("Update terrain active physics");
	m_scene.m_mc->updateCubesPhysicsActive();
	Profiler::stop();

	// Update all gameobjects in scene
	m_scene.update(dt);

	m_stationLocaliser.update(dt);
	m_bombWarnings.update(dt);

#if DEV_MODE
	static bool showSceneProperties = false;
	static bool showReverbSettings = false;
	static bool showTerrainFlow = false;
	static bool showBotMenu = false;
	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
	{
		if (ImGui::BeginMainMenuBar())
		{
			if (ImGui::BeginMenu("Scene"))
			{
				ImGui::Checkbox("Show Scene Properties", &showSceneProperties);
				ImGui::Checkbox("Show Reverb Settings", &showReverbSettings);
				ImGui::Checkbox("Show Terrain flow settings", &showTerrainFlow);
				ImGui::Checkbox("Show Bot settings", &showBotMenu);
				ImGui::EndMenu();
			}
			ImGui::EndMainMenuBar();
		}
	}
	if (showSceneProperties)
	{
		if (ImGui::Begin("Scene properties", &showSceneProperties, ImGuiWindowFlags_AlwaysAutoResize))
			m_scene.imgui_properties();
		ImGui::End();
	}
	if (showReverbSettings)
	{
		if (ImGui::Begin("Reverb settings", &showReverbSettings, ImGuiWindowFlags_AlwaysAutoResize))
			m_scene.m_eam->imgui_properties();
		ImGui::End();
	}
	if (showTerrainFlow)
		m_scene.m_mc->visualizeDataField();
	if (showBotMenu)
	{
		if (ImGui::Begin("Bots", &showBotMenu, ImGuiWindowFlags_AlwaysAutoResize)) {
			if (ImGui::Button("Add bot"))
				createBots(1);

			const std::vector<std::shared_ptr<BotPlayer>>* botPlayers = m_scene.getGameObjects<BotPlayer>();
			if (botPlayers != nullptr) {
				ImGui::Text("Bot Count: %i", botPlayers->size());
				for (size_t i = 0; i < botPlayers->size(); i++)
				{
					std::string label = "Bot #" + std::to_string(i);
					if (ImGui::TreeNodeEx(label.c_str())) {
						botPlayers->at(i)->imgui_properties();
						ImGui::TreePop();
					}
				}
			}
		}
		ImGui::End();
	}
#endif

	float gameTimeLeft = Client::getInstance()->m_gameTimeLimit;
	int gameTimeSetting = Client::getInstance()->m_lobbySettings.gameTime * 60;
	int spawnInterval = 60;

	if (Client::getInstance()->m_gameState != ClientGameState::offline)
	{
		spawnInterval = Client::getInstance()->m_lobbySettings.hotSpotFrequency;
	}

	if (gameTimeLeft != gameTimeSetting && gameTimeLeft > 0.f && spawnInterval != 0)
	{
		int timeInMatch = gameTimeSetting - (int)std::ceil(gameTimeLeft);
		timeInMatch -= 120; //No hotspots during first two minutes
		if (m_nrOfHotSpotsPlaced < timeInMatch / spawnInterval)
		{
			m_nrOfHotSpotsPlaced++;
			HotspotSpawnedEvent event;
			event.dispatch();

			Client* networkClient = Client::getInstance();
			generateHotSpot();
			m_stationLocaliser.showHotspots();
		}
	}

	// Uncomment to test pickups
	//static double time = 0;
	//time += dt;
	//if (time > 1)
	//{
	//	generatePowerupBoxes();
	//	time -= 1;
	//}
}

void SceneManager::draw()
{
	m_scene.draw();
}

void SceneManager::drawUI()
{
	Profiler::start("StationLocaliser");
	m_stationLocaliser.drawUI();
	Profiler::stop();
	Profiler::start("BombWarning");
	m_bombWarnings.drawUI();
	Profiler::stop();
	Profiler::start("NameAboveHeads");
	drawUI_textAboveHeads();
	Profiler::stop();
	Profiler::start("EnemyHealthBars");
	m_enemyHealthBars.draw();
	Profiler::stop();
}

void SceneManager::load(std::string sceneName)
{

}

void SceneManager::createCave()
{
	Client* networkClient = Client::getInstance();
	m_mineralNetIDCount = 0;
	m_nrOfHotSpotsPlaced = 0;
	m_srandTimesCalled = 0;

	float caveScale = 20.f;
	if (networkClient->m_networkActive && !m_syncedCaveCreated && networkClient->m_lobbySettings.seed != NULL)
	{
		if (Client::getInstance()->m_networkActive && Client::getInstance()->m_gameState != ClientGameState::offline)
			caveScale = Client::getInstance()->m_lobbySettings.mapsize;
		generateCave(caveScale, networkClient->m_lobbySettings.nrOfPlayers, networkClient->m_lobbySettings.seed, networkClient->m_placeInVector);

		// Create worms if host
		if (Client::getInstance()->isHost())
			createWorms(Client::getInstance()->m_lobbySettings.wormCount * Client::getInstance()->getPlayerStatCount());

		m_syncedCaveCreated = true;
		m_caveCreated = false;
	}
	else if (!networkClient->m_networkActive && !m_caveCreated)
	{
#if !DEV_MODE
		srand((unsigned int)time(NULL));
#endif
		srand((unsigned int)time(NULL));
		if (IO::get()->keyDown(DirectX::Keyboard::R))
			srand((unsigned int)time(NULL));

		generateCave(caveScale, 8, rand(), 0);

		createBots(1);

		// Create Worms
		//createWorms(10);

		m_caveCreated = true;
		m_syncedCaveCreated = false;
	}
}

SceneManager::SceneManager()
{
	m_stationLocaliser.link(&m_scene);
	m_bombWarnings.link(&m_scene);
	m_enemyHealthBars.link(&m_scene);

	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 50.0f);
	titleTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	m_UI_hoveringPlayerName = std::make_shared<Text>(GridPosition(float2(), float2(400.f, 50.f)), titleTextFormat, L"TEMP");
	attach<SpawnPowerUp>();
	attach<PlayerDeadEvent>();
	attach<Event_ClaimedPowerupShard>();
	attach<Event_TerrainDestruction>();
	attach<CloseDepositStation>();
	attach<MoveDepositStation>();
	attach<DepositInfoEvent>();

	MeshRepository::getInstance()->waitForPreload();
	AnimationRepository::getInstance()->waitForPreload();
}

void SceneManager::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (SpawnPowerUp::getEventID() == id)
	{
		const SpawnPowerUp* v = static_cast<const SpawnPowerUp*>(e);
		generatePowerup(v->position);
	}
	if (PlayerDeadEvent::getEventID() == id)
	{
		const PlayerDeadEvent* v = static_cast<const PlayerDeadEvent*>(e);
		if (v->dead && v->timer <= 0) {
			// clear all local client effects
			for (std::list<PowerupEffectInstance>::iterator iter = m_powerupEffectInstances.begin(); iter != m_powerupEffectInstances.end(); iter++) {
				PowerupEffectInstance& instance = *iter;
				bool isLocalClient = (instance.info.claimId == Client::getInstance()->getClientId());
				if (isLocalClient) {
					instance.timer = 0; // deletion and event dispatch will trigger next update call.
				}
			}
		}
	}
	if (Event_ClaimedPowerupShard::getEventID() == id) {
		const Event_ClaimedPowerupShard* v = static_cast<const Event_ClaimedPowerupShard*>(e);
		bool isLocalPlayer = (Client::getInstance()->getClientId() == v->clientId_claimer);
		if (isLocalPlayer) {
			// play pickup sound
			AudioController::getInstance()->quickPlay("mineral_pickup");

			// send score event
			DropAmountEvent event;
			event.minerals = v->nrOfMinerals;
			event.dispatch();
		}
	}
	if (Event_TerrainDestruction::getEventID() == id) {
		const Event_TerrainDestruction* data = static_cast<const Event_TerrainDestruction*>(e);
		m_scene.m_mc->damageSphere(data->position, data->radius, 0.5f);
	}
	if (CloseDepositStation::getEventID() == id)
	{
		const CloseDepositStation* data = static_cast<const CloseDepositStation*>(e);
		const std::vector<std::shared_ptr<DepositStation>>* depos = m_scene.getGameObjects<DepositStation>();

		for (std::shared_ptr<DepositStation> d : *depos)
		{
			if (d->getStationId() == data->stationId)
				d->closeStation();
		}
	}
	if (MoveDepositStation::getEventID() == id)
	{
		const MoveDepositStation* data = static_cast<const MoveDepositStation*>(e);
		moveDepositStation(data->stationId);
		m_stationLocaliser.showStation(data->stationId);
	}
	if (DepositInfoEvent::getEventID() == id)
	{
		const DepositInfoEvent* data = static_cast<const DepositInfoEvent*>(e);
		const std::vector<std::shared_ptr<DepositStation>>* depos = m_scene.getGameObjects<DepositStation>();

		for (std::shared_ptr<DepositStation> d : *depos)
		{
			if (d->getStationId() == data->stationId)
				d->updateInventory(data->stationInventory, data->stationCapacity);
		}
	}
}

void SceneManager::orbitPlayer(int id)
{
	m_orbit = true;
	m_orbitTarget = id;
	m_scrollStep = IO::get()->scrollWheel();
}

void SceneManager::startBenchmark()
{
	m_scene.m_mc->generateData_testCave(8, 26500);
	const std::vector<std::shared_ptr<Mineral>>* mineral = m_scene.getGameObjects<Mineral>();
	for (size_t i = 0; i < mineral->size(); i++)
		mineral->at(i)->markForDeletion();

	const std::vector<std::shared_ptr<MineralShard>>* mineralShards = m_scene.getGameObjects<MineralShard>();
	for (size_t i = 0; i < mineralShards->size(); i++)
		mineralShards->at(i)->markForDeletion();

	int nrOfMinerals = 8 * NR_OF_MINERALS_PER_PLAYER;
	std::vector<std::shared_ptr<Mineral>> tempMinerals(nrOfMinerals);
	for (int i = 0; i < nrOfMinerals; i++)
	{
		tempMinerals[i] = m_scene.createGameObject<Mineral>();
		tempMinerals[i]->setNetworkId(m_mineralNetIDCount++);
	}
	MineralPlacer::placeMinerals(*m_scene.m_mc.get(), nrOfMinerals, tempMinerals);
	for (int i = 0; i < tempMinerals.size(); i++)
	{
		//float3 rgbColor = 1.25f * Normalize(m_scene.m_mc->sampleTerrainColor(tempMinerals[i]->getPosition()));
		float3 rgbColor = m_scene.m_mc->sampleTerrainColor(tempMinerals[i]->getPosition());
		rgbColor.x = Clamp<float>(rgbColor.x, 0, 1);
		rgbColor.y = Clamp<float>(rgbColor.y, 0, 1);
		rgbColor.z = Clamp<float>(rgbColor.z, 0, 1);
		float3 hsvColor = rgb2hsv(rgbColor);
		float3 mineralColor = hsv2rgb(float3(hsvColor.x, 0.9f, hsvColor.z));
		float3 lightColor = hsv2rgb(float3(hsvColor.x, 0.6f, hsvColor.z));
		tempMinerals[i]->setColor(mineralColor);
		tempMinerals[i]->setLightColor(lightColor);
		//tempMinerals[i]->setColor(m_scene.m_mc->sampleTerrainColor(tempMinerals[i]->getPosition()));

	}

	// decorative objects generation and placement
	const std::vector<std::shared_ptr<DecorationObject>>* decor = m_scene.getGameObjects<DecorationObject>();
	for (size_t i = 0; i < decor->size(); i++)
		decor->at(i)->markForDeletion();

	float decorMul = 3.f;
	int nrOfDecors = (int)(NR_OF_MINERALS_PER_PLAYER * decorMul);
	std::vector<std::shared_ptr<DecorationObject>> tempDecors(nrOfDecors);
	for (int i = 0; i < nrOfDecors; i++)
	{
		tempDecors[i] = m_scene.createGameObject<DecorationObject>();
		tempDecors[i]->setDecorId(i);
	}
	DecorationPlacer::placeDecorObjects(m_scene.m_mc.get(), nrOfDecors, tempDecors);

	m_godMode = true;
	m_benchmark = true;
	m_benchmarkIndex = 0;

	m_scene.m_player.hideTools(true);
	Graphics::getInstance()->getCamera(0).setPosition(float3(16.0f, 9.0f, 8.6f));

	float3 rotation = VectorToEulerAngles(float3(0.2f, 0.2f, 1.0f));
	Graphics::getInstance()->getCamera(0).setYawPitchRoll(rotation.y, rotation.x, rotation.z);

	if (m_benchmarkCameraSteps.size() == 0)
	{
		m_benchmarkCameraSteps.push_back(float3(16.9f, 9.7f, 10.8f));
		m_benchmarkCameraSteps.push_back(float3(15.6f, 10.0f, 11.8f));
		m_benchmarkCameraSteps.push_back(float3(13.2f, 10.0f, 11.8f));
		m_benchmarkCameraSteps.push_back(float3(12.2f, 7.4f, 10.5f));
		m_benchmarkCameraSteps.push_back(float3(13.9f, 5.6f, 7.1f));
		m_benchmarkCameraSteps.push_back(float3(15.9f, 4.2f, 5.5f));
		m_benchmarkCameraSteps.push_back(float3(17.3f, 2.8f, 4.2f));
		m_benchmarkCameraSteps.push_back(float3(16.8f, 1.9f, 2.4f));
	}
}

void SceneManager::createBots(size_t count)
{
	for (size_t i = 0; i < count; i++)
	{
		std::shared_ptr<BotPlayer> bot = m_scene.createGameObject<BotPlayer>();
		bot->setPosition(m_scene.m_mc->getPlayerSpawnPositions()[rand() % m_scene.m_mc->getPlayerSpawnPositions().size()]); // pick random spawn location
		//bot->setPosition(m_scene.m_player.getPosition());
	}
}

void SceneManager::updateBenchmark(float dt)
{
	Camera& camera = Graphics::getInstance()->getCamera(0);

	if (m_benchmarkTimer < 3.0f)
	{
		m_benchmarkTimer += dt;

		if (m_benchmarkTimer >= 3.0f)
			Profiler::getInstance()->startBenchmark();
	}
	else
	{
		float3 currentDir = camera.getForward();
		float3 targetDir = m_benchmarkCameraSteps.at(m_benchmarkIndex) - camera.getPosition();

		float3 newDir = currentDir + (targetDir / targetDir.Length()) * 0.8f * (float)dt;
		newDir.Normalize();

		float3 rotation = VectorToEulerAngles(newDir);
		rotation.x = Clamp(rotation.x, 0.999f * -DirectX::XM_PI / 2, 0.999f * DirectX::XM_PI / 2);
		camera.setYawPitchRoll(rotation.y, rotation.x, rotation.z);

		camera.setPosition(camera.getPosition() + newDir * dt * 0.7f);

		if (targetDir.Length() < 0.4f)
		{
			m_benchmarkIndex++;
			if (m_benchmarkIndex >= m_benchmarkCameraSteps.size())
			{
				Profiler::getInstance()->stopBenchmark();

				m_benchmarkIndex = 0;
				m_benchmarkTimer = 0.0f;

				m_benchmark = false;
			}

			//Toss a bomb
			float3 dynamitePos = calcDynamitePos();
			float3 throwVec = camera.getForward() + float3(0.0f, 0.4f, 0.0f);
			throwVec.Normalize();
			m_scene.m_heldDynamite = m_scene.createGameObject<Dynamite>().get();
			m_scene.m_heldDynamite->init(CLIENT_ID_NULL, Dynamite::BombType::Bomb);
			m_scene.m_heldDynamite->physicsActive(true);
			m_scene.m_heldDynamite->ignite(m_bombFuseTime);
			m_scene.m_heldDynamite->setHeld(false);
			m_scene.m_heldDynamite->setRotation(camera.getRotation());
			m_scene.m_heldDynamite->setPosition(dynamitePos);
			m_scene.m_heldDynamite->addForce(throwVec * 500.0f);
			m_scene.m_heldDynamite = nullptr;
		}
	}
}
