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
#include "LoadingScreen.h"

class PlayState : public StateItem, public EventListener
{
private:
	ThreadedResource<SceneManager> m_sceneManager;
	bool m_loaded = false;
	bool m_matchStarted = false;

	//Pause menu
	StateStack m_pauseStateStack = StateStack("PauseStates");
	std::shared_ptr<PauseMenu> m_pauseMenu;
	bool m_inPauseMenu = false;
	bool m_renderHud = true;

	// Loadingscreen
	std::shared_ptr<LoadingScreen> m_loadingScreen;

	// General UI components for the HUD
	std::shared_ptr<UIGroup> m_root; // most ui components is not child of this object!
	Cursor m_mouse;
	std::unique_ptr<Crosshair> m_crosshair;
	std::unique_ptr<JetpackUI> m_jetpackUI;

	//HUD Top left
	std::unique_ptr<Killfeed> m_killfeed;

	//HUD Top Center
	std::shared_ptr<UIGroup> m_topGroupHUD;
	std::shared_ptr<Text> m_objectiveText;
	std::unique_ptr<TimeLimitUI> m_timeLimitUI;
	float m_timeLimit;

	//HUD Top right
	std::shared_ptr<DepositInfo> m_depositInfo;
	float m_fps;
	std::unique_ptr<Text> m_fpsText;
	std::string m_protocol;
	std::unique_ptr<Text> m_protocolText;

	//HUD Bottom left
	std::unique_ptr<GameInformation> m_leaderboardUI;

	//HUD Bottom center
	std::unique_ptr<PlayerInformation> m_playerInformationUI;
	std::shared_ptr<ScannerUI> m_scannerUI;

	//HUD Bottom right
	std::shared_ptr<UIGroup> m_bottomRightGroupHUD;
	std::shared_ptr<Healthbar> m_healthBar;
	
	//Victory and defeat text/sounds
	bool m_gameWon = false;
	bool m_isWinner = false;
	float m_postMatchDelayTimer = 0.f;
	std::shared_ptr<CustomText> m_victoryText;
	std::shared_ptr<CustomText> m_defeatText;
	Sound m_victorySound;
	Sound m_defeatSound;

	// Pop up text for powerup pick up
	const float m_powerupPickUpPopupDuration = 2.f;
	float m_powerupPickUpPopupTimer = 0.f;
	std::unique_ptr<Text> m_powerUpText;
	std::shared_ptr<PowerupSlots> m_UIPowerupSlots;

	//Larry warning
	std::shared_ptr<SVGLoader> m_larryWarning;
	bool m_showLarryWarning = false;
	double m_larryWarningSize = 1.0;
	double m_larryWarningTimer = 0.0;

	// Mineral hotspot notice
	std::shared_ptr<HotspotEventNotice> m_hotspotNotice;

	// Loading Music
	Sound m_loadingMusic;

	// Loadout Quick View UI
	std::unique_ptr<LoadoutQuickViewUI> m_loadoutQuickViewUI;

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
	Sound m_respawnTimerTick;
	Sound m_respawnAlarm;

	void onEvent(const Event* e) override;

	bool m_matchLogged = false;
	void logMatchInfo(ServerToClient::ScoreboardEntry playerResults);
	void refreshLocalizedText();

	void onGameCompleted();

	// Tutorial stuff
	bool m_isTutorial = false;
	std::unique_ptr<Tutorial> m_tutorial;

	// Challenge stuff
	bool m_isChallengeMode = false;

	// Adventure stuff
	std::shared_ptr<Text> m_text_openUpgradeStation;

	bool isInMenu() const;

public:
	PlayState();
	~PlayState();

	void init() override;
	void destruct() override;
	void update(float dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

