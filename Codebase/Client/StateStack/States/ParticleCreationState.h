#pragma once
#include "StateItem.h"
#include "ParticleSystem.h"
#include "MarchingCubeHandler.h"
#include "SceneManager.h"
#include "SimpleObject.h"

class ParticleCreationState : public StateItem
{
private:
	SceneManager m_sceneManager;

	std::shared_ptr<ParticleSystem> m_ps;
	std::shared_ptr<SimpleObject> m_obj;

public:
	ParticleCreationState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

