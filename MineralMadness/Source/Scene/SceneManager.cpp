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
		float walkSpeed = 0.1f;
		camera.move(movement * walkSpeed * dt);
		// Rotation (delta time should not be applied here)
		XMINT2 mouseMovement = io->mouseMovement();
		float rotateSpeed = 0.0025f;
		float3 rotation = camera.getRotation();
		rotation.y += (mouseMovement.x * rotateSpeed);
		rotation.z += (mouseMovement.y * rotateSpeed);
		rotation.z = Clamp(rotation.z, 0.99f * -XM_PI / 2, 0.99f * XM_PI / 2);
		camera.setRotation(rotation);
	}


	//	// Rotation
	//	XMINT2 mm = IO::mouseMovement();
	//float rotZDir = float(IO::keyDown(Keyboard::Q) - IO::keyDown(Keyboard::E));
	//float rotationSpeed = 2 * XM_PI * 0.00025f;
	//float rotationZSpeed = 1.f;
	//rotate(getUp(), float((double)mm.x * (double)rotationSpeed));
	//rotate(getRight(), float((double)mm.y * (double)rotationSpeed));
	//rotate(getForward(), float((double)rotZDir * (double)rotationZSpeed * dt));
	//// Position
	//float3 direction = float3(
	//	float(IO::keyDown(Keyboard::D) - IO::keyDown(Keyboard::A)),
	//	float(IO::keyDown(Keyboard::Space) - IO::keyDown(Keyboard::LeftShift)),
	//	float(IO::keyDown(Keyboard::W) - IO::keyDown(Keyboard::S))
	//);
	//direction.Normalize();
	//float movementSpeed = 5.f;
	//float3 movement = getForward() * direction.z + getUp() * direction.y + getRight() * direction.x;
	//movement *= float((double)movementSpeed * dt);
	//move(movement);
}

void SceneManager::draw()
{
}

void SceneManager::load(std::string sceneName)
{
}
