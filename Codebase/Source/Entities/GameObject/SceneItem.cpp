#include "pch.h"
#include "SceneItem.h"
#include "ErrorLogger.h"

void SceneItem::link(Scene* scene)
{
	m_linkedScene = scene;
}

void SceneItem::unlink()
{
	m_linkedScene = nullptr;
}

Scene* SceneItem::getScene() const
{
	if (m_linkedScene == nullptr)
		ErrorLogger::logWarning("(SceneItem::getScene) Fetching scene pointer from an unlinked object!");
	return m_linkedScene;
}

bool SceneItem::isLinked() const
{
	return m_linkedScene != nullptr;
}
