#pragma once
#include "StateItem.h"
#include "DrawableMesh.h"
#include "Light.h"
#include "SceneManager.h"
#include "_UIWidgets.h"
#include "CullingTrees.h"

class TestingState : public StateItem
{
private:
	double m_timeTotal = 0;
	Light m_light;
	Light m_light2;

	DrawableMesh m_cube;

	// UI examples to showcase how they work
	std::unique_ptr<TextFormat> m_textFormat;
	std::unique_ptr<Button> m_menuButton;
	std::unique_ptr<Button> m_playButton;

	// Camera Properties
	float m_cameraMovementSpeed = 2.f;
	float m_cameraRotationSpeed = 0.0025f;

	//Motspelare
	std::vector<float3> playerpos;

	DirectX::BoundingFrustum m_frustum;
	GameObject m_cube_collision;

public:
	TestingState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;

	void setPlayerPos(std::vector<float3> vec);
};

