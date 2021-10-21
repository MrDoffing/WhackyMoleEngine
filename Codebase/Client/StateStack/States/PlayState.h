#pragma once
#include "StateItem.h"
#include "MenuState.h"
#include "SceneManager.h"
#include "_UIWidgets.h"
#include "ParticleSystem.h"

class PlayState : public StateItem, public EventListener
{
private:
	SceneManager m_sceneManager;

	// UI
	Crosshair m_crosshair;
	std::unique_ptr<Image> m_minerals;
	std::unique_ptr<Text> m_mineralsAmount;
	std::unique_ptr<Healthbar> m_Healthbar;
	std::unique_ptr<Button> m_testButton;

	bool m_renderNearDeposit;
	std::unique_ptr<Text> m_nearDeposit;
	bool m_playerDead;
	float m_respawnCooldown;
	std::unique_ptr<Text> m_dead;

	std::shared_ptr<ParticleSystem> m_ps;

	void onEvent(const Event* e) override;
public:
	PlayState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

