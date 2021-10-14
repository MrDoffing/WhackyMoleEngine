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

	Explosion explosion;
	auto it = m_scene.m_dynamites.begin();
	while (it != m_scene.m_dynamites.end())
	{
		(*it)->update(dt);
		if ((*it)->haveExploded(explosion))
		{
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


	Camera& camera = Graphics::getInstance()->getActiveCamera();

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
	m_scene.m_rope.draw();
	m_scene.m_hook.draw();

	m_scene.m_physics.draw();

	m_scene.m_mc.draw();
	m_scene.m_obj.draw();
	//m_scene.m_player.draw();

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

	m_scene.m_slicer.m_object.draw();
}

void SceneManager::load(std::string sceneName)
{
}
