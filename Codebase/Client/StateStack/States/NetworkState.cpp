#include "pch.h"
#include "NetworkState.h"
#include "TestingState.h"
#include "Graphics.h"
#include "IOHandler.h"
#include "Profiler.h"
#include "States.h"
#include "Client.h"

NetworkState::NetworkState() : StateItem("NetworkState")
{
}

void NetworkState::init()
{
	m_textFormat = std::unique_ptr<TextFormat>(new TextFormat(L"Gogono Cocoa Mochi", 30.0f));
	m_backButton = std::unique_ptr<Button>(new Button(D2D1::RectF(100.0f, 550.0f, 300.0f, 600.0f), m_textFormat->GetFormat(), L"Back", 10.0f));

	Graphics::getInstance()->getCamera(0).setPosition(float3(0, 0, -2.5f));
}

void NetworkState::update(double dt)
{
	IO* io = IO::get();

	// lock/unlock mouse
	if (IO::get()->mousePressed(IO::MouseButton::MIDDLE))
	{
		if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE)
			IO::get()->setMouseModeAbsolute();
		else
			IO::get()->setMouseModeRelative();
	}
	if (IO::keyPressed(DirectX::Keyboard::Keys::Back))
		pop_one(false);

	// update camera movement
	if (io->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE)
	{
		Camera& camera = Graphics::getInstance()->getActiveCamera();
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
	}

	if (Client::getInstance()->GetSeed() != NULL && !m_cheeseInitialised)
	{
		srand(Client::getInstance()->GetSeed());
		//Make cheese
		uint8_t cheeseSize = 250;
		m_mc.init(250, 250, 250, 20);
		m_mc.generateData_cheese();
		//m_mc.initCubes();
		m_mc.runAllMarchingCubes();
		m_mc.setScale(2);
		m_mc.move(float3(3.f, -1.0f, 0.0f));

		m_cheeseInitialised = true;
	}

	//Update network client
	if (IO::get()->keyPressed(DirectX::Keyboard::O))
	{
		m_netWorking = !m_netWorking;
	}
	if (m_netWorking)
	{
		Client* client = Client::getInstance();
		//TODO FIX MULTITHREADING
		//ThreadPool::getInstance()->queue([&client] {
			client->run();
			//});
		client->imguiProperties();
	}

	updateEnemies(dt);
	updateMC();

	if (m_backButton->checkMouseClick())
		pop_one(false);
}

void NetworkState::draw()
{
	//temp - to be removed!
	for (int i = 0; i < 10; i++)
	{
		Light l1;
		l1.setPosition(float3(float(i * 2), -1.0f, 0.0f));
		l1.setDiffuseColor(float3(1.f, 0.2f, 0.2f));
		l1.setSpecularColor(float3(1.f, 0.2f, 0.2f));
		l1.setRadius(10);
		l1.draw();
	}

	m_mc.draw();
}

void NetworkState::drawUI()
{
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();

	m_backButton->render();

	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void NetworkState::play()
{
	IO::get()->setMouseModeAbsolute();
}

void NetworkState::pause()
{
}

void NetworkState::restart()
{
}

void NetworkState::updateEnemies(double dt)
{
	std::vector<Enemy>* enemies = Client::getInstance()->GetEnemies();

	for (int i = 0; i < enemies->size(); i++)
	{
		enemies->at(i).pos += enemies->at(i).dir * 60.f * (float)dt;

		Graphics::getInstance()->debugDraw_model(
			"sphere.fbx",
			enemies->at(i).pos,
			enemies->at(i).rot,
			float3(0.10f),
			enemies->at(i).color);
	}
}

void NetworkState::updateMC()
{
	std::vector<float3>* explosionPos = Client::getInstance()->GetExplosionPositions();

	bool updated = false;
	int k = 0;
	while (explosionPos->size() > 0)
	{
		updated = true;
		m_mc.destroySphere(explosionPos->at(explosionPos->size() - 1), 0.1f);
		explosionPos->pop_back();

		k++;
		if (k > 50)
		{
			ErrorLogger::logWarning("Warning! Testing State -> updateMC(), Too many iterations from while loop! Clearing vector.");
			explosionPos->clear();
			break;
		}
	}
	if (updated)
	{
		m_mc.runQueuedMarchingCubes();
	}
}
