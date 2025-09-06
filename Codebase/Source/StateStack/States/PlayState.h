#pragma once
#include "StateItem.h"
#include "StateStack.h"
#include "MenuState.h"
#include "SceneManager.h"
#include "_UIWidgets.h"
#include "Controls.h"
#include "ParticleSystem.h"
#include "PauseMenu.h"
#include "ScreenFlash.h"
#include "Killfeed.h"
#include "TimeLimitUI.h"
#include "Crosshair.h"
#include "Cooldown.h"
#include "Healthbar.h"
#include "PlayerInformation.h"
#include "GameInformation.h"
#include "HotSpotEventNotice.h"
#include "ThreadedResource.h"
#include "PowerupSlots.h"
#include "DepositInfo.h"
#include "JetpackUI.h"
#include "ScannerUI.h"
#include "LoadoutQuickViewUI.h"
#include "Tutorial/Tutorial.h"

class PlayState : public StateItem, public EventListener
{
private:
	//TEST
	std::shared_ptr<Image> HUDTest;
	//TEST

	//SceneManager m_sceneManager;
	ThreadedResource<SceneManagerLoader> m_sceneManager;
	bool m_loaded = false;
	bool m_matchStarted = false;

	// General UI components for the HUD
	Cursor m_mouse;
	std::unique_ptr<Crosshair> m_crosshair;
	std::unique_ptr<JetpackUI> m_jetpackUI;
	std::shared_ptr<ScannerUI> m_scannerUI;
	std::unique_ptr<TimeLimitUI> m_timeLimitUI;
	std::unique_ptr<GameInformation> m_leaderboardUI;
	std::unique_ptr<PlayerInformation> m_playerInformationUI;
	std::unique_ptr<Killfeed> m_killfeed;

	StateStack m_pauseStateStack = StateStack("PauseStates");
	std::shared_ptr<PauseMenu> m_pauseMenu;
	bool m_inPauseMenu = false;
	bool m_renderHud = true;

	//Victory and defeat text
	bool m_gameWon = false;
	float m_postMatchDelayTimer = 0.f;
	std::shared_ptr<CustomText> m_victoryText;
	std::shared_ptr<CustomText> m_defeatText;

	// Pop up text for powerup pick up
	const float m_powerupPickUpPopupDuration = 2.f;
	float m_powerupPickUpPopupTimer = 0.f;
	std::unique_ptr<Text> m_powerUpText;

	// Powerup slot UI
	std::shared_ptr<PowerupSlots> m_UIPowerupSlots;

	//Cooldown widgets ( not used )
	//std::shared_ptr<Cooldown> m_bombCooldown;
	//std::shared_ptr<Cooldown> m_grappleCooldown;
	//std::shared_ptr<Cooldown> m_pickaxeCooldown;
	//std::shared_ptr<Cooldown> m_scannerCooldown;
	//std::shared_ptr<Cooldown> m_scoreboardCooldown;

	//Control texts ( not used )
	//std::shared_ptr<Text> m_bombControl;
	//std::shared_ptr<Text> m_grappleControl;
	//std::shared_ptr<Text> m_scannerControl;
	//std::shared_ptr<Text> m_pickaxeControl;
	//std::shared_ptr<Text> m_scoreboardControl;

	// Controls Widgets
	class ControlWidget : public UIComponent {
	private:
		std::shared_ptr<Cooldown> m_widgetIcon;
		std::shared_ptr<Text> m_controlText;

	private:
		void draw(const D2D1::Matrix3x2F& transform) override {}
	public:
		void init(std::wstring svgIcon, Controls::ControlFunction function) {
			static std::shared_ptr<TextFormat> textControlsFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 20.0f);
			textControlsFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);

			const float2 widgetSize(50.f, 50.f);
			m_widgetIcon = std::make_shared<Cooldown>(GridPosition(float2(0, 0), widgetSize, HorAlign::Right, VerAlign::Center), svgIcon);
			m_widgetIcon->updateCooldown(0.f);

			m_controlText = std::make_shared<Text>(GridPosition(float2(), float2(200.0f, 50.0f), HorAlign::Right, VerAlign::Center), textControlsFormat, Controls::getBinding(function));
			const float textOffset = 20.f;
			m_controlText->setTranslation(float2(-widgetSize.x - textOffset, 0));

			UINode::addChild(m_widgetIcon);
			UINode::addChild(m_controlText);
		}
	};
	std::vector<std::shared_ptr<ControlWidget>> m_controlWidgets;
	std::shared_ptr<UIGroup> m_controlWidgetGroup;

	//HUD elements
	std::shared_ptr<UIGroup> m_bottomRightGroupHUD;
	std::shared_ptr<Healthbar> m_healthBar;
	std::shared_ptr<DepositInfo> m_depositInfo;

	//Larry warning
	std::shared_ptr<SVGLoader> m_larryWarning;
	bool m_showLarryWarning = false;
	double m_larryWarningSize = 1.0;
	double m_larryWarningTimer = 0.0;

	// Time limit
	std::shared_ptr<UIGroup> m_topGroupHUD;
	float m_timeLimit;

	// Objective
	std::shared_ptr<Text> m_objectiveText;

	// Loading Music
	Sound m_loadingMusic;

	// Loadout Quick View UI
	std::unique_ptr<LoadoutQuickViewUI> m_loadoutQuickViewUI;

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

	// Pop up color when player takes damage
	float m_flashCooldown = 0.0f;
	std::unique_ptr<ScreenFlash> m_damageFlash;		// The flash when you take damage
	std::unique_ptr<ScreenFlash> m_healingFlash;		// The flash when you heal
	std::unique_ptr<ScreenFlash> m_hurtFlash;		// The permanent effect when are low on HP

	// Pop up text if player is near deposit
	bool m_renderNearDeposit = false;
	std::unique_ptr<Text> m_nearDeposit;

	// Pop up text when player is dead
	bool m_playerDead = false;
	float m_respawnCooldown = 0;
	std::unique_ptr<Text> m_dead;

	// Server information
	float m_fps;
	std::unique_ptr<Text> m_fpsText;
	std::string m_protocol;
	std::unique_ptr<Text> m_protocolText;

	// Mineral hotspot notice
	std::shared_ptr<HotspotEventNotice> m_hotspotNotice;

	//Teams scoreboard
	struct TeamEntry
	{
		std::shared_ptr<Text> text;
		std::shared_ptr<PlainSquare> background;
	};

	std::vector<TeamEntry> m_scoreBoard;

	void onEvent(const Event* e) override;

	void drawLoadingScreen();

	void addControlWidget(std::wstring svgIcon, Controls::ControlFunction function);

	bool m_matchLogged = false;
	void logMatchInfo(ServerToClient::ScoreBoardEntry playerResults);

	void onGameCompleted();

	// Tutorial stuff
	bool m_isTutorial = false;
	Tutorial m_tutorial;

	// Challenge stuff
	bool m_isChallengeMode = false;

public:
	PlayState();
	~PlayState();

	void init() override;
	void destruct() override;
	void update(float dt) override;
	void createNewEntry(int i, std::wstring stats, bool header);
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

