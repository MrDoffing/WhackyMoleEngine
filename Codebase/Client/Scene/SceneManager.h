#pragma once
#include "Scene.h"
#include "IOHandler.h"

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
	float m_cameraMovementSpeed = 3.f;
	float m_cameraRotationSpeed = 0.0025f;

	bool m_synchedCaveCreated = false;

	void gameModeUpdate(IO* io, float dt);
	void cheeseSlicer();

	void updateEnemies(double dt);
	void updateBombs(double dt);
	void updateNetworkTerrainDamage();
	void updateShards(double dt);
	void onPickaxeSwing();
	void scanForShards();

public:

	void update(double dt);
	void draw();

	/* Loads scene from given name */
	void load(std::string sceneName);

};

