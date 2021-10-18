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

	m_physics.initiatePhysX();

	m_physics.addStaticActor(float4(0.0f, 1.0f, 0.0f, 0.0f));	// Adding the ground

	m_physics.addDynamicActor(float3(-1.0f, 20.0f, 0.0f));
	m_physics.addDynamicActor(float3(0.0f, 10.0f, 0.0f));
	m_physics.addDynamicActor(float3(0.01f, 20.0f, 0.0f));
	m_physics.addDynamicActor(float3(0.0f, 20.0f, 1.0f));
	m_physics.addDynamicActor(float3(1.0f, 20.0f, 0.0f));
	m_physics.addDynamicActor(float3(0.0f, 20.0f, -1.0f));

	m_obj.move(float3(-1, 0, 1));
	m_obj.setScale(2.f);
	m_obj.load("Mineral1.fbx");

	m_player.setCharacterController(m_physics.createCharacterController());
	m_player.setPosition(float3(0, 1, -1));
	m_player.setScale(0.25f);
	m_player.load("sphere.fbx");

	//Mesh collider test
	std::shared_ptr<Mesh> mesh;
	mesh = m_obj.getMesh();
	std::vector<float3> data = mesh->getVertexPositions();
	m_physics.generateTriangleMeshCollider(data, m_obj.getPosition(), m_obj.getScale());


	int size = 130;
	float scale = 20.f;
	int nrOfPlayers = 8;
	unsigned int seed = rand();

	m_mc.init(size, size, size, scale);
	m_mc.generateData_testCave(nrOfPlayers, seed);
	m_mc.runAllMarchingCubes();

	if (m_EnableTerrainCollision)
		m_mc.setTriangleMeshes(m_physics); // Does work now, but tanks performance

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

	MineralPlacer::placeMinerals(m_mc, 500, m_minerals);
}

Scene::~Scene()
{

}
