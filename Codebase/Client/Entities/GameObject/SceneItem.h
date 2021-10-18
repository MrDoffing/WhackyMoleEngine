#pragma once

class Scene;

class SceneItem
{
protected:
	Scene* m_linkedScene = nullptr;
public:
	void link(Scene* scene);
	Scene* getScene() const;
	bool isLinked()const;
};

