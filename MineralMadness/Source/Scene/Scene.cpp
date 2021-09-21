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
	int size = 8;
	m_mc.generateData_cheese(size, size, size);
	m_mc.initCubes(float3(1, 1, 1));
	m_mc.runAllMarchingCubes();
	
}
