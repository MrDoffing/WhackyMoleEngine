#pragma once
#include "StateItem.h"
#include "MenuState.h"
#include "SceneManager.h"
#include "_UIWidgets.h"
#include "PauseMenu.h"
#include "PlayerInformation.h"
#include "ThreadedResource.h"
#include "LoadingState.h"
#include "LoadingScreen.h"

class BenchmarkState : public StateItem, public EventListener
{
private:
	//SceneManager m_sceneManager;
	ThreadedResource<SceneManagerLoader> m_sceneManager;
	bool m_loaded = false;

	// General UI components for the HUD
	Cursor m_mouse;

	std::shared_ptr<LoadingScreen> m_loadingScreen;

	std::unique_ptr<Button> m_leaveButton;
	std::unique_ptr<Button> m_rerunButton;
	std::unique_ptr<Button> m_showDetailsButton;

	bool m_benchmarkFinished = false;
	bool m_showDetails = false;
	
	std::unique_ptr<Text> m_resultsText;
	std::unique_ptr<Text> m_tableHeadText;
	std::unique_ptr<Text> m_gameLoopText;
	std::unique_ptr<Text> m_updateText;
	std::unique_ptr<Text> m_drawText;
	std::unique_ptr<Text> m_settingsTextLeft;
	std::unique_ptr<Text> m_settingsTextRight;
	
	std::vector<float> m_gameLoopTimes;
	std::vector<float> m_updateTimes;
	std::vector<float> m_drawTimes;
	std::vector<float> m_times;

	float m_averageFps = 0.0f;
	float m_lowFps = 0.0f;
	float m_averageUpdate = 0.0f;
	float m_lowUpdate = 0.0f;
	float m_averageDraw = 0.0f;
	float m_lowDraw = 0.0f;

	// FPS
	float m_fps = 0.0f;
	std::unique_ptr<Text> m_fpsText;

	void onEvent(const Event* e) override;
	void calculateResults();

public:
	BenchmarkState();

	void init() override;
	void destruct() override;
	void update(float dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

