#pragma once
#include "StateItem.h"
#include "DrawableMesh.h"
#include "PointLight.h"
#include "SceneManager.h"
#include "_UIWidgets.h"
#include "CullingTrees.h"
#include "TextureRepository.h"
#include "MeshRepository.h"
#include "Spotlight.h"
#include "DrawableAnimation.h"

class TestingState : public StateItem
{
private:
	
	DrawableMesh aThing;
	float angle = 0;
	double m_timeTotal = 0;
	PointLight m_light;


	std::shared_ptr<SceneID> m_sceneId;

	physx::PxRigidActor* m_ground = nullptr;


	// UI
	std::unique_ptr<Button> m_backButton;
	std::unique_ptr<Button> m_networkButton;
	std::unique_ptr<Button> m_psButton;
	Cursor m_mouse;

	// Camera Properties
	float m_cameraMovementSpeed = 2.f;
	float m_cameraRotationSpeed = 0.0025f;

	Octree<DrawableMesh> m_octree;

	Resource<Texture> m_texture_doge = TextureRepository::getInstance()->get("doge.png", true);

	MarchingCubeHandler m_mc;
	std::vector<PointLight> m_terrainLights;

	MarchingCubeHandler m_mc_scoreboardBackground;
	PointLight m_pl_sb_center;

	DrawableMesh m_rayTestMesh;
	float3 ray_pos, ray_dir = float3(0, 0, 1);

	Spotlight m_spotlight = Spotlight(float3(5, 5, 5), 32.f, float3(1.f), float3(0, 0, 1), DirectX::XM_PI / 5, 1);

	DrawableAnimation m_animation;
	DrawableAnimation m_animation2;

	DrawableAnimation m_grapplingHookTest;
	DrawableMesh m_grapplingHookMeshTest;

	DrawableAnimation m_pickaxeMeshTest;
	DrawableAnimation m_pickaxeAnimatedTest;

	static const int m_matTestWidth = 8;
	std::vector<DrawableMesh> m_materialTestSpheres;
	std::vector<PointLight> m_matTestLights;

public:
	TestingState();
	~TestingState();

	void init() override;
	void destruct() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};
