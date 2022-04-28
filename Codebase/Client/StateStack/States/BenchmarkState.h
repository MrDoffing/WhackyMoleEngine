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
	bool m_inPauseMenu = false;

	bool m_showResults = false;
	std::unique_ptr<Text> m_resultsText;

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

	// Server information
	float m_fps = 0.0f;
	std::unique_ptr<Text> m_fpsText;

	void onEvent(const Event* e) override;

	void drawLoadingScreen();

public:
	BenchmarkState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

