#include "pch.h"
#include "SceneManager.h"
#include "Graphics.h"
#include "IOHandler.h"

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
		camera.move(camera.getRight() * movement.x * m_cameraMovementSpeed * float(dt));
		camera.move(camera.getUp() * movement.y * m_cameraMovementSpeed * float(dt));
		camera.move(camera.getForward() * movement.z * m_cameraMovementSpeed * float(dt));

		//Player movment - Player model moves after camera atm
		float3 camPos = camera.getPosition();
		m_scene.m_player.setPosition(float3(camera.getForward()+ camPos + float3(0.0f, -0.5f, 0.1f)));
	

		// Rotation (delta time should not be applied here)
		DirectX::XMINT2 mouseMovement = io->getMouseMovement();
		float3 rotation = camera.getRotation();
		rotation.y += (mouseMovement.x * m_cameraRotationSpeed);
		rotation.x += (mouseMovement.y * m_cameraRotationSpeed);
		rotation.x = Clamp(rotation.x, 0.999f * -DirectX::XM_PI / 2, 0.999f * DirectX::XM_PI / 2);
		camera.setRotation(rotation);
		//Rotate player with the camera
		m_scene.m_player.setRotation(rotation);


		// Death laser
		if (IO::mouseDown(IO::MouseButton::RIGHT))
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
		}
		// Heat ray
		if (IO::mouseDown(IO::MouseButton::LEFT))
		{
			float3 laserDir = camera.getForward();
			laserDir.Normalize();
			float3 laserPos = camera.getPosition();
			float radius = 0.4f;
			double b = 0.99;
			
			//const float meltCoolDown = 5.f;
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

	if (IO::keyPressed(DirectX::Keyboard::R))
	{
		m_scene.m_mc.generateData_testCave();
		m_scene.m_mc.runAllMarchingCubes();
	}
	if (IO::keyPressed(DirectX::Keyboard::T))
	{
		unsigned int seed = 43110;
		m_scene.m_mc.generateData_testCave(seed);
		m_scene.m_mc.runAllMarchingCubes();
	}

	m_scene.m_slicer.update(dt);
	if (0 < m_scene.m_slicer.m_interValue && m_scene.m_slicer.m_interValue < 1)
		m_scene.m_slicer.slice(m_scene.m_mc);

	m_scene.m_mc.runQueuedMarchingCubes();	// faster but crashes or freezes ;(
	//m_scene.m_mc.runQueuedMarchingCubesSingleThread();
}

void SceneManager::draw()
{
	m_scene.m_mc.draw();
	m_scene.m_obj.draw();
	m_scene.m_player.draw();

	for (size_t i = 0; i < m_scene.m_lights.size(); i++)
	{
		m_scene.m_lights[i].draw();
	}

	m_scene.m_slicer.m_object.draw();
}

void SceneManager::load(std::string sceneName)
{
}
