#include "pch.h"
#include "SceneManager.h"
#include "AnimationRepository.h"
#include "Graphics.h"
#include "Profiler.h"
#include "Controls.h"
#include "Network.h"
#include "MineralPlacer.h"
#include "DecorationPlacer.h"
#include "ImpenetrableBox.h"
#include "Mineralhotspot.h"
#include "Powerup.h"
#include "ClusterBomb.h"
#include "Worm.h"
#include "BotPlayer.h"
#include "EnemyPlayer.h"
#include "DepositStation.h"
#include "MineralShard.h"
#include "MineralDrop.h"
#include "MatchState.h"
#include "PowerupDebugger.h"

void SceneManager::gameModeUpdate(IO* io, float dt)
{
	Physics* physics = Physics::get();
	GP* gp = GP::getInstance();

	if (io->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE)
	{
		Camera& camera = Graphics::getInstance()->getCamera(0);

#if DEV_MODE
		if (IO::keyPressed(DirectX::Keyboard::G) || gp->gamePadPressed(GamePadButton::LS))
		{
			bool godMode = m_scene.getPlayer().getGodMode();
			m_scene.getPlayer().setGodMode(!godMode);
			m_cameraSpeedMin = 0.7f;
			m_cameraSpeedMax = 1.0f;
			m_cameraRotationSpeedMin = 0.4f;
			m_cameraRotationSpeedMax = 1.0f;
		}
		if (io->keyDown(DirectX::Keyboard::Y))
		{
			m_cameraSteps.push_back(camera.getPosition());
		}
		if (io->keyDown(DirectX::Keyboard::U))
		{
			if (m_cameraSteps.size() > 0)
			{
				m_curCameraStepIndex = 0;
				m_cameraTravel = true;
			}
		}
		if (io->keyDown(DirectX::Keyboard::I))
		{
			m_cameraSteps.clear();
			m_cameraMovementSpeed = 3.f;
			m_cameraRotationSpeed = 0.0025f;
			m_cameraRotationSpeedMin = 0.5f;
			m_cameraSpeedMin = 0.7f;
		}
		if (io->keyDown(DirectX::Keyboard::N))
		{
			m_cameraRotationSpeedMin = m_cameraRotationSpeedMin + float(dt) * 0.1f;
		}
		if (io->keyDown(DirectX::Keyboard::M))
		{
			m_cameraRotationSpeedMin = m_cameraRotationSpeedMin - float(dt)* 0.1f;
		}
		if (io->keyDown(DirectX::Keyboard::V))
		{
			m_cameraSpeedMin = m_cameraSpeedMin + float(dt) * 0.1f;
		}

		if (io->keyDown(DirectX::Keyboard::B))
		{
			m_cameraSpeedMin = m_cameraSpeedMin - float(dt) * 0.1f;
		}
		if (io->keyDown(DirectX::Keyboard::L))
		{
			m_smoothCamera = true;
		}
		if (io->keyDown(DirectX::Keyboard::O))
		{
			m_smoothCamera = true;
		}

#endif

		if (m_scene.getPlayer().getGodMode())
		{
			if (m_orbit)
			{
				const std::vector<std::shared_ptr<EnemyPlayer>>* enemies = m_scene.getGameObjects<EnemyPlayer>();
				if (enemies) {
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
			}
			else if (m_benchmark)
			{
				updateBenchmark(dt);
			}
			else if (m_cameraTravel)
			{
				float3 currentDir = camera.getForward();
				float3 targetDir = m_cameraSteps.at(m_curCameraStepIndex) - camera.getPosition();
				float3 newDir = currentDir + (targetDir / targetDir.Length()) * 1.0f * dt;
				newDir.Normalize();

				float3 rotation = VectorToEulerAngles(newDir);
				rotation.x = Clamp(rotation.x, 0.999f * -DirectX::XM_PI / 2, 0.999f * DirectX::XM_PI / 2);
				camera.setYawPitchRoll(rotation.y, rotation.x, rotation.z);
				camera.setPosition(camera.getPosition() + newDir * 0.003f);

				if (targetDir.Length() < 0.2f)
				{
					m_curCameraStepIndex++;
					if (m_curCameraStepIndex >= m_cameraSteps.size())
					{
						m_curCameraStepIndex = 0;
						m_cameraTravel = false;
					}
				}
			}
			else if (m_smoothCamera)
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
				float camMoveSpeed = m_cameraMovementSpeed * (io->keyDown(DirectX::Keyboard::LeftControl) ? m_cameraSpeedMin : m_cameraSpeedMax);

				camera.move(camera.getRight()* movement.x* camMoveSpeed* float(dt));
				camera.move(camera.getUp()* movement.y* camMoveSpeed* float(dt));
				camera.move(camera.getForward()* movement.z* camMoveSpeed* float(dt));

				// Rotation (delta time should not be applied here)
				DirectX::XMINT2 mouseMovement = io->getMouseMovement();
				float3 rotation = VectorToEulerAngles(camera.getForward());
				float controllerRotationSpeed = float(dt) * 6.0f * gp->getControllerSensitivity();
				rotation.y += (io->keyDown(DirectX::Keyboard::LeftControl) ? m_cameraRotationSpeedMin : m_cameraRotationSpeedMax) * (mouseMovement.x * m_cameraRotationSpeed * io->getMouseSensitivity()) + (gp->rightStickX() * controllerRotationSpeed);
				rotation.x += (io->keyDown(DirectX::Keyboard::LeftControl) ? m_cameraRotationSpeedMin : m_cameraRotationSpeedMax) * (mouseMovement.y * m_cameraRotationSpeed * io->getMouseSensitivity()) + (gp->rightStickY() * -controllerRotationSpeed);

				rotation.x = Clamp(rotation.x, 0.999f * -DirectX::XM_PI / 2, 0.999f * DirectX::XM_PI / 2);
				camera.setYawPitchRoll(rotation.y, rotation.x, rotation.z);

				//Player movment - Player model moves after camera atm
				m_scene.getPlayer().setPosition(camera.getPosition());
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
				m_scene.getPlayer().setPosition(camera.getPosition());
			}
		}
	}

	m_scene.m_mc->update(dt);
}

Scene& SceneManager::getScene()
{
	return m_scene;
}

void SceneManager::generateCave(float scale, int nrOfPlayers, uint32_t seed, int spawnIndex)
{

	const LobbySettings& lobbySettings = Network::getInstance()->getLobbyManager().getLobby().getLobbySettings();

	const float density = 130 / 20;
	int size = (int)density * (int)scale;
	m_scene.m_mc->init(size, size, size, scale);

	m_scene.m_mc->generateData_testCave(nrOfPlayers, seed);
	callSrand();

	if (m_scene.m_EnableTerrainCollision)
		m_scene.m_mc->runQueuedMarchingCubes(*Physics::get());
	else
		m_scene.m_mc->runQueuedMarchingCubes();

	auto lamdaMarkForDeletion = [](auto& obj) {obj->markForDeletion(); };
	std::ranges::for_each(*m_scene.getGameObjects<DepositStation>(), lamdaMarkForDeletion);
	std::ranges::for_each(*m_scene.getGameObjects<Mineral>(), lamdaMarkForDeletion);
	std::ranges::for_each(*m_scene.getGameObjects<MineralShard>(), lamdaMarkForDeletion);
	std::ranges::for_each(*m_scene.getGameObjects<DecorationObject>(), lamdaMarkForDeletion);

	// Create the deposit stations
	if (Network::getInstance()->getGameConnectionType() == GameConnectionType::Host) { // only host should spawn deposit stations
		int nrOfStations = Network::getInstance()->getLobbyManager().getLobby().getLobbySettings().numberOfCarts;
		for (size_t i = 0; i < nrOfStations; i++) {
			std::shared_ptr<GameObject> obj = m_scene.createNetworkGameObject(Scene::NetworkClass::NOT_DepositStation, float3(-5.0f));
			DepositStation* station = static_cast<DepositStation*>(obj.get());
			float mapHeight = m_scene.m_mc->getScale().y;
			int stationIndex = (int)i;
			station->init(mapHeight, stationIndex);
		}
	}
	callSrand();

	const std::vector<float3> spawningLocations = m_scene.m_mc->getPlayerSpawnPositions();
	m_scene.getPlayer().setPosition(spawningLocations.at(spawnIndex % spawningLocations.size()));

	bool isSpectator = false; // old code: Network::getInstance()->m_gameState == ClientGameState::spectateGame
	if (isSpectator)
		Graphics::getInstance()->getCamera(0).setPosition(float3(lobbySettings.mapsize * 0.5f, lobbySettings.mapsize * 0.5f, -5));

	// mineral generation and placement
	int nrOfMinerals = lobbySettings.mineralDensity * int(lobbySettings.mapsize);
	std::vector<MineralPlacer::MineralInitializer> mineralInitializers = MineralPlacer::placeMinerals(*m_scene.m_mc.get(), nrOfMinerals);
	if (Network::getInstance()->getGameConnectionType() == GameConnectionType::Host) { // only host should spawn minerals
		for (const auto& mineralData : mineralInitializers)
		{
			std::shared_ptr<GameObject> mineral = m_scene.createNetworkGameObject(Scene::NetworkClass::NOT_Mineral);
			Mineral* mineralObj = static_cast<Mineral*>(mineral.get());
			Mineral::InitParams params;
			params.position = mineralData.transform.getPosition();
			params.rotation = mineralData.transform.getRotation();
			params.scale = mineralData.transform.getScale();
			params.mineralColor = mineralData.mineralColor;
			params.lightColor = mineralData.lightColor;
			params.setIndex = mineralData.setIndex;
			params.damage = mineralData.damage;
			mineralObj->init(params);
		}
	}
	callSrand();

	// decorative objects generation and placement
	float decorMul = 3.f;
	float sizeFactor = pow(lobbySettings.mapsize / 20.f, 1.5f);
	int nrOfDecors = (int)(NR_OF_MINERALS_PER_PLAYER * decorMul * sizeFactor);
	if (Network::getInstance()->getGameConnectionType() == GameConnectionType::Host) { // only host should spawn minerals
		std::vector<DecorationObject::InitParams> decorationsInitParams = DecorationPlacer::placeDecorObjects(*m_scene.m_mc.get(), nrOfDecors);
		for (auto& params : decorationsInitParams)
		{
			std::shared_ptr<GameObject> obj = m_scene.createNetworkGameObject(Scene::NetworkClass::NOT_Decoration);
			DecorationObject* decor = static_cast<DecorationObject*>(obj.get());
			decor->init(params);
		}
	}
	callSrand();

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
	float4x4 mcMatrix = m_scene.m_mc->getMatrix();
	for (size_t i = 0; i < 6; i++)
	{
		float3 pos = float3::Transform(float3(0.5f) + boxPositions[i] * 0.5f, mcMatrix);
		float3 scale = boxScales[i] * m_scene.m_mc->getScale();
		std::shared_ptr<ImpenetrableBox> box = std::make_shared<ImpenetrableBox>(pos, scale);
		m_scene.addGameObject(box);
	}

	// generate terrain meshes
	if (m_scene.m_EnableTerrainCollision)
		m_scene.m_mc->runQueuedMarchingCubes(*Physics::get());
	else
		m_scene.m_mc->runQueuedMarchingCubes();

	// place decor
	m_scene.m_mc->placeDecor();

	m_scene.m_mc->clearDiggHoles();
}

void SceneManager::generateAdventureCave(float scale, uint32_t seed)
{
	const LobbySettings& lobbySettings = Network::getInstance()->getLobbyManager().getLobby().getLobbySettings();

	const float density = 130 / 20;
	int size = (int)density * (int)scale;
	m_scene.m_mc->init(size, size, size, scale);

	//int nrOfPlayers = 4;
	//m_scene.m_mc->generateData_testCave(nrOfPlayers, seed);
	//callSrand();

	m_scene.m_mc->generateData_adventure();

	if (m_scene.m_EnableTerrainCollision)
		m_scene.m_mc->runQueuedMarchingCubes(*Physics::get());
	else
		m_scene.m_mc->runQueuedMarchingCubes();

	auto lamdaMarkForDeletion = [](auto& obj) {obj->markForDeletion(); };
	std::ranges::for_each(*m_scene.getGameObjects<DepositStation>(), lamdaMarkForDeletion);
	std::ranges::for_each(*m_scene.getGameObjects<Mineral>(), lamdaMarkForDeletion);
	std::ranges::for_each(*m_scene.getGameObjects<MineralShard>(), lamdaMarkForDeletion);
	std::ranges::for_each(*m_scene.getGameObjects<DecorationObject>(), lamdaMarkForDeletion);

	//// Create the deposit stations
	//if (Network::getInstance()->getGameConnectionType() == GameConnectionType::Host) { // only host should spawn deposit stations
	//	int nrOfStations = Network::getInstance()->getLobbyManager().getLobby().getLobbySettings().numberOfCarts;
	//	for (size_t i = 0; i < nrOfStations; i++) {
	//		std::shared_ptr<GameObject> obj = m_scene.createNetworkGameObject(Scene::NetworkClass::NOT_DepositStation, float3(-5.0f));
	//		DepositStation* station = static_cast<DepositStation*>(obj.get());
	//		float mapHeight = m_scene.m_mc->getScale().y;
	//		int stationIndex = (int)i;
	//		station->init(mapHeight, stationIndex);
	//	}
	//}
	//callSrand();

	// spawn player at starting location
	m_scene.getPlayer().setPosition(m_scene.m_mc->getPosition() + float3(0.5f, 1.f, 0.5f) * scale + float3(0, 0.5f, 0));

	// mineral generation and placement
	//int nrOfMinerals = lobbySettings.mineralDensity * int(lobbySettings.mapsize);
	//std::vector<MineralPlacer::MineralInitializer> mineralInitializers = MineralPlacer::placeMinerals(*m_scene.m_mc.get(), nrOfMinerals);
	//if (Network::getInstance()->getGameConnectionType() == GameConnectionType::Host) { // only host should spawn minerals
	//	for (const auto& mineralData : mineralInitializers)
	//	{
	//		std::shared_ptr<GameObject> mineral = m_scene.createNetworkGameObject(Scene::NetworkClass::NOT_Mineral);
	//		Mineral* mineralObj = static_cast<Mineral*>(mineral.get());
	//		Mineral::InitParams params;
	//		params.position = mineralData.transform.getPosition();
	//		params.rotation = mineralData.transform.getRotation();
	//		params.scale = mineralData.transform.getScale();
	//		params.mineralColor = mineralData.mineralColor;
	//		params.lightColor = mineralData.lightColor;
	//		params.setIndex = mineralData.setIndex;
	//		params.damage = mineralData.damage;
	//		mineralObj->init(params);
	//	}
	//}
	//callSrand();

	// decorative objects generation and placement
	//float decorMul = 3.f;
	//float sizeFactor = pow(lobbySettings.mapsize / 20.f, 1.5f);
	//int nrOfDecors = (int)(NR_OF_MINERALS_PER_PLAYER * decorMul * sizeFactor);
	//if (Network::getInstance()->getGameConnectionType() == GameConnectionType::Host) { // only host should spawn minerals
	//	std::vector<DecorationObject::InitParams> decorationsInitParams = DecorationPlacer::placeDecorObjects(*m_scene.m_mc.get(), nrOfDecors);
	//	for (auto& params : decorationsInitParams)
	//	{
	//		std::shared_ptr<GameObject> obj = m_scene.createNetworkGameObject(Scene::NetworkClass::NOT_Decoration);
	//		DecorationObject* decor = static_cast<DecorationObject*>(obj.get());
	//		decor->init(params);
	//	}
	//}
	//callSrand();

	/* borders */
	std::vector<float3> boxPositions = {
		float3(1,0,0),
		//float3(0,1,0),
		float3(0,0,1),
		float3(-1,0,0),
		float3(0,-1,0),
		float3(0,0,-1),
	};
	float boxWallWidth = 0.001f;
	std::vector<float3> boxScales = {
		float3(boxWallWidth,1,1),
		//float3(1,boxWallWidth,1),
		float3(1,1,boxWallWidth),
		float3(boxWallWidth,1,1),
		float3(1,boxWallWidth,1),
		float3(1,1,boxWallWidth),
	};
	float4x4 mcMatrix = m_scene.m_mc->getMatrix();
	for (size_t i = 0; i < boxPositions.size(); i++)
	{
		float3 pos = float3::Transform(float3(0.5f) + boxPositions[i] * 0.5f, mcMatrix);
		float3 scale = boxScales[i] * m_scene.m_mc->getScale();
		std::shared_ptr<ImpenetrableBox> box = std::make_shared<ImpenetrableBox>(pos, scale);
		m_scene.addGameObject(box);
	}

	// hotspots
	for (size_t i = 0; i < 20; i++)
	{
		MineralPlacer::placeHotspot(m_scene);
	}

	// generate terrain meshes
	if (m_scene.m_EnableTerrainCollision)
		m_scene.m_mc->runQueuedMarchingCubes(*Physics::get());
	else
		m_scene.m_mc->runQueuedMarchingCubes();

	// place decor
	//m_scene.m_mc->placeDecor();

	m_scene.m_mc->clearDiggHoles();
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
	const LobbySettings& lobbySettings = Network::getInstance()->getLobbyManager().getLobby().getLobbySettings();
	if (lobbySettings.seed != NULL)
		return lobbySettings.seed;
	else
		return rand();
}

void SceneManager::callSrand()
{
	uint32_t seed = getSeed() + m_srandTimesCalled++;
	srand(seed);
	// "warm up" the rand a bit so that the first calls are not always the same
	for (int i = 0; i < 10000; i++)
	{
		rand();
	}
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

void SceneManager::drawUI_textAboveHeads()
{
	Camera& camera = Graphics::getInstance()->getActiveCamera();
	// enemy player within radius
	const std::vector<std::shared_ptr<PlayerState>>& playerStates = *m_scene.getGameObjects<PlayerState>();
	for (auto& playerState : playerStates)
	{
		PlayerObject* playerObject = playerState->getPlayerObject();
		bool isLocalPlayer = (Network::getInstance()->getClientId() == playerObject->getClientId());
		if (playerObject && !isLocalPlayer) {
			float distance = (playerObject->getPosition() - camera.getPosition()).Length();
			float3 rayPoint = camera.getPosition();
			float3 rayDir = playerObject->getPosition() - rayPoint;
			rayDir.Normalize();
			float3 intersectionPoint, intersectionNormal;
			float rayLength = distance;
			bool occluded = m_scene.m_mc->raycast(rayPoint, rayDir, rayLength, intersectionPoint, intersectionNormal) && rayLength < distance;
			if (occluded)
				continue;

			if (distance < m_hoveringText_visibleRadius) // is within radius and not occluded
				drawTextAbovePlayer(*playerObject, playerState->getData().name);
			else
			{
				float planeMappedDistance = tan(acos(rayDir.Dot(camera.getForward()))) * distance; // distance to target on plane
				if (planeMappedDistance < m_hoveringText_lookAtVisibilityThreshold) // is looking at 
					drawTextAbovePlayer(*playerObject, playerState->getData().name);
			}
		}
	}
}

void SceneManager::drawTextAbovePlayer(PlayerObject& playerObject, std::wstring name)
{
	Camera& camera = Graphics::getInstance()->getActiveCamera();
	float3 position = playerObject.getPosition() + float3::Transform(m_hoveringText_offset, playerObject.getRotationMatrix()) * 1;
	float distance = (position - camera.getPosition()).Length();
	// transform to screen coord
	//float4x4 viewMat = Graphics::getInstance()->getActiveCamera().getViewMatrix();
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
		m_UI_hoveringPlayerName->setText(name);
		m_UI_hoveringPlayerName->render();
	}
}

void SceneManager::update(float dt)
{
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
	gameModeUpdate(io, dt);
	Profiler::stop();

	Profiler::start("Update physics");
	physics->update(dt);
	Profiler::stop();

	m_mineralPickupTimer.update();
	if (m_mineralPickupTimer.getTimePassed() > m_mineralPickupResetTime)
	{
		m_currentMineralPickup = 0;
	}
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

#if DEV_MODE
	static bool showSceneProperties = false;
	static bool showCheatSheetProperties = false;
	static bool showReverbSettings = false;
	static bool showTerrainFlow = false;
	static bool showBotMenu = false;
	static bool showGlobalBuffer = false;
	static bool showPowerupDebugger = false;
	static bool showCreateObject = false;

	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
	{
		if (ImGui::BeginMainMenuBar())
		{
			if (ImGui::BeginMenu("Scene"))
			{
				ImGui::Checkbox("Show Scene Properties", &showSceneProperties);
				ImGui::Checkbox("Show Cheat Sheet Properties", &showCheatSheetProperties);
				ImGui::Checkbox("Show Reverb Settings", &showReverbSettings);
				ImGui::Checkbox("Show Terrain flow settings", &showTerrainFlow);
				ImGui::Checkbox("Show Bot settings", &showBotMenu);
				ImGui::Checkbox("Show global cbuffer settings", &showGlobalBuffer);
				ImGui::Checkbox("Powerup Debugger", &showPowerupDebugger);
				ImGui::Checkbox("Create object", &showCreateObject);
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
	if (showCheatSheetProperties)
	{
		if (ImGui::Begin("Cheat sheet properties", &showCheatSheetProperties, ImGuiWindowFlags_AlwaysAutoResize))
			m_scene.imgui_cheatSheet();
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
	if (showGlobalBuffer)
	{
		if (ImGui::Begin("GlobalCBuffer", &showGlobalBuffer, ImGuiWindowFlags_AlwaysAutoResize))
		{
			m_globalCBuffer.displayImGuiSettings();

			m_scene.m_mc->displayImguiShaderSettings();

		}
	}
	if (showPowerupDebugger) {
		if (ImGui::Begin("Powerup debugger", &showPowerupDebugger, ImGuiWindowFlags_AlwaysAutoResize))
			m_scene.m_powerupDebugger.imGuiProperties();
		ImGui::End();
	}
	if (showCreateObject)
	{
		if (ImGui::Begin("Create object", &showCreateObject, ImGuiWindowFlags_AlwaysAutoResize))
		{
			if (ImGui::Button("Create drop bag"))
			{
				float3 forward = m_scene.getPlayer().getForward() * 2.f;
				float3 pos = m_scene.getPlayer().getPosition();

				std::shared_ptr<GameObject> obj = m_scene.createNetworkGameObject(Scene::NetworkClass::NOT_BagDrop, pos + forward);
				MineralDrop* drop = dynamic_cast<MineralDrop*>(obj.get());
				MineralDrop::InitParams params;
				params.minerals = 10;
				params.dropSource = m_scene.getPlayer().getClientId();
				drop->init(params);
			}
		}

	}
#endif

	m_globalCBuffer.update(dt);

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
	//Client* networkClient = Network::getInstance();
	m_mineralNetIDCount = 0;
	m_srandTimesCalled = 0;

	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	const I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();
	const bool isLobbyOwner = lobbyCom.isLobbyOwner();
	const std::vector<LobbyPlayerInfo> players = lobbyCom.getLobbyPlayers();
	const LobbySettings& lobbySettings = lobbyCom.getLobbySettings();
	const std::vector<LobbyTeamInfo> teamsInfo = lobbyCom.getLobbyTeams();
	const size_t nrOfPlayers = players.size();
	const float caveScale = lobbySettings.mapsize;

	// Setup scene
	float3 sceneSize = float3::One * caveScale;
	DirectX::BoundingBox sceneArea = DirectX::BoundingBox(sceneSize / 2.f, sceneSize / 2.f);
	m_scene.init(sceneArea);

	// Get spawn index
	auto playerIter = std::ranges::find(players, Network::getInstance()->getSteamId(), &LobbyPlayerInfo::m_steamId);
	int spawnIndex = (int)std::distance(players.begin(), playerIter);
	// Setup cave
	generateCave(caveScale, (int)nrOfPlayers, lobbySettings.seed, spawnIndex);

	// Setup host specific objects
	if (isLobbyOwner) {
		// Create worms
		size_t playerCount = players.size();
		size_t wormCount = lobbySettings.wormCount;
		createWorms(wormCount);

		// Create bots
		if (Network::getInstance()->getGameConnectionType() == GameConnectionType::Host) {
			const std::vector<std::shared_ptr<GameClientConnection>>& connections = Network::getInstance()->getGameServer()->getClients();
			size_t playerIndex = 0;
			for (auto connection : connections)
			{
				bool isBot = (connection->getConnection()->getConnectorType() == ConnectorType::Bot);
				if (isBot) {
					// find free lobby bot
					const LobbyPlayerInfo* lobbyPlayerRef = nullptr;
					size_t lobbySlotIndex = 0;
					for (size_t i = playerIndex; i < players.size(); i++)
					{
						const LobbyPlayerInfo& lobbyPlayer = players[i];
						if (lobbyPlayer.m_isBot) {
							lobbyPlayerRef = &lobbyPlayer;
							lobbySlotIndex = i;
							playerIndex = i + 1; // next loop will start at next player
							break;
						}
					}
					if (lobbyPlayerRef) {
						// create bot
						std::shared_ptr<BotPlayer> bot = std::make_shared<BotPlayer>(*lobbyPlayerRef, connection->getClientId());
						m_scene.addGameObject(bot);
						bot->setPosition(m_scene.m_mc->getPlayerSpawnPositions()[lobbySlotIndex % m_scene.m_mc->getPlayerSpawnPositions().size()]); // pick random spawn location
					}
					else {
						// should not occur
						ErrorLogger::logError("Failed creating bot for match!");
					}
				}
			}
		}

		// create match state
		std::shared_ptr<GameObject> obj = m_scene.createNetworkGameObject(Scene::NOT_MatchState);
		MatchState* state = static_cast<MatchState*>(obj.get());
		state->init(lobbySettings, teamsInfo);
	}
}

void SceneManager::createAdventure()
{
	//Client* networkClient = Network::getInstance();
	m_mineralNetIDCount = 0;
	m_srandTimesCalled = 0;

	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	const I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();
	const bool isLobbyOwner = lobbyCom.isLobbyOwner();
	const std::vector<LobbyPlayerInfo> players = lobbyCom.getLobbyPlayers();
	const LobbySettings& lobbySettings = lobbyCom.getLobbySettings();
	const std::vector<LobbyTeamInfo> teamsInfo = lobbyCom.getLobbyTeams();
	const size_t nrOfPlayers = players.size();

	const float caveScale = 20.f;

	// Setup scene
	float3 sceneSize = float3::One * caveScale;
	DirectX::BoundingBox sceneArea = DirectX::BoundingBox(sceneSize / 2.f, sceneSize / 2.f);
	m_scene.init(sceneArea);

	// Setup cave
	generateAdventureCave(caveScale, lobbySettings.seed);

	// Setup host specific objects
	if (isLobbyOwner) {
		//// Create worms
		//size_t playerCount = players.size();
		//size_t wormCount = lobbySettings.wormCount;
		//createWorms(wormCount);

		//// Create bots
		//if (Network::getInstance()->getGameConnectionType() == GameConnectionType::Host) {
		//	const std::vector<std::shared_ptr<GameClientConnection>>& connections = Network::getInstance()->getGameServer()->getClients();
		//	size_t playerIndex = 0;
		//	for (auto connection : connections)
		//	{
		//		bool isBot = (connection->getConnection()->getConnectorType() == ConnectorType::Bot);
		//		if (isBot) {
		//			// find free lobby bot
		//			const LobbyPlayerInfo* lobbyPlayerRef = nullptr;
		//			size_t lobbySlotIndex = 0;
		//			for (size_t i = playerIndex; i < players.size(); i++)
		//			{
		//				const LobbyPlayerInfo& lobbyPlayer = players[i];
		//				if (lobbyPlayer.m_isBot) {
		//					lobbyPlayerRef = &lobbyPlayer;
		//					lobbySlotIndex = i;
		//					playerIndex = i + 1; // next loop will start at next player
		//					break;
		//				}
		//			}
		//			if (lobbyPlayerRef) {
		//				// create bot
		//				std::shared_ptr<BotPlayer> bot = std::make_shared<BotPlayer>(*lobbyPlayerRef, connection->getClientId());
		//				m_scene.addGameObject(bot);
		//				bot->setPosition(m_scene.m_mc->getPlayerSpawnPositions()[lobbySlotIndex % m_scene.m_mc->getPlayerSpawnPositions().size()]); // pick random spawn location
		//			}
		//			else {
		//				// should not occur
		//				ErrorLogger::logError("Failed creating bot for match!");
		//			}
		//		}
		//	}
		//}

		//// create match state
		//std::shared_ptr<GameObject> obj = m_scene.createNetworkGameObject(Scene::NOT_MatchState);
		//MatchState* state = static_cast<MatchState*>(obj.get());
		//state->init(lobbySettings, teamsInfo);
	}
}

SceneManager::SceneManager()
{
	m_stationLocaliser.link(&m_scene);
	m_bombWarnings.link(&m_scene);
	m_enemyHealthBars.link(&m_scene);

	m_sound_terrainPickaxeHit.setSound("hitRock");

	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 50.0f);
	titleTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	m_UI_hoveringPlayerName = std::make_shared<Text>(UIPosition(float2(), float2(400.f, 50.f)), titleTextFormat, L"TEMP");
	attach<PlayerDeadEvent>();
	attach<PlayerDisconnectedEvent>();
	attach<Event_ClaimedPowerupShard>();
	attach<Event_TerrainDestruction>();
	attach<MoveDepositStation>();
	attach<HotspotSpawnedEvent>();
	attach<Event_PickedUpPowerup>();
	attach<TutorialBotEvent>();

	MeshRepository::waitForPreload();
	AnimationRepository::waitForPreload();
}

void SceneManager::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (PlayerDisconnectedEvent::getEventID() == id)
	{
		const PlayerDisconnectedEvent* v = static_cast<const PlayerDisconnectedEvent*>(e);
		cleanSceneFromClientObjects(v->clientId);
	}
	else if (Event_ClaimedPowerupShard::getEventID() == id) {
		const Event_ClaimedPowerupShard* v = static_cast<const Event_ClaimedPowerupShard*>(e);
		bool isLocalPlayer = (Network::getInstance()->getClientId() == v->clientId_claimer);
		if (isLocalPlayer) {
			// play sound
			m_sound_mineralPickup[m_currentMineralPickup].play();
			if (m_currentMineralPickup + 1 < m_sound_mineralPickup.size())
			{
				m_currentMineralPickup++;
			}
			m_mineralPickupTimer.reset();
		}
	}
	else if (Event_TerrainDestruction::getEventID() == id) {
		const Event_TerrainDestruction* data = static_cast<const Event_TerrainDestruction*>(e);
		m_scene.m_mc->damageSphere(data->position, data->radius, data->smoothingDataRange);
		if ((NetShared::TerrainDestructionCause)data->destructionCause == NetShared::TerrainDestructionCause::Pickaxe) {
			// Sound
			m_sound_terrainPickaxeHit.setPosition(data->position);
			m_sound_terrainPickaxeHit.play();
			// Particles
			std::shared_ptr<ParticleSystem> particleSystem = m_scene.createGameObject<ParticleSystem>();
			particleSystem->loadPreset("digging");
			particleSystem->markForDeletion();
			float3 sampledColor = m_scene.m_mc->sampleTerrainColor(data->position);
			float3 terrainHSV = rgb2hsv(sampledColor);
			if (particleSystem->getCacheCount() > 0) {
				std::vector<float3>& particleColors = particleSystem->getCache(0)->getDescription().colors;
				particleColors.clear();
				particleColors.push_back(hsv2rgb(terrainHSV * float3(1, 1, 1)));
				particleColors.push_back(hsv2rgb(terrainHSV * float3(1, 1, 1.2f)));
				particleColors.push_back(hsv2rgb(terrainHSV * float3(1, 1, 0.8f)));
				particleSystem->setPosition(data->position);
				particleSystem->burst();
			}
		}
	}
	else if (MoveDepositStation::getEventID() == id)
	{
		const MoveDepositStation* data = static_cast<const MoveDepositStation*>(e);
		m_stationLocaliser.showStation(data->stationId);
	}
	else if (HotspotSpawnedEvent::getEventID() == id)
	{
		const HotspotSpawnedEvent* data = static_cast<const HotspotSpawnedEvent*>(e);

		m_stationLocaliser.showHotspots();
	}
	else if (TutorialBotEvent::getEventID() == id)
	{
		createBots(1);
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

	auto lamdaMarkForDeletion = [](auto& obj) {obj->markForDeletion(); };
	std::ranges::for_each(*m_scene.getGameObjects<Mineral>(), lamdaMarkForDeletion);
	std::ranges::for_each(*m_scene.getGameObjects<MineralShard>(), lamdaMarkForDeletion);
	std::ranges::for_each(*m_scene.getGameObjects<DecorationObject>(), lamdaMarkForDeletion);

	int nrOfMinerals = 8 * NR_OF_MINERALS_PER_PLAYER;
	std::vector<MineralPlacer::MineralInitializer> mineralInitializers = MineralPlacer::placeMinerals(*m_scene.m_mc.get(), nrOfMinerals);
	std::vector<Mineral*> tempMinerals;
	tempMinerals.resize(mineralInitializers.size());
	for (int i = 0; i < mineralInitializers.size(); i++)
	{
		std::shared_ptr<GameObject> obj = m_scene.createNetworkGameObject(Scene::NOT_Mineral);
		tempMinerals[i] = static_cast<Mineral*>(obj.get());
		Mineral::InitParams params;
		params.position = mineralInitializers[i].transform.getPosition();
		params.rotation = mineralInitializers[i].transform.getRotation();
		params.scale = mineralInitializers[i].transform.getScale();
		params.mineralColor = mineralInitializers[i].mineralColor;
		params.lightColor = mineralInitializers[i].lightColor;
		params.setIndex = mineralInitializers[i].setIndex;
		params.damage = mineralInitializers[i].damage;
		tempMinerals[i]->init(params);
	}

	// decorative objects generation and placement
	float decorMul = 3.f;
	int nrOfDecors = (int)(NR_OF_MINERALS_PER_PLAYER * decorMul);
	std::vector<DecorationObject::InitParams> decorationsInitParams = DecorationPlacer::placeDecorObjects(*m_scene.m_mc.get(), nrOfDecors);
	for (auto& params : decorationsInitParams)
	{
		std::shared_ptr<GameObject> obj = m_scene.createNetworkGameObject(Scene::NetworkClass::NOT_Decoration);
		DecorationObject* decor = static_cast<DecorationObject*>(obj.get());
		decor->init(params);
	}

	m_scene.getPlayer().setGodMode(true);
	m_benchmark = true;
	m_benchmarkIndex = 0;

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
	const std::vector<LobbyTeamInfo> lobbyTeamInfo = Network::getInstance()->getLobbyManager().getLobby().getLobbyTeams();
	LobbyBasic tempLobby;
	/*
	* Note: This function is only used in offline mode.
	*/
	ClientID clientIdCounter = Network::getInstance()->getClientId() + 1; // use client ids after local player
	for (size_t i = 0; i < count; i++)
	{
		ClientID clientId = clientIdCounter++;
		std::wstring name = tempLobby.getRandomBotName();
		int teamIndex = 1 + ((int)i % ((int)lobbyTeamInfo.size() - 1));

		LobbyPlayerInfo botInfo;
		botInfo.m_name = name;
		botInfo.m_steamId = k_steamIDNil;
		botInfo.m_isBot = true;
		botInfo.m_readyState = true;
		botInfo.m_teamIndex = teamIndex;
		botInfo.m_playerColor = lobbyTeamInfo[botInfo.m_teamIndex].m_teamColor;

		std::shared_ptr<BotPlayer> bot = std::make_shared<BotPlayer>(botInfo, clientId);
		m_scene.addGameObject(bot);
		bot->setPosition(m_scene.m_mc->getPlayerSpawnPositions()[teamIndex % m_scene.m_mc->getPlayerSpawnPositions().size()]); // pick random spawn location
	}
}

void SceneManager::cleanSceneFromClientObjects(ClientID clientId)
{
	if (clientId == CLIENT_ID_NULL)
		return; // invalid id

	const std::vector<std::shared_ptr<GameObject>>& objects = *m_scene.getGameObjects();
	for (auto object : objects)
	{
		if (object->getOwner() == clientId) {
			object->markForDeletion();
		}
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

		float3 newDir = currentDir + (targetDir / targetDir.Length()) * 0.8f * dt;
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
			std::shared_ptr<Dynamite> dynamite = m_scene.createGameObject<Dynamite>();
			dynamite->init(CLIENT_ID_NULL, Dynamite::BombType::Bomb);
			dynamite->physicsActive(true);
			dynamite->ignite(1.5f);
			dynamite->setHeld(false);
			dynamite->setRotation(camera.getRotation());
			dynamite->setPosition(dynamitePos);
			dynamite->addForce(throwVec * 500.0f);
		}
	}
}
