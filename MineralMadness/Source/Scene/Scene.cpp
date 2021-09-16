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
	m_mc.generateData_placeholderVersion(8, 8, 8);
	m_mc.runMarchingCubes();
	m_mc.setScale(0.1);
}
