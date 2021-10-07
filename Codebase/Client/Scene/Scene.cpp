#include "pch.h"
#include "Scene.h"
#include <ThreadPool\ThreadPool.h>


void Scene::reset()
{
}

void Scene::init()
{
}

Scene::Scene()
{
	m_obj.move(float3(-5, 2, 0));
	m_obj.setScale(5.0f);
	m_obj.load("cube.fbx");


	//m_player.move(float3(0.f, 0.f, 0.2f));
	//m_player.setScale(0.25f);
	//m_player.load("sphere.fbx");

	m_heldDynamite = nullptr;

	m_physics.initiatePhysX();
	m_physics.addStaticActor();
	m_physics.addDynamicActor(float3(-1.0f, 20.0f, 0.0f));
	m_physics.addDynamicActor(float3(0.0f, 10.0f, 0.0f));
	m_physics.addDynamicActor(float3(0.01f, 20.0f, 0.0f));
	m_physics.addDynamicActor(float3(0.0f, 20.0f, 1.0f));
	m_physics.addDynamicActor(float3(1.0f, 20.0f, 0.0f));
	m_physics.addDynamicActor(float3(0.0f, 20.0f, -1.0f));
	m_groundMarker.load("sphere.fbx");
	m_groundMarker.setScale(0.01f);
	m_groundMarker.setPosition(float3(0, 1, 0));

	//Mesh collider test
	Mesh* mesh = m_obj.getMesh().get();
	std::vector<float3> data = mesh->getVertexPosition();
	m_physics.generateTriangleMeshCollider(data, m_obj.getPosition(), m_obj.getScale());


	int size = 70;
	float scale = 1.f;
	int nrOfPlayers = 8;
	unsigned int seed = rand();
	m_mc.init(size, size, size, scale);
	//m_mc.generateData_testCave(nrOfPlayers, seed);
	m_mc.generateData_cheese();
	m_mc.runAllMarchingCubes();
	m_mc.move(float3(-0.3f, 0, 1));

	m_mc.setTriangleMeshes(m_physics);

	m_lights.resize(100);
	for (size_t i = 0; i < m_lights.size(); i++)
	{
		float maxBound = scale*0.9f;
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

	//Mesh collider test
	Mesh* mesh1 = m_slicer.m_object.getMesh().get();
	std::vector<float3> data1 = mesh1->getVertexPosition();

	m_physics.generateTriangleMeshCollider(data1, m_slicer.m_object.getPosition(), m_slicer.m_object.getScale());
	//m_slicer.m_object.rotateX(-3.14f/2*1.3f);
	//m_slicer.m_object.rotateY(3.14f/4.f);
}

Scene::~Scene()
{

}
