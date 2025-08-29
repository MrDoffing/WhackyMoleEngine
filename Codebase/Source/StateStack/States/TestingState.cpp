#include "pch.h"
#include "TestingState.h"
#include "ParticleCreationState.h"
#include "Graphics.h"
#include "IOHandler.h"
#include "Profiler.h"
#include "States.h"
#include "Network.h"

TestingState::TestingState() : StateItem("TestingState")
{
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	m_backButton = std::unique_ptr<Button>(new Button(UIPosition(float2(0.0f + 50.0f, screenSize.y - 50.0f), float2(200.0f, 50.0f), HorAlign::Left, VerAlign::Bottom), textFormat, L"Main menu", 10.0f));
	m_networkButton = std::unique_ptr<Button>(new Button(UIPosition(float2(0.0f + 300.0f, screenSize.y - 50.0f), float2(200.0f, 50.0f), HorAlign::Left, VerAlign::Bottom), textFormat, L"Network", 10.0f));
	m_psButton = std::unique_ptr<Button>(new Button(UIPosition(float2(0.0f + 650.0f, screenSize.y - 50.0f), float2(300.0f, 50.0f), HorAlign::Left, VerAlign::Bottom), textFormat, L"Particle Creation", 10.0f));
}

TestingState::~TestingState()
{
	Physics::get()->setActiveScene(m_sceneId);
	Physics::get()->destroyScene(m_sceneId);

	Graphics::getInstance()->setEditorBackgroundAndGrid(false);
}

void TestingState::init()
{
	Physics* physics = Physics::get();
	m_sceneId = physics->createScene();
	physics->setActiveScene(m_sceneId);

	m_ground = physics->getPhysicsBase()->createRigidStatic(physx::PxTransform(0.0f, 0.0f, 0.0f));
	m_ground->attachShape(*physics->createPlane(float4(0.0f, 1.0f, 0.0f, 0.0f), float3(0.5f, 0.5f, 0.9f)));
	m_ground->setName("Ground");
	m_ground->userData = nullptr;
	physics->addActor(m_ground);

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

	m_rayTestMesh.load("dumbell.fbx");
	m_rayTestMesh.setScale(0.025f);
	m_rayTestMesh.setRotation(DirectX::SimpleMath::Quaternion());
	m_rayTestMesh.setPosition(float3(-3, -3, -3));

	{
		int size = 60;
		float scale = 10.f;
		int nrOfPlayers = 4;
		unsigned int seed = rand();
		m_mc.init(size, size, size, scale);
		m_mc.generateData_testCave(nrOfPlayers, seed);
		m_mc.runAllMarchingCubes();
		m_mc.move(float3(-10 - 3, 0, 6));
	}
	{
		int size = 30;
		float scale = 10.f;
		int nrOfPlayers = 4;
		unsigned int seed = 14;
		m_mc_scoreboardBackground.init(size, size, size, scale);
		m_mc_scoreboardBackground.generateData_testCave(nrOfPlayers, seed);
		m_mc_scoreboardBackground.runAllMarchingCubes();
		m_mc_scoreboardBackground.move(float3(10, 0, -6));
	}

	m_terrainLights.resize(1);
	m_terrainLights[0].setPosition(float3(0.5f) * 10 + m_mc.getPosition());
	m_terrainLights[0].setRadius(3);

	m_animation.load("Mole.fbx");
	m_animation.renderOutline(true);
	m_animation.setPosition(float3(0.f, -1.f, 0.f));
	m_animation.setScale(1.0f);
	m_animation.setPlayerSpecificImplementation(true);


	float4x4 mat =
		DirectX::SimpleMath::Matrix::CreateFromAxisAngle(float3(1.0f, 1.0f, 0.0f), -1.f);
	m_animation.setAnimation(15, 1.0f);


	m_animation2.load("Mole.fbx");
	m_animation2.renderOutline(true);
	m_animation2.setPosition(float3(1.5f, -1.f, 0.f));
	m_animation2.setAnimation(10, 1.0f);
	m_animation2.moveBone(12, mat); //  4 neck , 8 arm
	m_animation2.setPlayerSpecificImplementation(true);

	m_grapplingHookTest.load("grapplingHookAnimated.fbx");
	m_grapplingHookTest.setPosition(float3(3.0f, -1.f, 0.f));
	m_grapplingHookTest.setAnimation(2, 1.0f);
	m_grapplingHookTest.setScale(0.02f);
	m_grapplingHookTest.setLooping(true);

	m_grapplingHookMeshTest.load("grapplingHook.fbx");
	m_grapplingHookMeshTest.setPosition(float3(3.5f, -1.f, 0.f));
	m_grapplingHookMeshTest.setScale(0.03f);

	m_pickaxeMeshTest.load("PickaxeAnimated.fbx");
	m_pickaxeMeshTest.setPosition(float3(4.5f, -1.f, 0.f));

	m_pickaxeAnimatedTest.load("PickaxeGoldAnimated.fbx");
	m_pickaxeAnimatedTest.setPosition(float3(4.0f, -1.f, 0.f));
	m_pickaxeAnimatedTest.setScale(1.f);
	m_pickaxeAnimatedTest.setAnimation(1, 1.f);
	m_pickaxeAnimatedTest.setLooping(true);

	aThing.load("Dumbell.fbx");
	aThing.setScale(0.001f);

	std::shared_ptr<Mesh> matTestmesh = std::make_shared<Mesh>();
	FbxLoader::load(*matTestmesh, "Assets/Models/smoothSphere.fbx");
	int matTestCount = m_matTestWidth * m_matTestWidth;
	m_materialTestSpheres.resize(matTestCount);
	for (int i = 0; i < matTestCount; i++)
	{
		int ix = (i % m_matTestWidth);
		int iy = (int)floor((float)i / m_matTestWidth);
		float x = (float)ix / (m_matTestWidth - 1);
		float y = (float)iy / (m_matTestWidth - 1);
		// create mesh
		Mesh* mesh = new Mesh();
		mesh->setVertices(matTestmesh->getVertexBuffer());
		mesh->setMaterials(matTestmesh->getMaterialVertexBuffer());
		// set material
		VertexBuffer<Mesh::Material>& materialBuffer = mesh->getMaterialVertexBuffer();
		for (size_t i = 0; i < materialBuffer.size(); i++)
		{
			materialBuffer[i].color = float4(207.f / 255.f, 23.f / 255.f, 50.f / 255.f, 1.f);
			materialBuffer[i].roughness = Map(x, 0, 1, 0.2f, 1.f);
			materialBuffer[i].metallicness = y;
		}
		mesh->setupFromData();

		std::string meshName = "PBR_MaterialTest" + std::to_string(i);
		MeshRepository::getInstance()->create(meshName, mesh);

		m_materialTestSpheres[i].load(meshName);
		m_materialTestSpheres[i].setColor(float3(1.f));
		// set scale
		m_materialTestSpheres[i].setScale(0.25f);
		// set position
		float3 pos = float3(0, 0, -5);
		pos += float3(0.6f * ix, 0.6f * iy, 0.f);
		m_materialTestSpheres[i].setPosition(pos);
	}

	m_matTestLights.push_back(PointLight(float3(0, 0, -3.5f) + float3(0.6f * (3 + (float)m_matTestWidth / 2), 0.6f * (3 + (float)m_matTestWidth / 2), 0), 5, float3(1.f)));
	m_matTestLights.push_back(PointLight(float3(0, 0, -3.5f) + float3(0.6f * (-3 + (float)m_matTestWidth / 2), 0.6f * (3 + (float)m_matTestWidth / 2), 0), 5, float3(1.f)));
	m_matTestLights.push_back(PointLight(float3(0, 0, -3.5f) + float3(0.6f * (3 + (float)m_matTestWidth / 2), 0.6f * (-3 + (float)m_matTestWidth / 2), 0), 5, float3(1.f)));
	m_matTestLights.push_back(PointLight(float3(0, 0, -3.5f) + float3(0.6f * (-3 + (float)m_matTestWidth / 2), 0.6f * (-3 + (float)m_matTestWidth / 2), 0), 5, float3(1.f)));
}

void TestingState::destruct()
{
}

void TestingState::update(double dt)
{
	IO* io = IO::get();
	Physics::get()->update(dt);
	Physics::get()->updatePvdInterface();

	m_mc.update(dt);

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
		m_light.setColor(float3(1.f, 0.2f, 0.2f));
		m_light.setIntensity(3.2f);

		Graphics::getInstance()->debugDraw_model(
			"cube.fbx",
			natnatArtPos,
			DirectX::SimpleMath::Quaternion((float)cos(m_timeTotal), (float)sin(m_timeTotal), (float)cos(m_timeTotal), 1.f),
			float3(0.6f),
			float3(0.2f, 0.2f, 1));

		Graphics::getInstance()->debugDraw_model(
			"sphere.fbx",
			natnatArtPos + float3((float)cos(m_timeTotal), (float)sin(m_timeTotal), 0),
			DirectX::SimpleMath::Quaternion(),
			float3(0.3f),
			float3(0.2f, 1, 0.2f));

		Graphics::getInstance()->debugDraw_model(
			"sphere.fbx",
			m_light.getPosition(),
			DirectX::SimpleMath::Quaternion(),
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
				DirectX::SimpleMath::Quaternion(),
				float3(0.03f),
				float3(1, (float)cos(f * pi2 - m_timeTotal), (float)sin((1. - f) * pi2 - m_timeTotal)));
		}
	}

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

	// update active camera
	if (io->keyPressed(DirectX::Keyboard::Keys::Tab))
	{
		size_t activeCamera = Graphics::getInstance()->getActiveCameraIndex();
		if (activeCamera == 0)
			Graphics::getInstance()->setActiveCameraIndex(1);
		else
			Graphics::getInstance()->setActiveCameraIndex(0);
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
		float3 rotation = VectorToEulerAngles(camera.getForward());
		rotation.y += (mouseMovement.x * m_cameraRotationSpeed);
		rotation.x += (mouseMovement.y * m_cameraRotationSpeed);
		rotation.x = Clamp(rotation.x, 0.999f * -DirectX::XM_PI / 2, 0.999f * DirectX::XM_PI / 2);
		camera.setYawPitchRoll(rotation.y, rotation.x, rotation.z);
		if (abs(rotation.x) > 0)
		{
			float4x4 mat = DirectX::SimpleMath::Matrix::CreateFromAxisAngle(float3(1.0f, 0.0f, 0.0f), -rotation.x);
			m_animation.moveBone(1, mat);
		}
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
		distance = rayDistance;
		if (m_mc.raycast(rayPoint, rayDirection, distance, intersectionPoint, intersectionNormal))
		{
			//ray_pos = intersectionPoint;
			//ray_dir = intersectionNormal;
		}
		Profiler::stop();
		Profiler::start("MC Quick Raycast Test");
		distance = rayDistance;
		if (m_mc.shortRaycast(rayPoint, rayDirection, distance, intersectionPoint, intersectionNormal))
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

	if (Controls::controlDown(Controls::BACK))
		m_backButton->setGamepadDown(true);
	if (m_backButton->checkMouseClick() || Controls::controlReleased(Controls::BACK))
	{
		m_backButton->setGamepadDown(false);
		pop_one(false);
	}

	if (m_networkButton->checkMouseClick())
		push<NetworkState>();

	if (m_psButton->checkMouseClick()) {

		Network::getInstance()->getLobbyManager().createLobby_Sandbox();

		push<ParticleCreationState>();
	}



	float3 bonePos = m_animation.getBonePosition(8);
	aThing.setPosition(bonePos);


	m_animation.update((float)dt);
	m_animation2.update((float)dt);
	m_grapplingHookTest.update(dt);

	m_pickaxeAnimatedTest.update((float)dt);

}

void TestingState::draw()
{
	m_animation.draw();
	m_animation2.draw();
	m_grapplingHookTest.draw();
	m_grapplingHookMeshTest.draw();
	m_pickaxeMeshTest.draw();
	m_pickaxeAnimatedTest.draw();
	aThing.draw();

	m_light.draw();
	m_spotlight.draw();
	m_spotlight.drawDebugLines(float3(0, 0, 1));

	m_rayTestMesh.draw();

	m_mc.draw();
	for (size_t i = 0; i < m_terrainLights.size(); i++)
	{
		m_terrainLights[i].draw();
		//Graphics::getInstance()->debugDraw_model("sphere.fbx", m_terrainLights[i].getPosition(), float3(), float3(1.f) * m_terrainLights[i].getRadius(), m_terrainLights[i].getDiffuseColor());
	}

	Graphics::getInstance()->debugDraw_model("sphere.fbx", ray_pos, DirectX::SimpleMath::Quaternion(), float3(0.1f), float3(1, 0, 0));
	Graphics::getInstance()->debugDraw_line(ray_pos, ray_pos + ray_dir * 1.f, float3(1, 0, 0));

	if (m_texture_doge.isLoaded())
		Graphics::getInstance()->debugDraw_srv(m_texture_doge.get().getSRV(), float2(0.9f), float2(1.f));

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

	for (size_t i = 0; i < m_materialTestSpheres.size(); i++)
		m_materialTestSpheres[i].draw();
	for (size_t i = 0; i < m_matTestLights.size(); i++)
		m_matTestLights[i].draw();

	for (size_t i = 0; i < 11; i++)
	{
		float f = float(i) / (11 - 1);
		float gamma = 2.2f;
		float3 col = float3(219.f / 255.f, 71.f / 255.f, 55.f / 255.f);
		float3 linCol = col * f;
		float3 gcCol = col * pow(f, 1.f / gamma);
		float3 gcInvCol = col * pow(f, gamma);
		float3 bPos = float3(1, 1, 0);
		float scale = 0.2f;
		Graphics::getInstance()->debugDraw_model("cube.fbx", bPos + float3((float)i, 2, 0) * scale, DirectX::SimpleMath::Quaternion::Identity, float3(1.f) * scale, gcInvCol);
		Graphics::getInstance()->debugDraw_model("cube.fbx", bPos + float3((float)i, 1, 0) * scale, DirectX::SimpleMath::Quaternion::Identity, float3(1.f) * scale, linCol);
		Graphics::getInstance()->debugDraw_model("cube.fbx", bPos + float3((float)i, 0, 0) * scale, DirectX::SimpleMath::Quaternion::Identity, float3(1.f) * scale, gcCol);
	}
}

void TestingState::drawUI()
{
	Graphics2D::BeginDraw();

	m_backButton->render();
	m_networkButton->render();
	m_psButton->render();
	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
	{
		m_mouse.render();
	}

	Graphics2D::EndDraw();
}

void TestingState::play()
{
	IO::get()->setMouseModeAbsolute();
	Physics::get()->setActiveScene(m_sceneId);

	Graphics::getInstance()->setEditorBackgroundAndGrid(true);
}

void TestingState::pause()
{
	Graphics::getInstance()->setEditorBackgroundAndGrid(false);
}

void TestingState::restart()
{
}


