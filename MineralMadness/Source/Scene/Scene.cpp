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

	//ThreadPool* tp = ThreadPool::getInstance();
	//for (size_t i = 0; i < 100; i++)
	//{
	//	tp->queue([] {std::vector<float> v; 
	//	for (size_t j = 0; j < 100; j++)
	//	{
	//		v.push_back(j);
	//	}
	//		});
	//}
	//tp->WaitForAll();

	//for (size_t i = 0; i < 100; i++)
	//{
	//	 {std::cout << 0; };
	//}





	int size = 100;
	m_mc.generateData_cheese(size, size, size);
	m_mc.initCubes();
	m_mc.runAllMarchingCubes();

	m_mc.destroySphere(float3(0,0,0), 10);
	//m_mc.runQueuedMarchingCubes();

	m_mc.move(float3(-0.3f, 0, 1));

	m_lights.resize(100);
	for (size_t i = 0; i < m_lights.size(); i++)
	{
		m_lights[i].setPosition(float3(RandomFloat(-1, 2), RandomFloat(-0.5f, 1.f), RandomFloat(-1, 2)));
		m_lights[i].setRadius(RandomFloat(1, 2));
		float3 color = float3(RandomFloat(), RandomFloat(), RandomFloat());
		color.Normalize();
		m_lights[i].setDiffuseColor(color);
		m_lights[i].setSpecularColor(color*0.5f);
	}
}
