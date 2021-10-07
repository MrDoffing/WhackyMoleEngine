#pragma once
#include "Scene.h"
#include "ResourceRepository.h"

/*
 Acts as an interface for a scene.
 Handles updating and drawing of the scene. 
 This interface shall specifically handle behavior and rendering of 3D gameplay.
*/
class SceneManager
{
private:
	Scene m_scene;

	// Camera Properties
	float m_cameraMovementSpeed = 10.f;
	float m_cameraRotationSpeed = 0.0025f;

public:

	void update(double dt);

	void draw();

	/* Loads scene from given name */
	void load(std::string sceneName);

};

