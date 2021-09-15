#pragma once
#include "Scene.h"

class SceneManager
{
private:
	Scene m_scene;

public:

	void update(double dt);

	void draw();

	void load(std::string sceneName);

};

