#pragma once
#include "SimpleDirectX.h"
#include "PipelineState.h"
#include "MarchingCubeHandler.h"
#include "GameObject.h"
#include "DrawableMesh.h"
#include "Dynamite.h"
#include "Light.h"
#include "PlayerClient.h"
#include "Physics.h"

class Scene
{
public:
	MarchingCubeHandler m_mc;
	std::vector<Light> m_lights;
	DrawableMesh m_obj;
	std::vector<DrawableMesh> m_minerals;
	Physics m_physics;
	bool m_EnableTerrainCollision = true;

	std::shared_ptr<Dynamite> m_heldDynamite;
	std::vector<std::shared_ptr<Dynamite>> m_dynamites;


	PlayerClient m_player;

public:
	/* Restarts game scene back to original state */
	void reset();

	void init();

	Scene();
	~Scene();

	
};

