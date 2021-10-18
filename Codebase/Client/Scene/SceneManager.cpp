#include "pch.h"
#include "SceneManager.h"
#include "Graphics.h"
#include "IOHandler.h"
#include "Client.h"
#include "MineralPlacer.h"

void SceneManager::update(double dt)
{
	IO* io = IO::get();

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

		//Client::getInstance()->dealDamageToPlayer(1, 15);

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
		if (IO::mousePressed(IO::MouseButton::RIGHT))
		{
			float3 dynamitePos = camera.getPosition() + camera.getForward() / 2.f;
			m_scene.m_heldDynamite = std::make_shared<Dynamite>();
			m_scene.m_heldDynamite->setPosition(dynamitePos);
			//m_scene.m_testDynamite.setPosition(dynamitePos);
		}
		// Cook dynamite
		else if (m_scene.m_heldDynamite != nullptr && IO::mouseDown(IO::MouseButton::RIGHT))
		{
			float3 dynamitePos = camera.getPosition() + camera.getForward() / 2.f;
			m_scene.m_heldDynamite->setPosition(dynamitePos);
		}
		// Throw dynamite
		if (IO::mouseReleased(IO::MouseButton::RIGHT))
		{
			float3 forwardVec = camera.getForward();
			float3 dynamitePos = camera.getPosition() + forwardVec / 2.f;
			m_scene.m_heldDynamite->setPosition(dynamitePos);
			m_scene.m_heldDynamite->activatePhysics(m_scene.m_physics.getScene(), m_scene.m_physics.getPhysics());
			m_scene.m_heldDynamite->addForce(forwardVec * 0.2f);
			m_scene.m_heldDynamite->igniteFuse(3.0);
			m_scene.m_dynamites.push_back(m_scene.m_heldDynamite);


			m_scene.m_heldDynamite = nullptr;
		}
		// Cancel throw
		//else if (IO::mousePressed(IO::MouseButton::LEFT)) 
		//{
		//	m_scene.m_heldDynamite = nullptr;
		//}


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
		if (IO::mouseDown(IO::MouseButton::LEFT))
		{
			float3 laserDir = camera.getForward();
			laserDir.Normalize();
			float3 laserPos = camera.getPosition();
			float radius = 0.4f;
			double b = 0.99;

			const float meltCoolDown = 0.005f;
			static float meltCoolDownTimer = 0;
			meltCoolDownTimer -= (float)dt;
			if (meltCoolDownTimer < 0)
			{
				meltCoolDownTimer += meltCoolDown;
				for (double i = 0; i < 15; i++)
				{
					m_scene.m_mc.damageSphere(laserPos, radius, (char)2);
					//m_scene.m_mc.damageSphere(laserPos, radius, (char)(dt * (30.0 + 80.0 / ((i - b) * (i - b)))));
					laserPos += laserDir * 0.05f;
				}
			}
		}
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


	Profiler::start("Update physics");
	m_scene.m_physics.update(dt);
	Profiler::stop();

	if (!m_scene.m_player.isAlive()) {
		// How and where should a player spawn/respawn?
		m_scene.m_player.respawn(float3(0, 1, 0));
	}

	Explosion explosion;
	auto it = m_scene.m_dynamites.begin();
	while (it != m_scene.m_dynamites.end())
	{
		(*it)->update(dt);
		if ((*it)->haveExploded(explosion))
		{
			// If player is within explosition raditus
			float bombDistance = DirectX::SimpleMath::Vector3::Distance(m_scene.m_player.getPosition(), explosion.position);
			if (bombDistance <= explosion.blastRadius)
			{
				// Player takes damage based on how close they where to the bomb
				float damage = explosion.blastRadius - bombDistance;
				m_scene.m_player.takeDamage(damage * 50.0f);
			}

			m_scene.m_mc.damageSphere(explosion.position, explosion.blastRadius, 180);
			it = m_scene.m_dynamites.erase(it);

			float3 explosionDir;
			for (unsigned int i = 0; i < m_scene.m_dynamites.size(); i++)
			{
				explosionDir = m_scene.m_dynamites[i]->getPosition() - explosion.position;
				if (explosionDir.Length() <= explosion.blastRadius) {
					explosionDir.Normalize();
					m_scene.m_dynamites[i]->addForce(explosionDir * explosion.blastForce);
				}
			}
		}
		else
			++it;
	}

	m_scene.m_mc.runQueuedMarchingCubes(m_scene.m_physics);

	// mineral placment
	int nrOfMinerals = 500;
	const bool useImguiForPlacement = true;

	static bool firstTime = true;
	if (firstTime && !useImguiForPlacement)
	{
		firstTime = false;
		// Should be in Scene init but is here now for easy comparison
		MineralPlacer::placeMinerals(m_scene.m_mc, nrOfMinerals, m_scene.m_minerals);
	}
	else if (useImguiForPlacement)
	{
		MineralPlacer::placeMineralsWithImgui(m_scene.m_mc, nrOfMinerals, m_scene.m_minerals);
	}
}

void SceneManager::draw()
{
	m_scene.m_physics.draw();

	m_scene.m_mc.draw();
	m_scene.m_obj.draw();
	//m_scene.m_player.draw();
	for (size_t i = 0; i < m_scene.m_minerals.size(); i++)
	{
		m_scene.m_minerals[i].draw();
	}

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

}

void SceneManager::load(std::string sceneName)
{
}
