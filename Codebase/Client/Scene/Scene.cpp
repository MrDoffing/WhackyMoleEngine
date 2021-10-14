#include "pch.h"
#include "Scene.h"
#include "ThreadPool.h"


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

	m_physics.addDynamicActor(float3(-5.0f, 20.0f, 0.0f));
	m_physics.addDynamicActor(float3(0.0f, 10.0f, 0.0f));
	m_physics.addDynamicActor(float3(0.5f, 20.0f, 0.0f));
	m_physics.addDynamicActor(float3(0.0f, 20.0f, 5.0f));
	m_physics.addDynamicActor(float3(5.0f, 20.0f, 0.0f));
	m_physics.addDynamicActor(float3(0.0f, 20.0f, -5.0f));

	m_obj.move(float3(-1, 0, 1));
	m_obj.setScale(2.f);
	m_obj.load("crystal1.fbx");

	m_player.setCharacterController(m_physics.createCharacterController());
	m_player.setPosition(float3(0, 1, 0));
	m_player.setScale(0.25f);
	m_player.load("sphere.fbx");

	//Mesh collider test
	std::shared_ptr<Mesh> mesh;
	mesh = m_obj.getMesh();
	std::vector<float3> data = mesh->getVertexPositions();
	m_physics.generateTriangleMeshCollider(data, m_obj.getPosition(), m_obj.getScale());

	//std::vector<Enemy>& networkEnemies = *Client::getInstance()->getEnemies();
	//for (int i = 0; i < networkEnemies.size(); i++)
	//{
	//	EnemyPlayer temp;
	//	Enemy e = networkEnemies.at(i);
	//	temp.setData(e.id, e.pos, e.rot, e.dir, e.color);
	//	m_enemyDummies.push_back(temp);
	//}

	////Temp enemey
	//EnemyPlayer temp(15, float3(2.f, 1.0f, 0.f), float3(0.0f, 0.0f, 0.0f), float3(0.f, 0.f, 0.f), float3(0.f, 0.f, 1.f));
	//temp.initActor(m_physics.getPhysics(), m_physics.getScene());
	////temp.setData(15, float3(0.f, 5.0f, 0.f), float3(0.5f, 0.5f, 0.5f), float3(0.f, 0.f, 0.f), float3(0.f, 0.f, 1.f));
	//m_enemyDummies.push_back(temp);

	int size = 130;
	float scale = 20.f; 
	int nrOfPlayers = 8;
	unsigned int seed = rand();

	m_mc.init(size, size, size, scale);
	m_mc.generateData_testCave(nrOfPlayers, seed);
	m_mc.runAllMarchingCubes();
	m_mc.move(float3(-0.3f, 0, 1));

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

	m_slicer.setAnimationPoints(m_mc.getPosition() - float3(0.05f, 0, 0.05f), m_mc.getPosition() + float3(1, 0, 1), 0.6f);
	m_slicer.m_object.load("Cheese_slicer.fbx");

	m_slicer.m_object.setScale(0.13f);
	m_slicer.m_object.move(float3(0.f, 2.0f, 0.f));
	m_slicer.m_object.rotateX(-3.14f / 2 * 1.3f);
	m_slicer.m_object.rotateY(3.14f / 4.f);
}

Scene::~Scene()
{

}
