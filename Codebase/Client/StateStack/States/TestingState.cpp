#include "pch.h"
#include "TestingState.h"
#include "Graphics.h"
#include "IOHandler.h"
#include "Profiler.h"
#include "States.h"
#include "Client.h"

TestingState::TestingState() : StateItem("TestingState")
{
}

void TestingState::init()
{
	// All UI has to be constructed, this is an example for how they all get created.
	// They can all still be fully customized afterwards using their own functions.
	m_textFormat = std::unique_ptr<TextFormat>(new TextFormat(L"Gogono Cocoa Mochi", 30.0f));
	m_menuButton = std::unique_ptr<Button>(new Button(D2D1::RectF(100.0f, 550.0f, 300.0f, 600.0f), m_textFormat->GetFormat(), L"Menu", 10.0f));
	m_playButton = std::unique_ptr<Button>(new Button(D2D1::RectF(350.f, 550.0f, 550.f, 600.0f), m_textFormat->GetFormat(), L"Play", 10.0f));

	Graphics::getInstance()->getCamera(0).setPosition(float3(0, 0, -2.5f));
	m_cube.load("cube.fbx");
}

void TestingState::update(double dt)
{
	IO* io = IO::get();

	m_timeTotal += dt;

	Camera& camera = Graphics::getInstance()->getCamera(0);

	// update animation
	{
		m_light.setPosition(0.8f * float3((float)cos(m_timeTotal * 2), (float)sin(m_timeTotal * 2), (float)cos(m_timeTotal * 3)));
		m_light.setDiffuseColor(float3(1.f, 0.2f, 0.2f));
		m_light.setSpecularColor(float3(1.f, 0.2f, 0.2f));
		m_light.setRadius(10);

		m_light2.setPosition(float3(0, 0.75f, 5));
		m_light2.setDiffuseColor(float3(1.f));
		m_light2.setSpecularColor(float3(1, 1, 1));
		m_light2.setRadius(10);
		Graphics::getInstance()->quickDraw_model(
			"cube.fbx",
			float3(0, 0, 5),
			float3(1, 1, 1),
			float3(1.f),
			float3(1.f));
		Graphics::getInstance()->quickDraw_model(
			"sphere.fbx",
			m_light2.getPosition(),
			float3(0, 0, 0),
			float3(0.025f),
			m_light2.getDiffuseColor());

		//Enemies
		//-----------------------------------------------------------------------------------------------------
		//std::vector<float3> temp = Client::getInstance()->GetPositions();
		//std::vector<float3> positions;

		//positions.insert(positions.end(), temp.begin(), temp.end());

		updateEnemies(dt);
		updateMC();
		//-----------------------------------------------------------------------------------------------------

		m_cube.setPosition(float3(0, 0, 0));
		m_cube.setRotation(float3((float)cos(m_timeTotal), (float)sin(m_timeTotal), (float)cos(m_timeTotal)));
		m_cube.setScale(float3(0.6f));
		m_cube.setColor(float3(0.2f, 0.2f, 1));

		Graphics::getInstance()->quickDraw_model(
			"sphere.fbx",
			float3((float)cos(m_timeTotal), (float)sin(m_timeTotal), 0),
			float3(0, 0, 0),
			float3(0.3f),
			float3(0.2f, 1, 0.2f));

		Graphics::getInstance()->quickDraw_model(
			"sphere.fbx",
			m_light.getPosition(),
			float3(0, 0, 0),
			float3(0.1f),
			float3(1, 1, 1));

		double pi2 = DirectX::XM_2PI;
		for (size_t i = 0; i < 200; i++)
		{
			double f = (float)i / 200;
			f *= pi2;
			Graphics::getInstance()->quickDraw_model(
				"sphere.fbx",
				float3((float)cos(f), (float)sin(f), 0.05f * (float)cos(m_timeTotal + f * 10.)),
				float3(0.f),
				float3(0.03f),
				float3(1, (float)cos(f * pi2 - m_timeTotal), (float)sin((1. - f) * pi2 - m_timeTotal)));
		}

		if (Client::getInstance()->GetSeed() != NULL && !m_cheeseInitialised)
		{
			srand(Client::getInstance()->GetSeed());
			//Make cheese
			uint8_t cheeseSize = 250;
			m_mc.generateData_cheese(cheeseSize, cheeseSize, cheeseSize);
			m_mc.initCubes();
			m_mc.runAllMarchingCubes();
			m_mc.setScale(2);
			m_mc.move(float3(3.f, -1.0f, 0.0f));

			m_cheeseInitialised = true;
		}
	}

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

	// updat camera
	if (io->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE)
	{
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

	if (m_menuButton->checkMouseClick())
		push<MenuState>();

	if (m_playButton->checkMouseClick())
		push<PlayState>();
}

void TestingState::draw()
{
	m_light.draw();
	m_light2.draw();
	m_cube.draw();
	m_mc.draw();
}

void TestingState::drawUI()
{
	// All UI drawcalls have to happen inbetween BeginDraw() and EndDraw()
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();

	m_menuButton->render();
	m_playButton->render();

	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void TestingState::play()
{
	IO::get()->setMouseModeAbsolute();
}

void TestingState::pause()
{
}

void TestingState::restart()
{
}

void TestingState::updateEnemies(double dt)
{

	std::vector<Enemy>* enemies = Client::getInstance()->GetEnemies();

	for (int i = 0; i < enemies->size(); i++)
	{
		enemies->at(i).pos += enemies->at(i).dir * 60.f * (float)dt;

		Graphics::getInstance()->quickDraw_model(
			"sphere.fbx",
			enemies->at(i).pos,
			enemies->at(i).rot,
			float3(0.10f),
			enemies->at(i).color);
	}
}

void TestingState::updateMC()
{
	std::vector<float3>* explosionPos = Client::getInstance()->GetExplosionPositions();

	bool updated = false;
	int k = 0;
	while (explosionPos->size() > 0)
	{
		updated = true;
		m_mc.destroySphere(explosionPos->at(explosionPos->size() - 1), 20);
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
