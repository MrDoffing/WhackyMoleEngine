#pragma once
#include "StateItem.h"
#include "PointLight.h"
#include "MarchingCubeHandler.h"
#include "Dynamite.h"
#include "_UIWidgets.h"

class NetworkState : public StateItem
{
private:
	double m_timeTotal = 0;
	PointLight m_light;
	
	physx::PxRigidActor* m_box = nullptr;

	std::shared_ptr<SceneID> m_sceneId;

	//Physics balls
	//DrawableMesh m_groundMarker;
	std::vector<std::shared_ptr<Dynamite>> m_dynamites;
	struct explodingLight 
	{
		PointLight m_expLight;
		double m_expTimer = 0.1;
	};
	std::vector<explodingLight> m_explodingLights;


	// UI
	std::unique_ptr<Button> m_backButton;

	// Camera Properties
	float m_cameraMovementSpeed = 2.f;
	float m_cameraRotationSpeed = 0.0025f;

	//Marching cube structure
	MarchingCubeHandler m_mc;
	bool m_mcUpdated = false;
	bool m_cheeseInitialised = false;
	
	bool m_netWorking = true;

public:
	NetworkState();
	~NetworkState();

	void init() override;
	void destruct() override;
	void update(float dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;

	void updateEnemies(float dt);
	void updateBombs(float dt);
};