#include "pch.h"
#include "Scene.h"

void Scene::reset()
{
}

void Scene::init()
{
	m_vbuffer_vertices.reserve(3);
	m_vbuffer_vertices.push_back(float3(-10, 0, 10));
	m_vbuffer_vertices.push_back(float3(0, 10, 10));
	m_vbuffer_vertices.push_back(float3(10, 0, 10));
	m_vbuffer_vertices.init();

	m_testInstance = make_shared<PipelineInstance>(PipelineStateIdentifier::State_Test);
	m_testInstance->setVertexBuffer(0, m_vbuffer_vertices);
	m_testInstance->setVertexDrawCall(3, 0);
}
