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
	m_obj.move(float3(-1, 0, 1));
	m_obj.setScale(0.001f);
	m_obj.load("Dumbell.fbx");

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


	int size = 250;
	m_mc.generateData_testCave(size, size, size);
	m_mc.initCubes();
	m_mc.runAllMarchingCubes();
	m_mc.setScale(5);
	m_mc.move(float3(-0.3f, 0, 1));

	m_lights.resize(100);
	for (size_t i = 0; i < m_lights.size(); i++)
	{
		m_lights[i].setPosition(float3(RandomFloat(-1, 2), RandomFloat(-0.5f, 1.f), RandomFloat(-1, 2)));
		m_lights[i].setRadius(RandomFloat(1, 2));
		float3 color = float3(RandomFloat(), RandomFloat(), RandomFloat());
		color.Normalize();
		m_lights[i].setDiffuseColor(color);
		m_lights[i].setSpecularColor(color * 0.5f);
	}

	m_slicer.setAnimationPoints(m_mc.getPosition() - float3(0.05f, 0, 0.05f), m_mc.getPosition() + float3(1, 0, 1), 0.6f);
	m_slicer.m_object.load("Cheese_slicer.fbx");
	
	m_slicer.m_object.setScale(0.13f);
	m_slicer.m_object.rotateX(-3.14f/2*1.3f);
	m_slicer.m_object.rotateY(3.14f/4.f);
}

Scene::~Scene()
{

}
