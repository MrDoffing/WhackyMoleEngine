#pragma once
#include "SimpleDirectX.h"
#include "PipelineState.h"
#include "MarchingCubeHandler.h"
#include "GameObject.h"
#include "DrawableMesh.h"
#include "Dynamite.h"
#include "Light.h"
#include "PlayerClient.h"
#include "Bank.h"
#include "Physics.h"
#include "EnemyPlayer.h"
#include "Client.h"
#include "Mineral.h"
#include "MineralShard.h"

class Scene
{
public:
	MarchingCubeHandler m_mc;
	std::vector<Light> m_lights;
	DrawableMesh m_obj;

	physx::PxRigidActor* m_ground;
	std::shared_ptr<SceneID> m_sceneId;

	std::vector<DrawableMesh> m_minerals;
	bool m_EnableTerrainCollision = true;

	std::shared_ptr<Dynamite> m_heldDynamite;
	std::vector<std::shared_ptr<Dynamite>> m_dynamites;

	std::vector<Bank> m_banks;
	PlayerClient m_player;
	std::vector<Mineral*> m_minerals;
	std::vector<MineralShard*> m_shards;
	std::vector<EnemyPlayer> m_enemyDummies;

	struct ExplodingLight
	{
		Light m_expLight;
		double m_expTimer = 0.1;
	};
	std::vector<ExplodingLight> m_explodingLights;

public:
	/* Restarts game scene back to original state */
	void reset();

	void init();

	Scene();
	~Scene();

	
};
