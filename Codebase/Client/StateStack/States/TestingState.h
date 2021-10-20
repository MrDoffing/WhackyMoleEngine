#pragma once
#include "StateItem.h"
#include "DrawableMesh.h"
#include "Light.h"
#include "SceneManager.h"
#include "_UIWidgets.h"
#include "CullingTrees.h"
#include "TextureRepository.h"

#include "ParticleSystem.h"

class TestingState : public StateItem
{
private:
	double m_timeTotal = 0;
	Light m_light;


	std::shared_ptr<SceneID> m_sceneId;

	physx::PxRigidActor* m_ground;
	Dynamite dynamites[4];


	// UI
	std::unique_ptr<Button> m_menuButton;
	std::unique_ptr<Button> m_playButton;
	std::unique_ptr<Button> m_networkButton;

	// Camera Properties
	float m_cameraMovementSpeed = 2.f;
	float m_cameraRotationSpeed = 0.0025f;

	Octree<DrawableMesh> m_octree;

	std::shared_ptr<TextureResource> m_texture_doge;

	MarchingCubeHandler m_mc;
	std::vector<Light> m_terrainLights;

	DrawableMesh m_rayTestMesh;
	float3 ray_pos, ray_dir = float3(0, 0, 1);

	ParticleSystem m_ps;

public:
	TestingState();
	~TestingState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};
