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
	int size = 64;
	m_mc.generateData_cheese(size, size, size);
	m_mc.initCubes();
	m_mc.runAllMarchingCubes();

	m_mc.destroySphere(float3(0,0,0), 10);
	m_mc.runQueuedMarchingCubes();

	m_mc.move(float3(-0.3f, 0, 1));
}
