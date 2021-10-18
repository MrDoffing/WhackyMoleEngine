#include "pch.h"
#include "Scene.h"
#include "ThreadPool.h"
#include "MineralPlacer.h"

void Scene::reset()
{
}

void Scene::init()
{
}

Scene::Scene()
{
	m_heldDynamite = nullptr;

	Physics* physics = Physics::get();
	m_sceneId = Physics::get()->createScene();
	Physics::get()->setActiveScene(m_sceneId);

	m_ground = physics->getPhysicsBase()->createRigidStatic(physx::PxTransform(0.0f, 0.0f, 0.0f));
	m_ground->attachShape( *physics->createPlane(float4(0.0f, 1.0f, 0.0f, 0.0f), float3(0.5f, 0.5f, 0.9f)) );
	physics->addActor(m_ground);

	m_obj.move(float3(-1, 0, 1));
	m_obj.setScale(2.f);
	m_obj.load("Mineral1.fbx");

	m_player.initialize();
	m_player.setPosition(float3(0, 1, -1));
	m_player.setScale(0.25f);
	m_player.load("sphere.fbx");

	//Mesh collider test
	std::shared_ptr<Mesh> mesh;
	mesh = m_obj.getMesh();
	std::vector<float3> data = mesh->getVertexPositions();
	physics->generateTriangleMeshCollider(data, m_obj.getPosition(), m_obj.getScale());

	//Mineral* temp = new Mineral();
	//temp->initActor(m_physics.getPhysics(), m_physics.getScene());
	//m_minerals.push_back(temp);

	//Temp enemey
	//EnemyPlayer temp(15, float3(2.f, 1.0f, 0.f), float3(0.0f, 0.0f, 0.0f), float3(0.f, 0.f, 0.f), float3(0.f, 0.f, 1.f));
	//temp.initActor(m_physics.getPhysics(), m_physics.getScene());
	//m_enemyDummies.push_back(temp);

	int size = 130;
	float scale = 20.f; 
	int nrOfPlayers = 8;
	unsigned int seed = rand();

	m_mc.init(size, size, size, scale);
	m_mc.generateData_testCave(nrOfPlayers, seed);
	m_mc.runAllMarchingCubes();

	if (m_EnableTerrainCollision)
		m_mc.setTriangleMeshes(*physics); // Does work now, but tanks performance

	m_lights.resize(100);
	for (size_t i = 0; i < m_lights.size(); i++)
	{
		float maxBound = scale * 0.9f;
		m_lights[i].setPosition(float3(RandomFloat(-1, maxBound), RandomFloat(-0.5f, maxBound), RandomFloat(-1, maxBound)));
		m_lights[i].setRadius(RandomFloat(5, 10));
		float3 color = float3(RandomFloat(), RandomFloat(), RandomFloat());
		color.Normalize();
		m_lights[i].setDiffuseColor(color);
		m_lights[i].setSpecularColor(color * 0.5f);
	}

	
	// Set how many banks we are planning on having here,
// For example based on amount of players.
// For now we only create one and place it outside of the terrain for testing reasons
	m_banks.resize(nrOfPlayers);
	float tempPosition = 0;
	for (size_t i = 0; i < m_banks.size(); i++)
	{
		// TODO: fetch a position from the marching cube algorithm
		// TODO: verify if the position is already taken by a player or another bank
		tempPosition -= 1;
		m_banks[i].setPosition(float3(0, 0, tempPosition));
		m_banks[i].setScale(1.0f);
		m_banks[i].load("Bank.fbx");
		physics->generateTriangleMeshCollider(m_banks[i].getMesh()->getVertexPositions(), m_banks[i].getPosition(), m_banks[i].getScale());
	}

	MineralPlacer::placeMinerals(m_mc, 500, m_minerals);
}

Scene::~Scene()
{
	Physics::get()->setActiveScene(m_sceneId);
	Physics::get()->destroyScene(m_sceneId);
}
