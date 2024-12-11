#pragma once
#include "StateItem.h"
#include "ParticleSystem.h"
#include "MarchingCubeHandler.h"
#include "SceneManager.h"

class ParticleCreationState : public StateItem
{
private:
	SceneManager m_sceneManager;

	std::shared_ptr<ParticleSystem> m_ps;

public:
	ParticleCreationState();
	~ParticleCreationState();

	void init() override;
	void destruct() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

