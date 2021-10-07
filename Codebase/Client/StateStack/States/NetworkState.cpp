#include "pch.h"
#include "Graphics.h"
#include "IOHandler.h"
#include "Profiler.h"
#include "States.h"
#include "Client.h"
#include "NetworkState.h"

NetworkState::NetworkState() : StateItem("NetworkState")
{
}

void NetworkState::init()
{
	m_textFormat = std::unique_ptr<TextFormat>(new TextFormat(L"Gogono Cocoa Mochi", 30.0f));
	m_backButton = std::unique_ptr<Button>(new Button(D2D1::RectF(100.0f, 550.0f, 300.0f, 600.0f), m_textFormat->GetFormat(), L"Back", 10.0f));

	Graphics::getInstance()->getCamera(0).setPosition(float3(0, 0, -2.5f));

	m_heldDynamite = nullptr;

	m_physics.initiatePhysX();
	m_physics.addStaticActor();
	m_physics.addDynamicActor(float3(-1.0f, 20.0f, 0.0f));
	m_physics.addDynamicActor(float3(0.0f, 10.0f, 0.0f));
	m_physics.addDynamicActor(float3(0.01f, 20.0f, 0.0f));
	m_physics.addDynamicActor(float3(0.0f, 20.0f, 1.0f));
	m_physics.addDynamicActor(float3(1.0f, 20.0f, 0.0f));
	m_physics.addDynamicActor(float3(0.0f, 20.0f, -1.0f));
	/*m_groundMarker.load("sphere.fbx");
	m_groundMarker.setScale(0.01f);
	m_groundMarker.setPosition(float3(0, 1, 0));*/
}

void NetworkState::update(double dt)
{
	IO* io = IO::get();

	m_timeTotal += dt;
	m_mcUpdated = false;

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

		Graphics::getInstance()->debugDraw_model(
			"cube.fbx",
			float3(0, 0, 5),
			float3(1, 1, 1),
			float3(1.f),
			float3(1.f));
		Graphics::getInstance()->debugDraw_model(
			"sphere.fbx",
			m_light2.getPosition(),
			float3(0, 0, 0),
			float3(0.025f),
			m_light2.getDiffuseColor());
		Graphics::getInstance()->debugDraw_model(
			"sphere.fbx",
			float3((float)cos(m_timeTotal), (float)sin(m_timeTotal), 0),
			float3(0, 0, 0),
			float3(0.3f),
			float3(0.2f, 1, 0.2f));

		Graphics::getInstance()->debugDraw_model(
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
			Graphics::getInstance()->debugDraw_model(
				"sphere.fbx",
				float3((float)cos(f), (float)sin(f), 0.05f * (float)cos(m_timeTotal + f * 10.)),
				float3(0.f),
				float3(0.03f),
				float3(1, (float)cos(f * pi2 - m_timeTotal), (float)sin((1. - f) * pi2 - m_timeTotal)));
		}
	}

	//// Create dynamite
	//if (IO::mousePressed(IO::MouseButton::RIGHT))
	//{
	//	float3 dynamitePos = camera.getPosition() + camera.getForward() / 2.f;
	//	m_heldDynamite = std::make_shared<Dynamite>();
	//	m_heldDynamite->setPosition(dynamitePos);
	//	//m_scene.m_testDynamite.setPosition(dynamitePos);
	//}
	//// Cook dynamite
	//else if (m_heldDynamite != nullptr && IO::mouseDown(IO::MouseButton::RIGHT))
	//{
	//	float3 dynamitePos = camera.getPosition() + camera.getForward() / 2.f;
	//	m_heldDynamite->setPosition(dynamitePos);
	//}
	//// Throw dynamite
	//if (IO::mouseReleased(IO::MouseButton::RIGHT))
	//{
	//	/*float3 forwardVec = camera.getForward();
	//	float3 dynamitePos = camera.getPosition() + forwardVec / 2.f;
	//	m_heldDynamite->setPosition(dynamitePos);
	//	m_heldDynamite->activatePhysics(m_physics.getScene(), m_physics.getPhysics());
	//	m_heldDynamite->throwAway(forwardVec * 100.0f);
	//	m_dynamites.push_back(m_heldDynamite);*/


	//	m_heldDynamite = nullptr;
	//}

	m_physics.update(dt);
	for (unsigned int i = 0; i < m_dynamites.size(); i++)
		m_dynamites[i]->update(dt);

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

	if (Client::getInstance()->getSeed() != NULL && !m_cheeseInitialised)
	{
		srand(Client::getInstance()->getSeed());
		//Make cheese
		uint8_t cheeseSize = 100;
		m_mc.init(cheeseSize, cheeseSize, cheeseSize, 40);
		m_mc.generateData_cheese();
		//m_mc.initCubes();
		m_mc.runAllMarchingCubes();
		m_mc.setScale(2);
		m_mc.move(float3(3.f, -1.0f, 0.0f));

		m_cheeseInitialised = true;
	}

	updateEnemies(dt);
	updateBombs(dt);
	updateMC();

	

	if (m_backButton->checkMouseClick())
	{
		Client::getInstance()->setNetworkActive(false);
		pop_one(false);
	}
}

void NetworkState::draw()
{
	m_physics.draw();

	m_light.draw();
	m_light2.draw();

	if (m_heldDynamite != nullptr)
		m_heldDynamite->draw();
	for (size_t i = 0; i < m_dynamites.size(); i++)
	{
		m_dynamites[i]->draw();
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
	Client::getInstance()->setNetworkActive(true);
}

void NetworkState::pause()
{
	Client::getInstance()->setNetworkActive(false);
}

void NetworkState::restart()
{
}

void NetworkState::updateEnemies(double dt)
{
	std::vector<Enemy>* enemies = Client::getInstance()->getEnemies();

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

void NetworkState::updateBombs(double dt)
{
	std::vector<BombMovement>* bombs = Client::getInstance()->getBombPositions();
	int k = 0;

	while (bombs->size() > 0)
	{
		std::shared_ptr<Dynamite> tempBomb = std::make_shared<Dynamite>();;
		tempBomb->setPosition(bombs->at(bombs->size() - 1).positions);
		tempBomb->activatePhysics(m_physics.getScene(), m_physics.getPhysics());
		tempBomb->addForce(bombs->at(bombs->size() - 1).directions * 0.5f);
		tempBomb->setColor(bombs->at(bombs->size() - 1).color);
		tempBomb->igniteFuse(30);

		m_dynamites.push_back(tempBomb);

		bombs->pop_back();

		k++;
		if (k > 50)
		{
			ErrorLogger::logWarning("Warning! Testing State -> updateBombs(), Too many iterations from while loop! Clearing vector.");
			bombs->clear();
			break;
		}
	}

	Explosion explosion;
	auto it = m_dynamites.begin();
	while (it != m_dynamites.end())
	{
		(*it)->update(dt);
		if ((*it)->haveExploded(explosion))
		{
			m_mcUpdated = true;
			m_mc.damageSphere(explosion.position, 0.3f, 180);
			it = m_dynamites.erase(it);

			float3 explosionDir;
			for (unsigned int i = 0; i < m_dynamites.size(); i++)
			{
				explosionDir = m_dynamites[i]->getPosition() - explosion.position;
				if (explosionDir.Length() <= explosion.blastRadius) {
					explosionDir.Normalize();
					m_dynamites[i]->addForce(explosionDir * explosion.blastForce);
				}
			}
		}
		else
			++it;
	}
}

void NetworkState::updateMC()
{
	std::vector<float3>* explosionPos = Client::getInstance()->getExplosionPositions();

	//bool updated = false;
	int k = 0;
	while (explosionPos->size() > 0)
	{
		m_mcUpdated = true;
		m_mc.destroySphere(explosionPos->at(explosionPos->size() - 1), 0.12f);
		explosionPos->pop_back();

		k++;
		if (k > 50)
		{
			ErrorLogger::logWarning("Warning! Testing State -> updateMC(), Too many iterations from while loop! Clearing vector.");
			explosionPos->clear();
			break;
		}
	}
	if (m_mcUpdated)
	{
		m_mc.runQueuedMarchingCubes();
	}
}
