#include "pch.h"
#include "SceneManager.h"
#include "Graphics.h"
#include "Profiler.h"
#include "Controls.h"

#include "Client.h"
#include "MineralPlacer.h"

void SceneManager::gameModeUpdate(IO* io, float dt)
{
	Physics* physics = Physics::get();

	if (io->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE)
	{
		Camera& camera = Graphics::getInstance()->getCamera(0);

		if (IO::keyPressed(DirectX::Keyboard::G))
			m_cameraMode = !m_cameraMode;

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
		if (Controls::controlPressed(Controls::THROW))
		{
			float3 dynamitePos = camera.getPosition() + camera.getForward() / 2.f;
			m_scene.m_heldDynamite = std::make_shared<Dynamite>();
			m_scene.m_heldDynamite->setPosition(dynamitePos);
			m_scene.m_heldDynamite->setColor(Client::getInstance()->GetMyColor());
			m_scene.m_heldDynamite->setOwner(Client::getInstance()->getId());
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
			// create dynamite
			std::shared_ptr<Dynamite> dynamite = m_scene.createGameObject<Dynamite>();

			// set dynamite stuff
			float3 forwardVec = camera.getForward();
			float3 dynamitePos = camera.getPosition() + forwardVec / 2.f;
			dynamite->setPosition(dynamitePos);
			dynamite->setColor(Client::getInstance()->GetMyColor());
			dynamite->setOwner(Client::getInstance()->getId());
			dynamite->activatePhysics();
			dynamite->addForce(forwardVec * 0.2f);
			dynamite->igniteFuse(3.0);

			// clear held dynamite
			m_scene.m_heldDynamite.reset();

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
			if (m_scene.m_enemyDummies.at(j).getId() == enemies->at(i).id)
			{
				enemyExists = true;

				m_scene.m_enemyDummies.at(j).setPosition(enemies->at(i).pos);
				m_scene.m_enemyDummies.at(j).setRotation(enemies->at(i).rot);
				m_scene.m_enemyDummies.at(j).setColor(enemies->at(i).color); //This feels stupid
				m_scene.m_enemyDummies.at(j).update(dt);
			}
		}

		if (!enemyExists && enemies->at(i).id != Client::getInstance()->getId())
		{
			EnemyPlayer newEnemy(enemies->at(i).id, enemies->at(i).pos, enemies->at(i).rot, enemies->at(i).dir, enemies->at(i).color);
			newEnemy.initActor();
			m_scene.m_enemyDummies.push_back(newEnemy);
		}
	}

	for (int i = 0; i < m_scene.m_enemyDummies.size(); i++)
	{
		bool exists = false;
		for (int j = 0; j < enemies->size(); j++)
		{
			if (m_scene.m_enemyDummies.at(i).getId() == enemies->at(j).id)
			{
				exists = true;
			}
		}

		if (!exists)
		{
			m_scene.m_enemyDummies.erase(m_scene.m_enemyDummies.begin() + i);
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
			std::shared_ptr<Dynamite> tempBomb = m_scene.createGameObject<Dynamite>();
			tempBomb->setPosition(bombs->at(bombs->size() - 1).positions);
			tempBomb->activatePhysics();
			tempBomb->setColor(bombs->at(bombs->size() - 1).color);
			tempBomb->setOwner(bombs->at(bombs->size() - 1).bombId);
			tempBomb->addForce(bombs->at(bombs->size() - 1).directions * 0.2f);
			tempBomb->igniteFuse(3.0f);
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

void SceneManager::update(double dt)
{
	IO* io = IO::get();
	Physics* physics = Physics::get();

	gameModeUpdate(io, (float)dt);

	m_scene.m_player.update(dt);
	Profiler::start("Update Enemies");
	updateEnemies(dt);
	Profiler::stop();
	Profiler::start("Update Bombs");
	updateBombs(dt);
	Profiler::stop();
	Profiler::start("Update Explosions");
	updateNetworkTerrainDamage();
	Profiler::stop();

	if (!m_synchedCaveCreated && Client::getInstance()->getSeed() != NULL)
	{
		int nrOfPlayers = 8;
		m_scene.m_mc.generateData_testCave(nrOfPlayers, Client::getInstance()->getSeed());
		if (m_scene.m_EnableTerrainCollision)
			m_scene.m_mc.runAllMarchingCubes(*physics);
		else
			m_scene.m_mc.runAllMarchingCubes();

		m_synchedCaveCreated = true;
	}
	if (IO::keyPressed(DirectX::Keyboard::T))
	{
		int nrOfPlayers = 8;
		m_scene.m_mc.generateData_testCave(nrOfPlayers);
		if (m_scene.m_EnableTerrainCollision)
			m_scene.m_mc.runAllMarchingCubes(*physics);
		else
			m_scene.m_mc.runAllMarchingCubes();
	}
	if (IO::keyPressed(DirectX::Keyboard::Y))
	{
		int nrOfPlayers = 8;
		unsigned int seed = 43110;
		m_scene.m_mc.generateData_testCave(nrOfPlayers, seed);
		if (m_scene.m_EnableTerrainCollision)
			m_scene.m_mc.runAllMarchingCubes(*physics);
		else
			m_scene.m_mc.runAllMarchingCubes();
	}
	// For testing/display purposes
	if (IO::keyPressed(DirectX::Keyboard::M))
	{
		m_scene.m_player.addMinerals(100);
	}


	Profiler::start("Update physics");
	physics->update(dt);
	physics->updatePvdInterface();
	Profiler::stop();

	if (!m_scene.m_player.isAlive()) {
		// How and where should a player spawn/respawn?
		m_scene.m_player.respawn(float3(0, 1, 0));
	}

	for (size_t i = 0; i < m_scene.m_banks.size(); i++)
	{
		// If player is within distance of a bank
		float bankDistance = DirectX::SimpleMath::Vector3::Distance(m_scene.m_player.getPosition(), m_scene.m_banks[i].getPosition());
		if (bankDistance <= m_scene.m_banks[i].getBankRadius())
		{
			// And player interacts with bank, store minerals
			if (Controls::controlPressed(Controls::ControlFunction::INTERACT) && m_scene.m_player.getMinerals() != 0)
			{
				m_scene.m_banks[i].storeMinerals(m_scene.m_player.getMinerals());
				m_scene.m_player.setMinerals(0);
			}
		}
	}

	//Swing pixaxe
	if (Controls::controlPressed(Controls::DIG))
	{
		m_scene.m_player.startPickaxeAnimation(true);
		Camera& camera = Graphics::getInstance()->getCamera(0);
		//ErrorLogger::log("Start sweeping");
		physx::PxSweepBuffer hitInfo = m_scene.m_player.hitscanSphere();

		ExplosionData pickaxeDestruction;
		pickaxeDestruction.pos = camera.getPosition() + camera.getForward() * 0.3f;
		pickaxeDestruction.pos += camera.getUp() * 0.15f;
		pickaxeDestruction.radius = 0.4f;
		m_scene.m_mc.destroySphere(pickaxeDestruction.pos, pickaxeDestruction.radius);
		Client::getInstance()->addExplosion(pickaxeDestruction);

		if (hitInfo.hasAnyHits())// If anything was hit
		{
			for (unsigned int i = 0; i < hitInfo.getNbAnyHits(); i++) //Go through all the hits
			{
				if (hitInfo.getAnyHit(i).actor->getName())
				{
					std::string stringId = hitInfo.getAnyHit(i).actor->getName();
					//ErrorLogger::log(stringId + " was hit");
				}
				else
				{
					//ErrorLogger::log("Something was hit");
				}


				//Get the player id, set in userData in actor, also cast to dynamic actor
				physx::PxRigidActor* actor = hitInfo.getAnyHit(i).actor;
				if (actor->getType() == physx::PxActorType::eRIGID_DYNAMIC)
				{
					physx::PxRigidDynamic* dynamicActor = (physx::PxRigidDynamic*)actor;

					//If actor has server Id. 
					if (dynamicActor->userData != nullptr)
					{
						int id = (int)(INT64)dynamicActor->userData;
						//ErrorLogger::log("Id: " + std::to_string(id));
						Client::getInstance()->dealDamageToPlayer(id, 15);

						for (int j = 0; j < m_scene.m_enemyDummies.size(); j++)
						{
							if (id == m_scene.m_enemyDummies.at(j).getId())
							{
								m_scene.m_enemyDummies.at(j).setHit(true);
							}
						}
					}
				}
			}
		}
	}

	// mineral placment
	int nrOfMinerals = 500;

	MineralPlacer::placeMineralsWithImgui(m_scene.m_mc, nrOfMinerals, m_scene.m_minerals);

	//Don't run marching cubes while trying to connect to the server.
	if( !(Client::getInstance()->getNetworkAcitve() && !Client::getInstance()->isConnected()) )
		m_scene.m_mc.runQueuedMarchingCubes(*physics);

	// Update all gameobjects in scene
	for (size_t i = 0; i < m_scene.m_gameObjects.size(); i++)
		m_scene.m_gameObjects[i]->update(dt);
	m_scene.cleanGameObjectList(); // remove all gameobject marked for deletion
}
	m_scene.m_mc.runQueuedMarchingCubes(m_scene.m_physics);


	{
		float hookDistance = (m_scene.m_hookDest - m_scene.m_hookStart).Length();
		float3 ropeStart = float3::Transform(float3(-0.2f, -0.2f, 0.2f), camera.getMatrix());

		switch (m_scene.m_hookState)
		{
		case Scene::HookState::Hook_Inactive: {
			if (IO::keyPressed(DirectX::Keyboard::Keys::E)) {
				m_scene.m_hookStart = ropeStart;
				m_scene.m_hookFactor = 0;
				m_scene.m_hookState = Scene::HookState::Hook_Throw;

				float rayDistance = m_scene.m_hookMaxDistance;
				float3 intersectionPoint, intersectionNormal;
				if (m_scene.m_mc.raycast(camera.getPosition(), camera.getForward(), rayDistance, intersectionPoint, intersectionNormal)) {
					m_scene.m_hookGrab = true;
					m_scene.m_hookDest = camera.getPosition() + camera.getForward() * (rayDistance - 0.2f);
				}
				else {
					m_scene.m_hookGrab = false;
					m_scene.m_hookDest = camera.getPosition() + camera.getForward() * m_scene.m_hookMaxDistance;
				}
				m_scene.m_hookForward = m_scene.m_hookDest - m_scene.m_hookStart;
				m_scene.m_hookForward.Normalize();
			}

			m_scene.m_hook.setPosition(ropeStart);
			m_scene.m_hook.lookTo(camera.getForward());
			m_scene.m_rope.setPoints(ropeStart, ropeStart);

			break;
		}
		case Scene::HookState::Hook_Throw: {
			if (IO::keyUp(DirectX::Keyboard::Keys::E)) {
				// abort
				m_scene.m_hookState = Scene::HookState::Hook_Retract;
			}
			else {
				float hookSpeed = 20;
				m_scene.m_hookFactor = Clamp<float>(m_scene.m_hookFactor + (hookSpeed / hookDistance) * dt, 0, 1);
				if (m_scene.m_hookFactor == 1) {
					if (m_scene.m_hookGrab)
						m_scene.m_hookState = Scene::HookState::Hook_Grabbed;
					else
						m_scene.m_hookState = Scene::HookState::Hook_Retract;
				}

				float3 hookEnd = Lerp<float3>(m_scene.m_hookStart, m_scene.m_hookDest, m_scene.m_hookFactor);
				m_scene.m_hook.setPosition(hookEnd);
				m_scene.m_hook.lookTo(m_scene.m_hookForward);
				m_scene.m_rope.setPoints(ropeStart, hookEnd);
			}
			break;
		}
		case Scene::HookState::Hook_Grabbed: {
			if (IO::keyUp(DirectX::Keyboard::Keys::E)) {
				// release
				m_scene.m_hookState = Scene::HookState::Hook_Retract;
			}
			else {
				// throw player
				/*float3 force = m_scene.m_hookDest - camera.getPosition();
				force.Normalize();
				force *= 30;
				m_scene.m_player.applyForce(force * dt);*/

				//float3 force = m_scene.m_hookDest - camera.getPosition();
				//force.Normalize();
				//force *= 4;
				//m_scene.m_player.setForce(force);

				float3 hookDesiredVelocity = m_scene.m_hookDest - camera.getPosition();
				float hookLength = hookDesiredVelocity.Length();
				hookDesiredVelocity.Normalize();
				hookDesiredVelocity *= m_scene.m_hookMaxVelocity;
				float3 playerVelocity = m_scene.m_player.getVelocity();
				float3 velDiff = hookDesiredVelocity - playerVelocity;
				//playerVelocity += velDiff * (1 - pow(0.5f, dt));
				float sd = 1.f;
				if (hookLength > m_scene.m_hookRopeMinLength + sd)
					m_scene.m_player.applyForce(velDiff * (1 - pow(0.0001f, dt)));
				else if (hookLength > m_scene.m_hookRopeMinLength)
					m_scene.m_player.applyForce(((hookLength - m_scene.m_hookRopeMinLength) / sd) * velDiff * (1 - pow(0.0001f, dt)));

				// movement
				float3 hookEnd = Lerp<float3>(m_scene.m_hookStart, m_scene.m_hookDest, m_scene.m_hookFactor);
				m_scene.m_hook.setPosition(hookEnd);
				m_scene.m_hook.lookTo(m_scene.m_hookForward);
				m_scene.m_rope.setPoints(ropeStart, hookEnd);
			}
			break;
		}
		case Scene::HookState::Hook_Retract: {
			float hookSpeed = -20;
			m_scene.m_hookFactor = Clamp<float>(m_scene.m_hookFactor + (hookSpeed / hookDistance) * dt, 0, 1);
			if (m_scene.m_hookFactor == 0) {
				m_scene.m_hookState = Scene::HookState::Hook_Inactive;
			}

			float3 hookEnd = Lerp<float3>(ropeStart, m_scene.m_hookDest, m_scene.m_hookFactor);
			m_scene.m_hook.setPosition(hookEnd);
			m_scene.m_hook.lookTo(m_scene.m_hookDest - ropeStart);
			m_scene.m_rope.setPoints(ropeStart, hookEnd);

			break;
		}
		}

		if (ImGui::Begin("Grabble Stuff")) {
			ImGui::Text("State: %i", m_scene.m_hookState);
			ImGui::Text("Factor: %i", m_scene.m_hookFactor);
		}
		ImGui::End();

	}
}

void SceneManager::draw()
{
	m_scene.m_physics.draw();

	m_scene.m_mc.draw();
	m_scene.m_obj.draw();
	m_scene.m_player.draw();
	for (size_t i = 0; i < m_scene.m_minerals.size(); i++)
	{
		m_scene.m_minerals[i].draw();
	}

	if (m_scene.m_heldDynamite != nullptr)
		m_scene.m_heldDynamite->draw();

	for (size_t i = 0; i < m_scene.m_banks.size(); i++)
	{
		m_scene.m_banks[i].draw();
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


	Graphics::getInstance()->debugDraw_model(
		"cube.fbx",
		float3(8.0f, -15.0f, 8.0f),
		float3(0.0f),
		float3(30.0f),
		float3(0.5f, 0.2f, 0.7f));

	// Draw all gameobjects in scene
	for (size_t i = 0; i < m_scene.m_gameObjects.size(); i++)
		m_scene.m_gameObjects[i]->draw();
}

void SceneManager::load(std::string sceneName)
{

}
