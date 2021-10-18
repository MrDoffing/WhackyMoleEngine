#include "pch.h"
#include "SceneManager.h"
#include "Graphics.h"
#include "IOHandler.h"
#include "Client.h"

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
			// create dynamite
			std::shared_ptr<Dynamite> dynamite = m_scene.createGameObject<Dynamite>();

			// set dynamite stuff
			float3 forwardVec = camera.getForward();
			float3 dynamitePos = camera.getPosition() + forwardVec / 2.f;
			dynamite->setPosition(dynamitePos);
			dynamite->activatePhysics(m_scene.m_physics.getScene(), m_scene.m_physics.getPhysics());
			dynamite->addForce(forwardVec * 0.2f);
			dynamite->igniteFuse(3.0);

			// clear held dynamite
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

	if (IO::keyPressed(DirectX::Keyboard::K))
		m_scene.m_slicer.m_interValue = 0;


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

	m_scene.m_mc.runQueuedMarchingCubes(m_scene.m_physics);

	// Updates all gameobjects in scene
	for (size_t i = 0; i < m_scene.m_gameObjects.size(); i++)
		m_scene.m_gameObjects[i]->update(dt);
	m_scene.cleanGameObjectList(); // removes gameobjects marked for deletion
}

void SceneManager::draw()
{
	m_scene.m_physics.draw();

	m_scene.m_mc.draw();
	m_scene.m_obj.draw();
	//m_scene.m_player.draw();

	if (m_scene.m_heldDynamite != nullptr)
		m_scene.m_heldDynamite->draw();

	for (size_t i = 0; i < m_scene.m_lights.size(); i++)
	{
		m_scene.m_lights[i].draw();
	}

	m_scene.m_slicer.m_object.draw();

	// Draw all gameobjects in scene
	for (size_t i = 0; i < m_scene.m_gameObjects.size(); i++)
		m_scene.m_gameObjects[i]->draw();
}

void SceneManager::load(std::string sceneName)
{
}
