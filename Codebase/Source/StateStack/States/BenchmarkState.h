#pragma once
#include "StateItem.h"
#include "MenuState.h"
#include "SceneManager.h"
#include "_UIWidgets.h"
#include "PauseMenu.h"
#include "PlayerInformation.h"
#include "ThreadedResource.h"

class BenchmarkState : public StateItem, public EventListener
{
private:
	//SceneManager m_sceneManager;
	ThreadedResource<SceneManagerLoader> m_sceneManager;
	bool m_loaded = false;

	// General UI components for the HUD
	Cursor m_mouse;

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

	// Loading image
	std::unique_ptr<Image> m_blackImage;
	std::unique_ptr<Image> m_waitingImage;
	std::unique_ptr<Text> m_waitingText;
	std::unique_ptr<Text> m_tipsText;
	std::vector<std::wstring> m_tipsLibrary;
	enum TipsState {
		Tips_FadeIn,
		Tips_Visible,
		Tips_FadeOut,
		Tips_Hidden
	} m_tipsState = Tips_FadeIn; // specifies state of tip
	float m_tipsTimer = 0;
	const float m_tipsFadeTime = 1.f; // time in seconds the tip fade
	const float m_tipsHiddenTime = 0.5f; // time in seconds the tip is invisible
	const float m_tipsFadeOffset = 20; // number of pixels the tip moves on fade animation

	// Animated Loading Screen Resources
	bool m_inLoadingScreen = true;
	std::unique_ptr<SVGLoader> m_svg_pickaxe;
	std::unique_ptr<SVGLoader> m_svg_mineral;
	float m_loadingScreenAnimationTimer = 0;

	// FPS
	float m_fps = 0.0f;
	std::unique_ptr<Text> m_fpsText;

	void onEvent(const Event* e) override;
	void drawLoadingScreen();
	void calculateResults();

public:
	BenchmarkState();

	void init() override;
	void destruct() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

