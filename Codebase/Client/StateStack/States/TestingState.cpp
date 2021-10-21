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

TestingState::~TestingState()
{
	Physics::get()->setActiveScene(m_sceneId);
	Physics::get()->destroyScene(m_sceneId);
}

void TestingState::init()
{
	Physics* physics = Physics::get();
	m_sceneId = physics->createScene();
	physics->setActiveScene(m_sceneId);

	m_ground = physics->getPhysicsBase()->createRigidStatic(physx::PxTransform(0.0f, 0.0f, 0.0f));
	m_ground->attachShape(*physics->createPlane(float4(0.0f, 1.0f, 0.0f, 0.0f), float3(0.5f, 0.5f, 0.9f)));
	physics->addActor(m_ground);

	dynamites[0].setPosition(float3(2.0f, 20.0f, 0.0f));
	dynamites[1].setPosition(float3(1.0f, 20.0f, 0.0f));
	dynamites[2].setPosition(float3(0.0f, 20.0f, 0.0f));
	dynamites[3].setPosition(float3(-1.0f, 20.0f, 0.0f));
	dynamites[0].activatePhysics();
	dynamites[1].activatePhysics();
	dynamites[2].activatePhysics();
	dynamites[3].activatePhysics();

	// All UI has to be constructed, this is an example for how they all get created.
	// They can all still be fully customized afterwards using their own functions.
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	m_menuButton = std::unique_ptr<Button>(new Button(GridPosition(GRID_X::X1, 150.0f, GRID_Y::Y19, 50.0f), textFormat, L"UI", 10.0f));
	m_playButton = std::unique_ptr<Button>(new Button(GridPosition(GRID_X::X4, 150.0f, GRID_Y::Y19, 50.0f), textFormat, L"Play", 10.0f));
	m_networkButton = std::unique_ptr<Button>(new Button(GridPosition(GRID_X::X7, 150.0f, GRID_Y::Y19, 50.0f), textFormat, L"Network", 10.0f));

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

	m_texture_doge = TextureRepository::getInstance()->get("doge.png");

	m_rayTestMesh.load("dumbell.fbx");
	m_rayTestMesh.setScale(0.025f);
	m_rayTestMesh.setRotation(float3(0, 1, 0));
	m_rayTestMesh.setPosition(float3(-3, -3, -3));

	int size = 60;
	float scale = 10.f;
	int nrOfPlayers = 4;
	unsigned int seed = rand();
	m_mc.init(size, size, size, scale);
	m_mc.generateData_testCave(nrOfPlayers, seed);
	m_mc.runAllMarchingCubes();
	m_mc.move(float3(-10 - 3, 0, 6));

	m_terrainLights.resize(10);
	for (size_t i = 0; i < m_terrainLights.size(); i++)
	{
		m_terrainLights[i].setPosition(float3(RandomFloat(), RandomFloat(), RandomFloat()) * 10 + m_mc.getPosition());
		m_terrainLights[i].setRadius(4.f);
	}
}

void TestingState::update(double dt)
{
	IO* io = IO::get();
	Physics::get()->update(dt);
	Physics::get()->updatePvdInterface();

	dynamites[0].update(dt);
	dynamites[1].update(dt);
	dynamites[2].update(dt);
	dynamites[3].update(dt);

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

		Graphics::getInstance()->debugDraw_model(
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

	// ray casting
	{
		Camera& camera = Graphics::getInstance()->getActiveCamera();
		float3 rayPoint = camera.getPosition(), rayDirection;
		if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE) 
		{
			rayDirection = camera.getForward();
		}
		else 
		{
			DirectX::XMINT2 clientSize = Graphics::getInstance()->getClientSize();
			DirectX::XMINT2 mousePos = IO::getMouseCoordinates();
			float2 screenCoord = float2((float)mousePos.x / clientSize.x, (float)mousePos.y / clientSize.y);
			rayDirection = camera.getPickingVector(screenCoord);
		}
		static float rayDistance = 9999;
		float distance = rayDistance;
		float3 intersectionPoint, intersectionNormal;
		Profiler::start("Model Ray Cast Test");
		if (m_rayTestMesh.raycast(rayPoint, rayDirection, distance, intersectionPoint, intersectionNormal)) 
		{
			ray_pos = intersectionPoint;
			ray_dir = intersectionNormal;
		}
		Profiler::stop();
		static MarchingCubeHandler::CubeRayCastInfo rayInfo;
		Profiler::start("MC Raycast Test");
		if (m_mc.raycast(rayPoint, rayDirection, distance, intersectionPoint, intersectionNormal)) 
		{
			ray_pos = intersectionPoint;
			ray_dir = intersectionNormal;
		}
		Profiler::stop();
		rayInfo = m_mc.getRayCastInfo();
		if (ImGui::Begin("Marching Cube Ray Cast Info")) 
		{
			ImGui::InputFloat("Ray Distance", &rayDistance);
			ImGui::Text("Culled Cubes: %i/%i", rayInfo.culledCubes, rayInfo.totalCubes);
			ImGui::Text("Ray Intersected Cubes: %i/%i", rayInfo.rayIntersectedCubes, rayInfo.culledCubes);
			ImGui::Text("Cube Tests: %i/%i", rayInfo.loopIterations, rayInfo.rayIntersectedCubes);
			ImGui::Text("Culled Triangles: %i/%i", rayInfo.culledTriangles, rayInfo.totalTriangles);
		}
		ImGui::End();
	}

	if (m_menuButton->checkMouseClick())
		push<MenuState>();

	if (m_playButton->checkMouseClick())
		push<PlayState>();

	if (m_networkButton->checkMouseClick())
		push<NetworkState>();
}

void TestingState::draw()
{
	dynamites[0].draw();
	dynamites[1].draw();
	dynamites[2].draw();
	dynamites[3].draw();

	m_light.draw();

	m_rayTestMesh.draw();

	m_mc.draw();
	for (size_t i = 0; i < m_terrainLights.size(); i++) 
	{
		m_terrainLights[i].draw();
		Graphics::getInstance()->debugDraw_model("sphere.fbx", m_terrainLights[i].getPosition(), float3(), float3(0.1f), float3(1.f));
	}

	Graphics::getInstance()->debugDraw_model("sphere.fbx", ray_pos, float3(), float3(0.1f), float3(1, 0, 0));
	Graphics::getInstance()->debugDraw_line(ray_pos, ray_pos + ray_dir * 1.f, float3(1, 0, 0));

	Graphics::getInstance()->debugDraw_srv(m_texture_doge->m_texture.getSRV(), float2(0.9f), float2(1.f));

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
	Profiler::start("Draw culled objects");
	for (size_t i = 0; i < objs.size(); i++) 
		objs[i]->draw();
	Profiler::stop();


	// draw octree shape
	Profiler::start("Draw Octree Nodes");
	Graphics::getInstance()->debugDraw_cullingTree<DrawableMesh>(&m_octree.getBaseNode(), bf);
	Profiler::stop();

	// draw dumbell octree
	Camera& activeCamera = Graphics::getInstance()->getActiveCamera();
	Graphics::getInstance()->debugDraw_cullingTree(&m_rayTestMesh.getMesh()->getMeshOctree().getBaseNode(), activeCamera.getPosition(), activeCamera.getForward(), m_rayTestMesh.getMatrix());

	// draw frustum forward line
	Graphics::getInstance()->debugDraw_line(camera.getPosition() + camera.getForward() * bf.Near, camera.getPosition() + camera.getForward() * bf.Far, float3(0, 0, 1));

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
}

void TestingState::drawUI()
{
	// All UI drawcalls have to happen inbetween BeginDraw() and EndDraw()
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();

	m_menuButton->render();
	m_playButton->render();
	m_networkButton->render();

	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void TestingState::play()
{
	IO::get()->setMouseModeAbsolute();
	Physics::get()->setActiveScene(m_sceneId);

	/*AudioController::getInstance()->play("dogtoy");
	AudioController::getInstance()->play("fuse");
	AudioController::getInstance()->play("hook");
	AudioController::getInstance()->play("rock_hit");
	AudioController::getInstance()->play("small_explosion");
	AudioController::getInstance()->play("squeak");*/
}

void TestingState::pause()
{
}

void TestingState::restart()
{
}


