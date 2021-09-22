#include "pch.h"
#include "Scene.h"

void Scene::reset()
{
}

void Scene::init()
{
}

Scene::Scene()
{
	int size = 100;
	m_mc.generateData_cheese(size, size, size);
	m_mc.runMarchingCubes();
	m_mc.move(float3(0, 0, 1));

	m_obj.move(float3(0, 0, 50));
	m_obj.setScale(0.25);
}
