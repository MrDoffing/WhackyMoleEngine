#pragma once
#include "StateItem.h"
#include "Light.h"
#include "MarchingCubeHandler.h"
#include "_UIWidgets.h"

class NetworkState : public StateItem
{
private:
	double m_timeTotal = 0;
	Light m_light;

	//Physics balls
	//DrawableMesh m_groundMarker;
	Physics m_physics;
	std::shared_ptr<Dynamite> m_heldDynamite;
	std::vector<std::shared_ptr<Dynamite>> m_dynamites;
	struct explodingLight 
	{
		Light m_expLight;
		double m_expTimer = 0.1;
	};
	std::vector<explodingLight> m_explodingLights;


	// UI examples to showcase how they work
	std::unique_ptr<TextFormat> m_textFormat;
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

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;

	void updateEnemies(double dt);
	void updateBombs(double dt);
	void updateMC();
};