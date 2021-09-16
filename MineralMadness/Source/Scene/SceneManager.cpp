#include "pch.h"
#include "SceneManager.h"
#include "Graphics.h"
#include "IOHandler.h"

void SceneManager::update(double dt)
{
	IO* io = IO::get();

	if (io->getMouseMode() == Mouse::Mode::MODE_RELATIVE) {
		Camera& camera = Graphics::getInstance()->getCamera(0);
		// Movement
		float3 movement = float3(
			io->keyDown(Keyboard::D) - io->keyDown(Keyboard::A),
			io->keyDown(Keyboard::Space) - io->keyDown(Keyboard::LeftShift),
			io->keyDown(Keyboard::W) - io->keyDown(Keyboard::S));
		float movementSpeed = 0.1f;
		camera.move(camera.getRight() * movement.x * movementSpeed * dt);
		camera.move(camera.getUp() * movement.y * movementSpeed * dt);
		camera.move(camera.getForward() * movement.z * movementSpeed * dt);
		// Rotation (delta time should not be applied here)
		XMINT2 mouseMovement = io->mouseMovement();
		float rotationSpeed = 0.0025f;
		float3 rotation = camera.getRotation();
		rotation.y += (mouseMovement.x * rotationSpeed);
		rotation.x += (mouseMovement.y * rotationSpeed);
		rotation.x = Clamp(rotation.x, 0.999f * -XM_PI / 2, 0.999f * XM_PI / 2);
		camera.setRotation(rotation);
	}
}

void SceneManager::draw()
{
	m_scene.m_mc.draw();
}

void SceneManager::load(std::string sceneName)
{
}
