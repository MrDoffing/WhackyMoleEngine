#pragma once

class Scene;

class SceneItem
{
protected:
	Scene* m_linkedScene = nullptr;
public:
	void link(Scene* scene);
	void unlink();
	Scene* getScene() const;
	bool isLinked()const;
};

