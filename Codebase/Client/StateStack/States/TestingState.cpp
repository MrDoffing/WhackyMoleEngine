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

	// init octree
	m_octree.initilize(DirectX::BoundingBox(float3(4.f), float3(2.5f)), 3, 3); // 4, 0
	for (size_t i = 0; i < 1000; i++)
	{
		DrawableMesh model;
		model.load("cube.fbx");
		float r1 = RandomFloat() * DirectX::XM_2PI, r2 = RandomFloat() * DirectX::XM_2PI;
		model.setPosition(float3(4.f) + float3(cos(r1) * cos(r2), sin(r1) * sin(r2), sin(r1) * cos(r2)) * 2.5);
		model.setScale(0.2f);
		m_octree.add(model.getBoundingBox(), model, true);
	}
}

void TestingState::update(double dt)
{
	IO* io = IO::get();

	m_timeTotal += dt;

	{
		float3 bouncyRingPos(-5, 0, 5);
		float3 colors[5] = { float3(1,0,0),float3(0,1,0), float3(0,0,1), float3(1,1,0), float3(0,1,1) };

		float istep = DirectX::XM_2PI * 1.f / 200;
		float f = 0;
		float radius = 1;
		float innerRadius = 0.1f;
		for (size_t i = 0; i < 200; i++)
		{

			float3 angle1 = float3::Transform(float3(0, 0, 1), float4x4::CreateRotationY(f));
			float3 angle2 = float3::Transform(float3(0, 0, 1), float4x4::CreateRotationY(f + istep));
			for (size_t j = 0; j < 5; j++)
			{
				float bounceTime = (float)fmod(m_timeTotal * 2, 5);
				float rest = Clamp<float>((bounceTime - j), 0.f, 1.f);
				float bounce = cos(rest * DirectX::XM_2PI);
				bounce = Map(bounce, -1, 1, 1, 1.5f);

				float innerF = j * DirectX::XM_2PI / 5;
				float3 point1 = float3::Transform(float3(0, 1, 0), float4x4::CreateRotationZ(f * 10 + innerF + (float)m_timeTotal));
				point1 = float3::Transform(point1, float4x4::CreateRotationY(-f)) * innerRadius * bounce;

				float3 point2 = float3::Transform(float3(0, 1, 0), float4x4::CreateRotationZ((f + istep) * 10 + innerF + (float)m_timeTotal));
				point2 = float3::Transform(point2, float4x4::CreateRotationY(-(f + istep))) * innerRadius * bounce;


				Graphics::getInstance()->debugDraw_line(
					bouncyRingPos + point1 + float3(cos(f), 0, sin(f)) * radius,
					bouncyRingPos + point2 + float3(cos(f + istep), 0, sin(f + istep)) * radius,
					colors[j]);
			}

			f += istep;
		}
	}

	// some portal thing
	{
		float3 lineBasePos(-3.f, 1.1f, 3.f);
		float radius = 1.f;
		for (size_t i = 0; i < 1000; i++)
		{
			float r = RandomFloat() * DirectX::XM_2PI;
			float r2 = r + RandomFloat(-1.f, 1.f) * DirectX::XM_PI;
			Graphics::getInstance()->debugDraw_line(
				lineBasePos + float3(cos(r), sin(r), 0) * radius,
				lineBasePos + float3(cos(r2), sin(r2), 0) * radius,
				float3(RandomFloat(), RandomFloat(), RandomFloat()));
		}
	}

	// update animation
	float3 natnatArtPos(0, 0, 10);
	{
		m_light.setPosition(natnatArtPos + 0.8f * float3((float)cos(m_timeTotal * 2), (float)sin(m_timeTotal * 2), (float)cos(m_timeTotal * 3)));
		m_light.setDiffuseColor(float3(1.f, 0.2f, 0.2f));
		m_light.setSpecularColor(float3(1.f, 0.2f, 0.2f));
		m_light.setRadius(10);

		Graphics::getInstance()->debugDraw_model(
			"cube.fbx",
			natnatArtPos,
			float3((float)cos(m_timeTotal), (float)sin(m_timeTotal), (float)cos(m_timeTotal)),
			float3(0.6f),
			float3(0.2f, 0.2f, 1));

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
			natnatArtPos + float3((float)cos(m_timeTotal), (float)sin(m_timeTotal), 0),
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
				natnatArtPos + float3((float)cos(f), (float)sin(f), 0.05f * (float)cos(m_timeTotal + f * 10.)),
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

	// Network Players
	std::vector<float3> temp = Client::getInstance()->GetPositions();
	std::vector<float3> positions;
	positions.insert(positions.end(), temp.begin(), temp.end());
	for (int i = 0; i < positions.size(); i++)
	{
		Graphics::getInstance()->debugDraw_model(
			"sphere.fbx",
			positions.at(i),
			float3(0, 0, 0),
			float3(1.f),
			float3(1, 0, 0));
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

	// update active camera
	if (io->keyPressed(DirectX::Keyboard::Keys::Tab))
	{
		size_t activeCamera = Graphics::getInstance()->getActiveCameraIndex();
		activeCamera = !activeCamera;
		Graphics::getInstance()->setActiveCameraIndex((int)activeCamera);
	}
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

	if (m_menuButton->checkMouseClick())
		push<MenuState>();

	if (m_playButton->checkMouseClick())
		push<PlayState>();
}

void TestingState::draw()
{
	m_light.draw();

	// draw cam#1 frustum
	Camera& camera = Graphics::getInstance()->getCamera(1);
	float3 corners[DirectX::BoundingFrustum::CORNER_COUNT];
	DirectX::BoundingFrustum bf = camera.getBoundingFrustum();
	bf.Near = 0.75f;
	bf.Far = 12;
	Graphics::getInstance()->debugDraw_frustum(bf, float3(0, 0, 1));

	// set octree elements color
	Profiler::start("Culling Per Object");
	for (size_t i = 0; i < m_octree.size(); i++)
	{
		DirectX::ContainmentType ctype = bf.Contains(m_octree[i].getBoundingBox());
		switch (ctype)
		{
		case DirectX::DISJOINT:
			m_octree[i].setColor(float3(1, 0, 0));
			break;
		case DirectX::INTERSECTS:
			m_octree[i].setColor(float3(1, 1, 0));
			break;
		case DirectX::CONTAINS:
			m_octree[i].setColor(float3(0, 1, 0));
			break;
		}
	}
	Profiler::stop();

	// cull and draw octree elements
	Profiler::start("Culling Octree");
	std::vector<DrawableMesh*> objs;
	size_t octree_tests = m_octree.cullElements(bf, objs);
	Profiler::stop();
	for (size_t i = 0; i < objs.size(); i++)
		objs[i]->draw();

	// draw octree shape
	Profiler::start("Draw Octree Nodes");
	Graphics::getInstance()->debugDraw_cullingTree<DrawableMesh>(&m_octree.getBaseNode(), bf);
	Profiler::stop();

	// Show octree culling stats in ImGui
	if (ImGui::Begin("Octree Culling"))
	{
		size_t octree_maxTests = m_octree.getBaseNode().getNodeCount();
		std::string str = "Culling: ";
		str += std::to_string(octree_tests);
		str += "/";
		str += std::to_string(octree_maxTests);
		str += " (" + std::to_string((int)(100 * float(octree_tests) / octree_maxTests)) + "%%)",
			ImGui::Text(str.c_str());
	}
	ImGui::End();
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
