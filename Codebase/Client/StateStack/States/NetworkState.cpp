#include "pch.h"
#include "Graphics.h"
#include "IOHandler.h"
#include "Profiler.h"
#include "States.h"
#include "Client.h"
#include "NetworkState.h"
#include "Graphics2D.h"

NetworkState::NetworkState() : StateItem("NetworkState")
{
}

NetworkState::~NetworkState()
{
	Physics::get()->setActiveScene(m_sceneId);
	Physics::get()->destroyScene(m_sceneId);
}

void NetworkState::init()
{
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	m_backButton = std::unique_ptr<Button>(new Button(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), textFormat, L"Back", 10.0f));

	Graphics::getInstance()->getCamera(0).setPosition(float3(0, 0, -2.5f));

	Physics* physics = Physics::get();
	m_sceneId = physics->createScene();
	physics->setActiveScene(m_sceneId);

	m_box = physics->getPhysicsBase()->createRigidStatic(physx::PxTransform(0.0f, 0.0f, 0.0f));
	m_box->attachShape(*physics->createPlane(float4(0.0f, 1.0f, 0.0f, 0.0f), float3(0.5f, 0.5f, 0.9f)));
	m_box->attachShape(*physics->createPlane(float4(1.0f, 0.0f, 0.0f, 5.0f), float3(0.5f, 0.5f, 0.9f)));
	m_box->attachShape(*physics->createPlane(float4(-1.0f, 0.0f, 0.0f, 5.0f), float3(0.5f, 0.5f, 0.9f)));
	m_box->attachShape(*physics->createPlane(float4(0.0f, 0.0f, 1.0f, 5.0f), float3(0.5f, 0.5f, 0.9f)));
	m_box->attachShape(*physics->createPlane(float4(0.0f, 0.0f, -1.0f, 5.0f), float3(0.5f, 0.5f, 0.9f)));
}

void NetworkState::update(double dt)
{
	IO* io = IO::get();

	m_timeTotal += dt;
	m_mcUpdated = false;

	Camera& camera = Graphics::getInstance()->getCamera(0);


	m_light.setPosition(float3(0.f, 3.0f, 0.f));
	m_light.setDiffuseColor(float3(0.5f, 0.5f, 0.5f));
	m_light.setSpecularColor(float3(1.f, 1.0f, 1.0f));
	m_light.setRadius(10);

	/*Graphics::getInstance()->debugDraw_model(
		"sphere.fbx",
		m_light.getPosition(),
		float3(0, 0, 0),
		float3(0.1f),
		float3(1, 1, 1));*/


	Graphics::getInstance()->debugDraw_model(
		"cube.fbx",
		float3(0, -5.0f, 0.0f),
		DirectX::SimpleMath::Quaternion(),
		float3(10.0f),
		float3(0.5f, 0.2f, 0.7f));

	Physics::get()->update(dt);
	Physics::get()->updatePvdInterface();
	for (unsigned int i = 0; i < m_dynamites.size(); i++)
		m_dynamites[i]->update(dt);

	// lock/unlock mouse
	if (IO::get()->keyPressed(DirectX::Keyboard::Escape))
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
		float3 rotation = VectorToEulerAngles(camera.getForward());
		rotation.y += (mouseMovement.x * m_cameraRotationSpeed);
		rotation.x += (mouseMovement.y * m_cameraRotationSpeed);
		rotation.x = Clamp(rotation.x, 0.999f * -DirectX::XM_PI / 2, 0.999f * DirectX::XM_PI / 2);
		camera.setYawPitchRoll(rotation.y, rotation.x, rotation.z);
	}

	if (Client::getInstance()->m_lobbySettings.seed != NULL && !m_cheeseInitialised)
	{
		srand(Client::getInstance()->m_lobbySettings.seed);
		//Make cheese
		uint8_t cheeseSize = 100;
		m_mc.init(cheeseSize, cheeseSize, cheeseSize, 40);
		m_mc.generateData_cheese();
		m_mc.runAllMarchingCubes();
		m_mc.setScale(float3(1.f) * 4);
		m_mc.move(float3(0.f, 0.f, 1.0f));

		m_cheeseInitialised = true;
	}

	updateEnemies(dt);
	updateBombs(dt);
	updateMC();

	if (m_backButton->checkMouseClick())
	{
		Client::getInstance()->m_networkActive = false;
		pop_one(false);
	}
	if (Client::getInstance()->m_gameState == ClientGameState::scoreboard)
	{
		pop_one(false);
		Client::getInstance()->resetReadySet();
	}
}

void NetworkState::draw()
{
	m_light.draw();
	for (size_t i = 0; i < m_explodingLights.size(); i++)
	{
		m_explodingLights.at(i).m_expLight.draw();
	}

	for (size_t i = 0; i < m_dynamites.size(); i++)
	{
		m_dynamites[i]->draw();
	}

	m_mc.draw();
}

void NetworkState::drawUI()
{
	Graphics2D::BeginDraw();

	m_backButton->render();

	Graphics2D::EndDraw();
}

void NetworkState::play()
{
	IO::get()->setMouseModeAbsolute();
	Client::getInstance()->m_networkActive = true;
	Physics::get()->setActiveScene(m_sceneId);
}

void NetworkState::pause()
{
	Client::getInstance()->m_networkActive = false;
}

void NetworkState::restart()
{
}

void NetworkState::updateEnemies(double dt)
{
	std::vector<Enemy>* enemies = &Client::getInstance()->m_enemies;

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
	Physics* physics = Physics::get();
	//std::vector<BombMovement>* bombs = Client::getInstance()->getBombPositions();
	int k = 0;

	/*while (bombs->size() > 0)
	{
		std::shared_ptr<Dynamite> tempBomb = std::make_shared<Dynamite>();
		float3 pos = bombs->at(bombs->size() - 1).positions;
		pos.y -= 0.1f; //More natural, only for demo so... !REMOVE ME!
		tempBomb->setPosition(pos);
		tempBomb->physicsActive(true);
		tempBomb->addForce(bombs->at(bombs->size() - 1).directions * 0.5f);
		tempBomb->setColor(bombs->at(bombs->size() - 1).color);
		tempBomb->setOwner(bombs->at(bombs->size() - 1).bombId);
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
	}*/


	Explosion explosion;
	auto it = m_dynamites.begin();
	while (it != m_dynamites.end())
	{
		(*it)->update(dt);
		if ((*it)->haveExploded(explosion))
		{
			explodingLight expLight;
			expLight.m_expLight.setDiffuseColor((*it)->getColor() * 2.0f);
			expLight.m_expLight.setSpecularColor(float3(1.f, 1.f, 1.f));
			expLight.m_expLight.setPosition(explosion.position);
			expLight.m_expLight.setRadius(5.f);
			m_explodingLights.push_back(expLight);

			if ((*it)->getOwner() == Client::getInstance()->getClientId())
			{
				m_mcUpdated = true;
				m_mc.damageSphere(explosion.position, 1.0f, 0.5f);

				//Send the explosion to the server
				NetShared::Explosion exp;
				exp.position = explosion.position;
				exp.radius = 1.0f;
				Client::getInstance()->addExplosion(exp);
			}

			it = m_dynamites.erase(it);

			float3 explosionDir;
			for (unsigned int i = 0; i < m_dynamites.size(); i++)
			{
				explosionDir = m_dynamites[i]->getPosition() - explosion.position;
				if (explosionDir.Length() <= explosion.blastRadius)
				{
					explosionDir.Normalize();
					m_dynamites[i]->addForce(explosionDir * explosion.blastForce);
				}
			}
		}
		else
			++it;
	}

	for (size_t i = 0; i < m_explodingLights.size(); i++)
	{
		m_explodingLights.at(i).m_expTimer -= dt;

		if (m_explodingLights.at(i).m_expTimer <= 0)
		{
			m_explodingLights.erase(m_explodingLights.begin() + i);
		}
	}
}

void NetworkState::updateMC()
{
	std::vector<NetShared::Explosion>* explosion = &Client::getInstance()->m_explosions;

	//bool updated = false;
	int k = 0;
	while (explosion->size() > 0)
	{
		m_mcUpdated = true;
		m_mc.destroySphere(explosion->at(explosion->size() - 1).position, explosion->at(explosion->size() - 1).radius);
		explosion->pop_back();

		k++;
		if (k > 50)
		{
			ErrorLogger::logWarning("Warning! Testing State -> updateMC(), Too many iterations from while loop! Clearing vector.");
			explosion->clear();
			break;
		}
	}
	if (m_mcUpdated)
	{
		m_mc.runQueuedMarchingCubes();
	}
}
