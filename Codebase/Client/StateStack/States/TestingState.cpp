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
	m_textFormat = std::unique_ptr<TextFormat>(new TextFormat(L"Comic Sans MS", L"", 20.0f));
	m_menuButton = std::unique_ptr<Button>(new Button(D2D1::RectF(100.0f, 550.0f, 300.0f, 600.0f), m_textFormat->GetFormat(), L"Menu", 10.0f));
	m_playButton = std::unique_ptr<Button>(new Button(D2D1::RectF(350.f, 550.0f, 550.f, 600.0f), m_textFormat->GetFormat(), L"Play", 10.0f));

	Graphics::getInstance()->getCamera(0).setPosition(float3(0, 0, -2.5f));
	m_cube.load("cube.fbx");

	m_octree.initilize(DirectX::BoundingBox(), 6, 1);
	for (size_t i = 0; i < 1000; i++)
	{
		DrawableMesh model;
		model.load("cube.fbx");
		model.setPosition(float3(RandomFloat(), RandomFloat(), RandomFloat()) * 5);
		model.setScale(0.2f);
		m_octree.add(model.getBoundingBox(), model, true);
	}
}

void TestingState::update(double dt)
{
	IO* io = IO::get();

	m_timeTotal += dt;

	Camera& camera = Graphics::getInstance()->getCamera(0);

	// update animation
	{
		/*m_light.setPosition(0.8f * float3((float)cos(m_timeTotal * 2), (float)sin(m_timeTotal * 2), (float)cos(m_timeTotal * 3)));
		m_light.setDiffuseColor(float3(1.f, 0.2f, 0.2f));
		m_light.setSpecularColor(float3(1.f, 0.2f, 0.2f));
		m_light.setRadius(10);

		m_light2.setPosition(float3(0, 0.75f, 5));
		m_light2.setDiffuseColor(float3(1.f));
		m_light2.setSpecularColor(float3(1,1,1));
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

		std::vector<float3> temp = Client::getInstance()->GetPositions();
		std::vector<float3> positions;

		positions.insert(positions.end(), temp.begin(), temp.end());
		
		for (int i = 0; i < positions.size(); i++)
		{
			Graphics::getInstance()->quickDraw_model(
				"sphere.fbx",
				positions.at(i),
				float3(0, 0, 0),
				float3(1.f),
				float3(1,0,0));
		}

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
		}*/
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
	//m_cube.draw();

	Camera& camera = Graphics::getInstance()->getCamera(0);

	float3 corners[DirectX::BoundingFrustum::CORNER_COUNT];
	DirectX::BoundingFrustum bf = camera.getBoundingFrustum();
	bf.Origin = float3();
	bf.Near = 0.75f;
	bf.Far = 5;

	bf.GetCorners(corners);
	for (size_t i = 0; i < DirectX::BoundingFrustum::CORNER_COUNT; i++)
		Graphics::getInstance()->quickDraw_model("sphere.fbx", corners[i], float3(), float3(0.1f), float3(1.f));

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

	Profiler::start("Culling Octree");
	std::vector<DrawableMesh*> objs;
	m_octree.cullElements(bf, objs);
	Profiler::stop();
	for (size_t i = 0; i < m_octree.size(); i++)
		m_octree[i].setScale(0.1f);
	for (size_t i = 0; i < objs.size(); i++)
		objs[i]->setScale(0.2f);
	for (size_t i = 0; i < m_octree.size(); i++)
		m_octree[i].draw();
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

void TestingState::setPlayerPos(std::vector<float3> vec)
{
	playerpos.clear();
	playerpos = vec;
}
