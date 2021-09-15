#include "pch.h"
#include "SceneManager.h"
#include "Graphics.h"
#include "IO.h"

void SceneManager::update(double dt)
{

}

void SceneManager::draw()
{
	Graphics::getInstance()->pushPipelineInstance_Opaque(m_scene.m_testInstance);
}
