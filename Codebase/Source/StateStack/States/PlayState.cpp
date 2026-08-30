#include "pch.h"
#include "PlayState.h"
#include "Controls.h"
#include "Profiler.h"
#include "States.h"
#include "Worm.h"
#include "MatchState.h"
#include "Localization.h"
#include "UIEvents.h"
#include "MatchMusicManager.h"
#include "Settings.h"
#include <unordered_map>
#include <algorithm>
#include "Leaderboards.h"
#include "DepositStation.h"
#include "UpgradeMenuUIState.h"

void PlayState::onEvent(const Event* e)
{
	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();

	EventID id = e->getID();
	if (DelegatePlayerHealthEvent::getEventID() == id)
	{
		const DelegatePlayerHealthEvent* v = static_cast<const DelegatePlayerHealthEvent*>(e);
		const float percentage = v->currentHealth / v->maxHealth;

		m_hurtFlash->setOpactiy(max(1.0f - percentage, 0.f));
		m_healthBar->setCurrentHealth(v->currentHealth, v->maxHealth);
	}
	else if (RenderDamageFlashEvent::getEventID() == id)
	{
		if (m_sceneManager.isLoaded() && m_sceneManager->getScene().getPlayer().getHealth() < 100.f)
		{
			const RenderDamageFlashEvent* v = static_cast<const RenderDamageFlashEvent*>(e);
			float healthFlash = -v->healthChanged / 50.f;
			healthFlash = min(healthFlash, 1.f);

			m_flashCooldown = max(m_flashCooldown, healthFlash);
			m_damageFlash->setOpactiy(m_flashCooldown);
		}
	}
	else if (HealingEvent::getEventID() == id)
	{
		const HealingEvent* v = static_cast<const HealingEvent*>(e);
		m_healingFlash->setOpactiy(1.2f - v->healthPercentage * 1.25f);
	}
	else if (DelegatePlayerInventoryEvent::getEventID() == id)
	{
		const DelegatePlayerInventoryEvent* v = static_cast<const DelegatePlayerInventoryEvent*>(e);

		std::wstring name = str2wstr(Network::getInstance()->getName());
		std::wstring inventory = std::to_wstring(v->mineralInventory);
		int displayedBank = v->mineralBank;
		if (lobbyCom.getLobbySettings().isTeams() && m_sceneManager.isLoaded()) {
			Scene& sceneRef = m_sceneManager->getScene();
			PlayerState* localPlayerState = sceneRef.getPlayer().getPlayerState();
			if (localPlayerState) {
				const int localTeamIndex = localPlayerState->getData().teamIndex;
				if (localTeamIndex >= 0) {
					const std::vector<std::shared_ptr<PlayerState>>* playerStates = sceneRef.getGameObjects<PlayerState>();
					if (playerStates) {
						displayedBank = 0;
						for (const auto& playerState : *playerStates) {
							if (playerState->getData().teamIndex == localTeamIndex)
								displayedBank += playerState->getBankScore();
						}
					}
				}
			}
		}
		std::wstring deposit = std::to_wstring(displayedBank);

		std::vector<LobbyPlayerInfo> playerInfos = lobbyCom.getLobbyPlayers();
		auto infoIter = std::find_if(playerInfos.begin(), playerInfos.end(), [](const auto& item) { return item.m_steamId == Network::getInstance()->getSteamId(); });
		Color teamColor;
		if (infoIter != playerInfos.end())
			teamColor = TeamVariables::getTeamColor(infoIter->m_playerColor);

		const int mineralsToWin = max(lobbyCom.getLobbySettings().pointsGoal - displayedBank, 0);
		m_objectiveText->setText(Localization::getWString(L"ui.common.deposit") + L" " + std::to_wstring(mineralsToWin) + L" " + Localization::getWString(L"ui.game.minerals"));
	}
	else if (PlayerNearDepositStationEvent::getEventID() == id)
	{
		if (!m_gameWon)
		{
			const PlayerNearDepositStationEvent* v = static_cast<const PlayerNearDepositStationEvent*>(e);
			m_renderNearDeposit = v->nearby;
			if (v->depositing)
				m_nearDeposit->setText(Localization::getWString(L"ui.game.depositing") + L" - " + std::to_wstring(v->depositNumber) + L"\n(" + std::to_wstring(100 * v->stationInventory / v->stationCapacity) + L"%)");
			else if (v->contested)
				m_nearDeposit->setText(Localization::getWString(L"ui.game.station_contested") + L"\n(" + std::to_wstring(100 * v->stationInventory / v->stationCapacity) + L"%)");
			else
				m_nearDeposit->setText(Localization::getWString(L"ui.game.collect_minerals_to_deposit") + L"\n(" + std::to_wstring(100 * v->stationInventory / v->stationCapacity) + L"%)");
		}
	}
	else if (PlayerDeadEvent::getEventID() == id)
	{
		const PlayerDeadEvent* v = static_cast<const PlayerDeadEvent*>(e);
		m_playerDead = v->dead;
		m_respawnCooldown = v->timer;

		if (m_playerDead)
		{
			m_respawnTimerTick.play(true);
		}
		else
		{
			m_respawnTimerTick.stop();
			m_respawnAlarm.play();
		}

		m_healingFlash->setOpactiy(0.0f);
	}
	else if (GameTimeEvent::getEventID() == id)
	{
		const GameTimeEvent* v = static_cast<const GameTimeEvent*>(e);
		m_timeLimit = v->timeLeft;
	}
	else if (FPSEvent::getEventID() == id)
	{
		const FPSEvent* v = static_cast<const FPSEvent*>(e);
		m_fps = (float)v->fps;
	}
	else if (NetworkProtocolEvent::getEventID() == id)
	{
		const NetworkProtocolEvent* v = static_cast<const NetworkProtocolEvent*>(e);
		m_protocol = v->protocol;
	}
	else if (GrapplingCooldownEvent::getEventID() == id)
	{
		const GrapplingCooldownEvent* v = static_cast<const GrapplingCooldownEvent*>(e);
		m_crosshair->updateFeedback(v->percentage);
		//if (!m_powerupEffectStateList[PowerupType::QuickGrapple].isActive())
		//	m_grappleCooldown->updateCooldown(v->percentage);
	}
	else if (GrapplingChargeEvent::getEventID() == id)
	{
		const GrapplingChargeEvent* v = static_cast<const GrapplingChargeEvent*>(e);
		//m_grappleCooldown->updateChargeFeedback(v->chargesRemaining);
		m_crosshair->setGrappleCharges(v->chargesRemaining);
	}
	else if (GrapplingReachabilityEvent::getEventID() == id)
	{
		const GrapplingReachabilityEvent* v = static_cast<const GrapplingReachabilityEvent*>(e);
		m_crosshair->showCanReachFeedback(v->reachability);
	}
	else if (JetpackChargeEvent::getEventID() == id)
	{
		const JetpackChargeEvent* v = static_cast<const JetpackChargeEvent*>(e);
		m_jetpackUI->setCharge(v->percentage);
	}
	else if (DropAmountEvent::getEventID() == id)
	{
		const DropAmountEvent* v = static_cast<const DropAmountEvent*>(e);
		m_leaderboardUI->bagChange(v->minerals, 1.0f);
	}
	else if (BombCooldownEvent::getEventID() == id)
	{
		//m_playerInformationUI
		//const BombCooldownEvent* v = static_cast<const BombCooldownEvent*>(e);
		//if (!m_powerupEffectStateList[PowerupType::Cluster].isActive())
		//	m_bombCooldown->updateCooldown(v->percentage);
	}
	else if (RenderHitMarkerEvent::getEventID() == id)
	{
		const RenderHitMarkerEvent* v = static_cast<const RenderHitMarkerEvent*>(e);
		m_crosshair->setCrosshairType(v->weapontype);
		m_crosshair->resetHitmarker();

	}
	else if (UpdateKillfeedEvent::getEventID() == id)
	{
		const UpdateKillfeedEvent* v = static_cast<const UpdateKillfeedEvent*>(e);
		const auto& playerStates = *m_sceneManager->getScene().getGameObjects<PlayerState>();

		const auto victimIter = std::ranges::find(playerStates, v->victimId, &PlayerState::getClientId);
		const auto killerIter = std::ranges::find(playerStates, v->killerId, &PlayerState::getClientId);
		if (victimIter == playerStates.end())
		{
			ErrorLogger::logError("Could not find player id");
			return;
		}
		const auto& victimData = (*victimIter)->getData();
		PlayerData killerData; // use default data if no killer
		if (killerIter != playerStates.end())
			killerData = (*killerIter)->getData();

		Killfeed::KillFeedInput input;
		input.murderName = killerData.name;
		if (v->weapon == NetShared::DamageType::Bug)
			input.murderName = L"";

		input.murderColor = Color{ killerData.teamColor, 1.f };
		std::array<std::wstring, 4> tools = { L"pickaxe.svg", L"bomb.svg", L"bugkill.svg" , L"None" }; // temp. pickaxe and bomb could (probably) be replaced with specific tool
		input.weaponImageFile = tools.at(v->weapon);

		input.victimName = victimData.name;
		input.victimColor = Color{ victimData.teamColor, 1.f };

		// Find out who player is to specially color their killfeed
		const auto& player = m_sceneManager->getScene().getPlayer();
		UpdateKillfeedEvent::WhoIsPlayer who{ UpdateKillfeedEvent::WhoIsPlayer::None };

		if (victimData.clientId == player.getClientId() && killerData.clientId == player.getClientId())
			who = UpdateKillfeedEvent::WhoIsPlayer::Both;
		else if (victimData.clientId == player.getClientId())
			who = UpdateKillfeedEvent::WhoIsPlayer::Victim;
		else if (killerData.clientId == player.getClientId())
			who = UpdateKillfeedEvent::WhoIsPlayer::Murderer;

		input.isPlayer = who;
		m_killfeed->addKill(input);
	}
	else if (Event_PowerupActivated::getEventID() == id) {
		const Event_PowerupActivated* data = static_cast<const Event_PowerupActivated*>(e);
		bool isLocalClient = (data->clientId == Network::getInstance()->getClientId());
		if (isLocalClient) {
			PowerupType type = (PowerupType)data->type;
			m_UIPowerupSlots->popPowerup();
		}
	}
	else if (Event_PickedUpPowerup::getEventID() == id) {
		const Event_PickedUpPowerup* data = static_cast<const Event_PickedUpPowerup*>(e);
		bool isLocalClient = (data->clientId == Network::getInstance()->getClientId());
		if (isLocalClient) {
			PowerupType type = (PowerupType)data->type;
			switch (type)
			{
			case Nuke:
				m_powerUpText->setText(Localization::getWString(L"ui.game.nuclear_bomb_picked_up"));
				break;
			case Drill:
				m_powerUpText->setText(Localization::getWString(L"ui.game.drill_rocket_launcher_picked_up"));
				break;
			case Magnet:
				m_powerUpText->setText(Localization::getWString(L"ui.game.mineral_magnet_picked_up"));
				break;
			}
			m_powerupPickUpPopupTimer = m_powerupPickUpPopupDuration; // reset timer

			m_UIPowerupSlots->pushPowerup(type);
		}
	}
	else if (BenchmarkEvent::getEventID() == id)
	{
		pop_one(false);
	}
	else if (GameOverEvent::getEventID() == id)
	{
		m_gameWon = true;
		m_postMatchDelayTimer = 10.f;

		m_respawnTimerTick.stop();
		AudioController::getInstance()->quickPlay("match_end_signal");

		//Evaluate if local player is winner
		const auto& playerEntries = MatchState::getScoreboardEntries(m_sceneManager->getScene());
		const bool isFirstPlaceLocalPlayer = (playerEntries.front().id == Network::getInstance()->getClientId());
		m_isWinner = isFirstPlaceLocalPlayer;

		// Display victory/defeat
		m_victoryText->setVisibility(m_isWinner);
		m_defeatText->setVisibility(!m_isWinner);

		//Log match info to file
		if (!m_matchLogged) {
			ClientID localId = Network::getInstance()->getClientId();
			auto iterEntry = std::find_if(playerEntries.begin(), playerEntries.end(), [&localId](const auto& entry) {return entry.id == localId; });
			if (iterEntry != playerEntries.end())
				logMatchInfo(*iterEntry);
		}
	}
	else if (SupplyLoadoutQuickViewEvent::getEventID() == id) {
		const SupplyLoadoutQuickViewEvent* data = static_cast<const SupplyLoadoutQuickViewEvent*>(e);
		m_loadoutQuickViewUI->setInfo(*data);
	}
	else if (StartMatchEvent::getEventID() == id) {
		m_matchStarted = true;
		m_matchLogged = false;
	}
	else if (LocalizationChangedEvent::getEventID() == id)
	{
		refreshLocalizedText();
	}
}

void PlayState::logMatchInfo(ServerToClient::ScoreboardEntry playerResults)
{
	std::ofstream file("matchLog.txt", std::ios_base::app);
	if (file.is_open())
	{
		time_t timestamp;
		time(&timestamp);
		file << ctime(&timestamp);

		file << "Name: " << Network::getInstance()->getName();
		file << "\nBank score: " << std::to_string(playerResults.bankedScore);
		file << "\nInventory score: " << std::to_string(playerResults.inventoryScore);
		file << "\nKills: " << std::to_string(playerResults.kills);
		file << "\nDeaths: " << std::to_string(playerResults.deaths);

		PlayerLoadoutInfo loadout = Network::getInstance()->getPlayerLoadoutInfo();
		file << "\n";
		switch (loadout.m_explosionToolType)
		{
		case ExplosionToolType::Dynamite:
			file << "Explosion tool: Dynamite";
			break;
		case ExplosionToolType::RocketLauncher:
			file << "Explosion tool: Rocket";
			break;
		case ExplosionToolType::DetonableSticky:
			file << "Explosion tool: Detonable";
			break;
		case ExplosionToolType::MagneticBomb:
			file << "Explosion tool: Magnetic";
			break;
		}
		file << "\n";
		switch (loadout.m_meleeToolType)
		{
		case MeleeToolType::Pickaxe:
			file << "Melee tool: Pickaxe";
			break;
		case MeleeToolType::Shovel:
			file << "Melee tool: Shovel";
			break;
		case MeleeToolType::Drill:
			file << "Melee tool: Drill";
			break;
		}
		file << "\n";
		switch (loadout.m_movementToolType)
		{
		case MovementToolType::Grapple:
			file << "Movement tool: Grapple";
			break;
		case MovementToolType::Jetpack:
			file << "Movement tool: Jetpack";
			break;
		case MovementToolType::RocketJump:
			file << "Movement tool: RocketJump";
			break;
		}
		file << "\n--------------------------------------------------------\n";
		file.close();

		m_matchLogged = true;
	}
	else
	{
		ErrorLogger::logWarning("Failed to open match log file");
	}
}

void PlayState::onGameCompleted()
{
	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();

	AudioController::getInstance()->flush(SoundType::Effect);

	GameCompletedEvent ev;
	ev.dispatch();

	if (m_isTutorial)
	{
		pop_one(false);
		lobbyManager.leaveMatchLobby();
		Network::getInstance()->getStatsManager().earnAchievement(StatsManager::Achievement::completed_tutorial);
		Network::getInstance()->getStatsManager().uploadStats(); // upload and give player notification
	}
	else {
		if (m_isChallengeMode) {
			lobbyManager.leaveMatchLobby(); // need to leave lobby, otherwise challenge mode will be reentered.
			{ // Upload score
				const ServerToClient::Scoreboard& scoreboard = Network::getInstance()->m_postMatchScoreboard.m_scoreboard;
				auto entryIter = std::find_if(scoreboard.playerEntries.begin(), scoreboard.playerEntries.end(), [](const auto& item) { return item.id == Network::getInstance()->getClientId(); });
				if (entryIter != scoreboard.playerEntries.end()) {
					const ServerToClient::ScoreboardEntry& entry = *entryIter;
					const std::vector<int32> scoreDetails = LeaderboardCollectionTimeTrial::ToScoreDetails(entry.loadout.m_meleeToolType, entry.loadout.m_explosionToolType, entry.loadout.m_movementToolType, entry.loadout.m_scannerToolType);
					MeleeToolType meleeTool;
					ExplosionToolType explosionTool;
					MovementToolType movementToolType;
					ScannerToolType scannerToolType;
					LeaderboardCollectionTimeTrial::FromScoreDetails(scoreDetails, meleeTool, explosionTool, movementToolType, scannerToolType);
					Network::getInstance()->getLeaderboardManager().uploadScore(LeaderboardCollectionTimeTrial::Identifier, entry.bankedScore, false, scoreDetails);
				}
			}
		}

		push<PostMatchScoreState>();

		if (m_isWinner)
		{
			m_victorySound.play();
			m_victorySound.fadeIn(3.0f);
		}
		else
			m_defeatSound.play();

		// handle won/lost match user stats upload
		if (!Network::getInstance()->m_postMatchScoreboard.m_scoreboard.playerEntries.empty()) {
			const bool isLocalPlayerWinner = Network::getInstance()->m_postMatchScoreboard.m_scoreboard.playerEntries.front().id == Network::getInstance()->getClientId();
			if (isLocalPlayerWinner)
				Network::getInstance()->getStatsManager().userStat_wonMatch();
			else
				Network::getInstance()->getStatsManager().userStat_lostMatch();
		}
	}
	// upload all stats collected during match
	Network::getInstance()->getStatsManager().uploadStats();
}

void PlayState::refreshLocalizedText()
{
	float2 screenSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	if (m_victoryText)
	{
		m_victoryText->setText(Localization::getWString(L"ui.game.victory"));
		m_victoryText->init();
		m_victoryText->setTranslation(float2((screenSize.x * 0.5f) - (m_victoryText->getTextMesurement().x * 0.5f), 150.0f + m_victoryText->getTextMesurement().y));
	}

	if (m_defeatText)
	{
		m_defeatText->setText(Localization::getWString(L"ui.game.defeat"));
		m_defeatText->init();
		m_defeatText->setTranslation(float2((screenSize.x * 0.5f) - (m_defeatText->getTextMesurement().x * 0.5f), 150.0f + m_defeatText->getTextMesurement().y));
	}

	if (m_hotspotNotice)
	{
		m_hotspotNotice->setText(Localization::getWString(L"ui.game.hotspot_spawned"));
	}

	if (m_objectiveText)
	{
		m_objectiveText->setText(Localization::getWString(L"ui.game.collect_minerals_to_deposit"));
	}

	if (m_nearDeposit)
	{
		m_nearDeposit->setText(Localization::getWString(L"ui.game.collect_minerals_to_deposit"));
	}

	if (m_dead)
	{
		m_dead->setText(Localization::getWString(L"ui.game.you_are_dead"));
	}

	if (m_protocolText)
	{
		m_protocolText->setText(Localization::getWString(L"ui.game.protocol"));
	}

	if (m_tutorial)
	{
		m_tutorial->reloadLocalization();
	}
}

bool PlayState::isInMenu() const
{
	return !m_pauseStateStack.isEmpty();
}

PlayState::PlayState() : StateItem("PlayState")
{
	EventListener::attach<DelegatePlayerHealthEvent>();
	EventListener::attach<DelegatePlayerInventoryEvent>();
	EventListener::attach<PlayerNearDepositStationEvent>();
	EventListener::attach<GrapplingCooldownEvent>();
	EventListener::attach<GrapplingChargeEvent>();
	EventListener::attach<GrapplingReachabilityEvent>();
	EventListener::attach<JetpackChargeEvent>();
	EventListener::attach<BombCooldownEvent>();
	EventListener::attach<PlayerDeadEvent>();
	EventListener::attach<GameTimeEvent>();
	EventListener::attach<FPSEvent>();
	EventListener::attach<NetworkProtocolEvent>();
	EventListener::attach<DropAmountEvent>();
	EventListener::attach<RenderDamageFlashEvent>();
	EventListener::attach<HealingEvent>();
	EventListener::attach<RenderHitMarkerEvent>();
	EventListener::attach<UpdateKillfeedEvent>();
	EventListener::attach<Event_PowerupActivated>();
	EventListener::attach<Event_PickedUpPowerup>();
	EventListener::attach<BenchmarkEvent>();
	EventListener::attach<GameOverEvent>();
	EventListener::attach<SupplyLoadoutQuickViewEvent>();
	EventListener::attach<StartMatchEvent>();
	EventListener::attach<LocalizationChangedEvent>();

	float2 screenSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	m_root = std::make_shared<UIGroup>();
	m_root->setIsRootParent(true);

	// UI
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);
	std::shared_ptr<TextFormat> textBodyFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 20.0f);
	std::shared_ptr<TextFormat> textDeadMessage = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);

	std::shared_ptr<TextFormat> textTimeLimit = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 40.0f);
	std::shared_ptr<TextFormat> textLoading = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);
	std::shared_ptr<TextFormat> textObjective = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 18.0f);
	std::shared_ptr<TextFormat> textTips = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);

	std::shared_ptr<TextFormat> textIconFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);

	std::shared_ptr<TextFormat> textFPS = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 20.0f);
	std::shared_ptr<TextFormat> textNetworkProtocol = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 20.0f);
	std::shared_ptr<TextFormat> textHotspotSpawnNotice = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 40.0f);
	std::shared_ptr<TextFormat> textPowerupPickup = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);
	std::shared_ptr<TextFormat> textControlsFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 20.0f);

	textIconFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	textBodyFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	textDeadMessage->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	textTimeLimit->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	textLoading->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	textTips->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	textObjective->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	textFPS->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	textNetworkProtocol->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	textHotspotSpawnNotice->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	textControlsFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);

	//Victory and Defeat
	m_victoryText = std::make_shared<CustomText>(UIPosition(float2(0.0f, 0.0f), float2(500.0f, 318.0f), HorAlign::Center, VerAlign::Center),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General(),
			150.0f,
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getWString(L"ui.game.victory"),
		CustomText::textStyle::Victory
	);
	m_victoryText->init();
	m_victoryText->setDynamicScaling(true);
	m_victoryText->setIsRootParent();
	m_victoryText->setTranslation(float2((screenSize.x * 0.5f) - (m_victoryText->getTextMesurement().x * 0.5f), 150.0f + m_victoryText->getTextMesurement().y));

	m_defeatText = std::make_shared<CustomText>(UIPosition(float2(0.0f, 0.0f), float2(500.0f, 318.0f), HorAlign::Center, VerAlign::Center),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General(),
			150.0f,
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getWString(L"ui.game.defeat"),
		CustomText::textStyle::Defeat
	);
	m_defeatText->init();
	m_defeatText->setDynamicScaling(true);
	m_defeatText->setIsRootParent();
	m_defeatText->setTranslation(float2((screenSize.x * 0.5f) - (m_defeatText->getTextMesurement().x * 0.5f), 150.0f + m_defeatText->getTextMesurement().y));

	m_victorySound.setSound("match_win");
	m_victorySound.setEffects(false);
	m_victorySound.setVolume(0.3f);
	m_defeatSound.setSound("match_loss");
	m_defeatSound.setEffects(false);

	// Crosshair
	m_crosshair = std::make_unique<Crosshair>();
	m_crosshair->setTranslation(screenSize / 2.f);
	m_crosshair->setDynamicScaling(true);
	m_crosshair->setIsRootParent(true);

	// Pause Menu
	m_pauseMenu = std::make_shared<PauseMenu>();

	// Bottom right corner of the HUD
	m_bottomRightGroupHUD = std::make_unique<UIGroup>();
	m_bottomRightGroupHUD->setTranslation(screenSize * float2(1920.f - 25.f, 1080.f - 60.f) / float2(1920.f, 1080.f));
	m_bottomRightGroupHUD->setDynamicScaling(true);
	m_bottomRightGroupHUD->setIsRootParent(true);

	m_healthBar = std::make_shared<Healthbar>(UIPosition(float2(0, 0), float2(250.0f, 30.0f), HorAlign::Right, VerAlign::Center), 100.0f);
	m_healthBar->setSkew(0.0f, 5.0f);
	m_bottomRightGroupHUD->addChild(m_healthBar);

	// UI Powerup Slots
	m_UIPowerupSlots = std::make_shared<PowerupSlots>();
	m_UIPowerupSlots->setTranslation(-405.f, -15.f);
	m_bottomRightGroupHUD->addChild(m_UIPowerupSlots);
	//m_UIPowerupSlots->setSkew(float2(0.f, 5.f));

	// Texts describing controls
	constexpr float2 testStep = float2(-50 - 20, 0);

	// Leaderboard at the bottom left corner of the HUD
	m_leaderboardUI = std::make_unique<GameInformation>();
	m_leaderboardUI->setTranslation(20.0f, screenSize.y - 20.0f);
	m_leaderboardUI->setIsRootParent(true);

	// Top of the HUD
	m_timeLimitUI = std::make_unique<TimeLimitUI>();
	m_timeLimitUI->setTranslation(screenSize.x / 2, 0.f);
	m_timeLimitUI->setScale(0.8f);
	m_timeLimitUI->setDynamicScaling(true);
	m_timeLimitUI->setIsRootParent(true);

	m_topGroupHUD = std::make_shared<UIGroup>();
	m_topGroupHUD->setTranslation(screenSize.x / 2.f, 0.f);
	m_topGroupHUD->setDynamicScaling(true);
	m_topGroupHUD->setIsRootParent(true);

	m_hotspotNotice = std::make_shared<HotspotEventNotice>(UIPosition(float2(0.f, 7.f * 24.f), float2(800.0f, 80.0f), HorAlign::Center, VerAlign::Top), textHotspotSpawnNotice, Localization::getWString(L"ui.game.hotspot_spawned"));
	m_topGroupHUD->addChild(m_hotspotNotice);
	m_objectiveText = std::make_shared<Text>(UIPosition(float2(0.f, 125.0f), float2(250.0f, 50.0f), HorAlign::Center, VerAlign::Top), textObjective, L"<UNSET>");
	m_topGroupHUD->addChild(m_objectiveText);
	m_larryWarning = std::make_shared<SVGLoader>(UIPosition(float2(0.f, 250.f), float2(80.0f, 80.0f), HorAlign::Center, VerAlign::Center), L"LarryWarning.svg");
	//m_topGroupHUD->addChild(m_larryWarning); // Larry warning is disabled for now
	m_depositInfo = std::make_shared<DepositInfo>();
	m_depositInfo->setTranslation(200.f, 30.f);
	m_topGroupHUD->addChild(m_depositInfo);


	// Botton of the HUD
	m_playerInformationUI = std::make_unique<PlayerInformation>();
	m_playerInformationUI->setTranslation(screenSize.x / 2.0f, screenSize.y - 100.f);
	m_playerInformationUI->setScale(0.85f);
	m_playerInformationUI->setDynamicScaling(true);
	m_playerInformationUI->setIsRootParent(true);

	m_powerUpText = std::make_unique<Text>(UIPosition(float2(screenSize.x * 0.5f, screenSize.y - 100.f), float2(500.0f, 50.0f), HorAlign::Center, VerAlign::Bottom), textPowerupPickup, L":");
	m_powerUpText->setDynamicScaling(true);
	m_powerUpText->setIsRootParent(true);

	// Top left of the HUD, currently server information
	m_fpsText = std::make_unique<Text>(UIPosition(float2(0.0f, 0.0f), float2(150.0f, 80.0f), HorAlign::Left, VerAlign::Top), textFPS, L"FPS");
	m_fpsText->setDynamicScaling(true);
	m_fpsText->setIsRootParent(true);
	//m_fpsText->setColor(0xd5e04b, 1.0f);
	m_protocolText = std::make_unique<Text>(UIPosition(float2(0.0f, 20.0f), float2(150.0f, 80.0f), HorAlign::Left, VerAlign::Top), textNetworkProtocol, Localization::getWString(L"ui.game.protocol"));
	m_protocolText->setDynamicScaling(true);
	m_protocolText->setIsRootParent(true);
	//m_protocolText->setColor(0xd5e04b, 1.0f);
	m_killfeed = std::make_unique<Killfeed>(UIPosition(float2(), float2(450.0f, 80.0f), HorAlign::Right, VerAlign::Top));
	m_killfeed->setTranslation(screenSize.x, 0.f);
	m_killfeed->setDynamicScaling(true);
	m_killfeed->setIsRootParent(true);

	// Event text at the center
	m_nearDeposit = std::make_unique<Text>(UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.25f), float2(300.0f, 50.0f), HorAlign::Center, VerAlign::Top), textBodyFormat, Localization::getWString(L"ui.game.collect_minerals_to_deposit"));
	m_nearDeposit->setDynamicScaling(true);
	m_nearDeposit->setIsRootParent(true);
	m_dead = std::make_unique<Text>(UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.25f), float2(300.0f, 50.0f), HorAlign::Center, VerAlign::Top), textDeadMessage, Localization::getWString(L"ui.game.you_are_dead"));
	m_dead->setDynamicScaling(true);
	m_dead->setIsRootParent(true);

	//Loading screen when waiting on players
	m_loadingScreen = std::make_shared<LoadingScreen>();
	m_loadingScreen->setIsRootParent();

	// the various screen flashes
	m_hurtFlash = std::make_unique<ScreenFlash>(ScreenFlash::Hurt);
	m_healingFlash = std::make_unique<ScreenFlash>(ScreenFlash::Healing);
	m_damageFlash = std::make_unique<ScreenFlash>(ScreenFlash::Damage);
	m_hurtFlash->setIsRootParent(true);
	m_healingFlash->setIsRootParent(true);
	m_damageFlash->setIsRootParent(true);
	m_hurtFlash->setVisibility(false);
	m_healingFlash->setVisibility(false);
	m_damageFlash->setVisibility(false);

	// Music
	m_loadingMusic.setSound("LoadingScreenMusic", SoundType::Music);
	m_loadingMusic.setEffects(false);

	// Sound
	m_respawnTimerTick.setSound("respawn_timer_ticking");
	m_respawnTimerTick.setEffects(false);
	m_respawnAlarm.setSound("respawn_bell");
	m_respawnAlarm.setEffects(false);

	{ // jetpack UI
		m_jetpackUI = std::make_unique<JetpackUI>();
		m_jetpackUI->setTranslation(float2(screenSize.x / 4.f, screenSize.y / 2.f));
		m_jetpackUI->setDynamicScaling(true);
		m_jetpackUI->setIsRootParent(true);
	}
	{ // scanner UI
		m_scannerUI = std::make_shared<ScannerUI>();
		m_playerInformationUI->addChild(m_scannerUI);
	}
	{ // Loadout Quick View UI
		m_loadoutQuickViewUI = std::make_unique<LoadoutQuickViewUI>(UIPosition(float2(0, 0), screenSize, HorAlign::Left, VerAlign::Top));
		m_loadoutQuickViewUI->setDynamicScaling(true);
		m_loadoutQuickViewUI->setIsRootParent(true);
	}

	m_text_openUpgradeStation = std::make_unique<Text>(UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.2f), float2(300.0f, 50.0f), HorAlign::Center, VerAlign::Top), textBodyFormat, Localization::getWString(L"ui.adventure.open_upgrade_station"));
	m_text_openUpgradeStation->setVisibility(false);
	m_root->addChild(m_text_openUpgradeStation);

	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	const GameModeType gamemode = lobbyManager.getLobby().getLobbySettings().gamemode;
	if (gamemode == GameModeType::Adventure)
		m_sceneManager.load([](SceneManager& sm) { sm.createAdventure(); });
	else
		m_sceneManager.load([](SceneManager& sm) { sm.createCave(); });
}

PlayState::~PlayState()
{
}

void PlayState::init()
{
	m_loadingMusic.play(true);
	m_loadingMusic.fadeIn(2.0f);

	m_gameWon = false;

	// Tutorial init
	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	if (lobbyManager.getType() == LobbyMatchType::Tutorial)
	{
		m_isTutorial = true;
		m_tutorial = std::make_unique<Tutorial>();
		m_tutorial->setIsRootParent(true);
	}
	if (lobbyManager.getType() == LobbyMatchType::ChallengeMode)
	{
		m_isChallengeMode = true;
	}
}

void PlayState::destruct()
{
	Network::getInstance()->getStatsManager().uploadStats(); // upload all stats collected during match
	Network::getInstance()->networkShutdown();
}

void PlayState::update(float dt)
{
	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();

	if (m_sceneManager.isLoaded())
	{
		Scene& scene = m_sceneManager->getScene();

		// Handle disconnect
		if (Network::getInstance()->getGameConnectionType() == GameConnectionType::Offline) {
			const bool ignoreGroupLogic = true; // shall not leave group lobby
			Network::getInstance()->getLobbyManager().leaveMatchLobby(ignoreGroupLogic);

			NotificationEvent ev;
			ev.title = Localization::getWString(L"ui.game.disconnected_title");
			ev.message = Localization::getWString(L"ui.game.disconnected_message");
			ev.type = NotificationEvent::NotificationType::Error;
			ev.dispatch();

			pop_one(false);
			AudioController::getInstance()->flush(SoundType::Effect);
			return; // Must exit func as will crash due to Lobby reset.
		}

		m_pauseStateStack.update(dt);
		if (m_inPauseMenu)
		{
			m_pauseMenu->update();

			if (m_pauseMenu->settingsButtonPressed())
			{
				m_pauseStateStack.push<SettingsUIState>();
			}

			if (m_pauseMenu->backButtonPressed())
			{
				Network::getInstance()->getLobbyManager().leaveMatchLobby();
				pop_one(false);
				AudioController::getInstance()->flush(SoundType::Effect);
				return; // Must exit func as will crash due to Lobby reset
			}
		}

		// check if done loading scene this frame
		if (!m_loaded)
		{
			m_loaded = true;
			//m_waitingText->setText(Localization::getWString(L"ui.game.waiting_for_players"));
			Network::getInstance()->doneLoadingMap();
		}

		//m_bombControl->setText(Controls::getBinding(Controls::PRIMARY_SPECIAL));
		//m_grappleControl->setText(Controls::getBinding(Controls::MOVEMENT));
		//m_scannerControl->setText(Controls::getBinding(Controls::SCANNER));
		//m_pickaxeControl->setText(Controls::getBinding(Controls::PRIMARY));
		//m_scoreboardControl->setText(Controls::getBinding(Controls::SCOREBOARD));

		if (Controls::controlPressed(Controls::PAUSE) && m_pauseStateStack.isEmpty())
			m_inPauseMenu = !m_inPauseMenu;

		{ // handle upgrade menu open logic
			const std::vector<std::shared_ptr<DepositStation>>& stations = *scene.getGameObjects<DepositStation>();
			if (!stations.empty()) {
				const float upgradeRange = 1.f;
				const bool inRangeOfUpgradeStation = (float3::Distance(scene.getPlayer().getPosition(), stations[0]->getPosition()) < upgradeRange);
				if (inRangeOfUpgradeStation && Controls::controlPressed(Controls::INTERACT)) {
					m_pauseStateStack.push<UpgradeMenuUIState>();
				}
				m_text_openUpgradeStation->setVisibility(inRangeOfUpgradeStation);
			}
		}

#if DEV_MODE
		if (IO::get()->keyPressed(DirectX::Keyboard::H))
			m_renderHud = !m_renderHud;
#endif

		if (!isInMenu()) {
			if (m_inPauseMenu)
				IO::get()->setMouseModeAbsolute();
			else
				IO::get()->setMouseModeRelative();
		}

#if DEV_MODE
		if (IO::keyPressed(DirectX::Keyboard::Keys::Back))
		{
			Network::getInstance()->getLobbyManager().leaveMatchLobby();
			pop_one(false);
			AudioController::getInstance()->flush(SoundType::Effect);
			return; // Must exit func as will crash due to Lobby reset
		}
#endif

		if (m_matchStarted) //If we are online only run if we have started a match, if not, then hop-and-play
		{
			if (m_loadingScreen->isVisible())
			{
				// disable loading screen
				m_loadingScreen->setVisibility(false);
				IO::get()->setMouseModeRelative();
				m_loadingMusic.fadeOut(1.0f);
			}

			Profiler::start("SceneManager");
			m_sceneManager->update(dt);
			Profiler::stop();
		}

		const bool isTeams = lobbyCom.getLobbySettings().isTeams();

		Profiler::start("Update leaderboard");
		const std::vector<ServerToClient::ScoreboardEntry> scoreboardEntries = MatchState::getScoreboardEntries(scene);

		const std::vector<LobbyTeamInfo> lobbyTeams = lobbyCom.getLobbyTeams();
		//If somemone has left the game, clear entries for a clean update
		if (m_leaderboardUI->getSize() > scoreboardEntries.size()) {
			m_leaderboardUI->clearEntries();
		}

		std::unordered_map<int, int> teamDeposits;
		std::vector<ServerToClient::ScoreboardEntry> orderedEntries = scoreboardEntries;
		if (isTeams) {
			for (const auto& entry : scoreboardEntries)
			{
				if (entry.teamIndex >= 0)
					teamDeposits[entry.teamIndex] += entry.bankedScore;
			}

			std::sort(orderedEntries.begin(), orderedEntries.end(), [&](const ServerToClient::ScoreboardEntry& a, const ServerToClient::ScoreboardEntry& b)
				{
					const int teamDepositA = (a.teamIndex >= 0) ? teamDeposits[a.teamIndex] : a.bankedScore;
					const int teamDepositB = (b.teamIndex >= 0) ? teamDeposits[b.teamIndex] : b.bankedScore;
					if (teamDepositA != teamDepositB)
						return teamDepositA > teamDepositB;
					if (a.teamIndex == b.teamIndex)
					{
						if (a.inventoryScore != b.inventoryScore)
							return a.inventoryScore > b.inventoryScore;
						return a.bankedScore > b.bankedScore;
					}
					if (a.bankedScore != b.bankedScore)
						return a.bankedScore > b.bankedScore;
					return a.inventoryScore > b.inventoryScore;
				});
		}
		else
		{
			std::sort(orderedEntries.begin(), orderedEntries.end(), [](const ServerToClient::ScoreboardEntry& a, const ServerToClient::ScoreboardEntry& b)
				{
					if (a.bankedScore != b.bankedScore)
						return a.bankedScore > b.bankedScore;
					return a.inventoryScore > b.inventoryScore;
				});
		}

		for (int i = 0; i < orderedEntries.size(); i++)
		{
			const ServerToClient::ScoreboardEntry& entry = orderedEntries[i];
			ClientID id = entry.id;
			int leaderboardPosition = i;
			std::wstring name = entry.playerName;
			int inventory = entry.inventoryScore;
			int deposit = entry.bankedScore;
			if (isTeams && entry.teamIndex >= 0)
			{
				auto teamIt = teamDeposits.find(entry.teamIndex);
				if (teamIt != teamDeposits.end())
					deposit = teamIt->second;
			}
			Color color = TeamVariables::getTeamColor(
				(entry.teamIndex >= 0 && entry.teamIndex < static_cast<int>(lobbyTeams.size()))
				? lobbyTeams[entry.teamIndex].m_teamColor
				: TeamVariables::ColorType::Grey);
			int ping = (int)std::ceil(entry.ping);

			if (m_leaderboardUI->getSize() < orderedEntries.size()) {
				m_leaderboardUI->createPlayerEntry();
			}
			m_leaderboardUI->updateLeaderboard(i, id, leaderboardPosition, name, inventory, deposit, color.m_color, ping);
		}
		m_leaderboardUI->update(dt);
		Profiler::stop();

		// Should the damage flash be rendered
		if (m_flashCooldown >= 0.0f)
		{
			m_flashCooldown -= dt;
			m_damageFlash->setOpactiy(m_flashCooldown);
		}

		//Larry warning
		if (m_sceneManager->getScene().getPlayer().getBagScore() >= MINERAL_AGGRO_COUNT && lobbyCom.getLobbySettings().wormCount > 0)
		{
			m_larryWarningTimer += dt;

			if (m_larryWarningTimer < 10.0)
				m_showLarryWarning = true;
			else if (m_larryWarningTimer < 20.0)
				m_showLarryWarning = false;
			else
				m_larryWarningTimer = 0.0;

			m_larryWarningSize += 8.0 * dt;
			m_larryWarning->setScale(1.0f + 0.1f * (float)sin(m_larryWarningSize));
		}
		else
		{
			m_showLarryWarning = false;
			m_larryWarningTimer = 0.0;
		}

		// Update UI animation and feedback
		m_playerInformationUI->updatePlayerInformation(dt);
		m_damageFlash->updateFlashAnimation(dt);
		m_healingFlash->updateFlashAnimation(dt);
		m_hurtFlash->updateFlashAnimation(dt);
		m_crosshair->updateHitmarker(dt);
		m_crosshair->updateCrosshair(dt);
		m_hotspotNotice->update(dt);
		m_depositInfo->update(dt);
		m_killfeed->updateKillfeed(dt);
		m_healthBar->updateAnimation(dt);
		m_jetpackUI->update(dt);
		m_scannerUI->update(dt);
		m_scannerUI->setCharge(
			1.f - scene.m_mc->getScannerCooldown(),	// charge
			scene.m_mc->isScannerActive(),				// isActive
			scene.m_mc->isWaitingForScannerCooldown());// waiting for full charge
		m_respawnCooldown -= dt;

		// update powerup pickup popup timer
		m_powerupPickUpPopupTimer = max(m_powerupPickUpPopupTimer - dt, 0);

		// Loadout Quick View
		if (Controls::controlPressed(Controls::CONTROLS_OVERVIEW) && !m_inPauseMenu)
			m_loadoutQuickViewUI->activate();
		m_loadoutQuickViewUI->update(dt);

		// Tutorial update
		if (m_isTutorial) {
			m_tutorial->update(dt);
			m_UIPowerupSlots->setVisibility(false);
			m_fpsText->setVisibility(false);
			m_protocolText->setVisibility(false);
		}
		else {
			m_UIPowerupSlots->setVisibility(true);
			m_fpsText->setVisibility(Settings::getShowFpsText());
			m_protocolText->setVisibility(Settings::getShowFpsText());
		}

		if (m_gameWon)
		{
			m_postMatchDelayTimer -= dt;

			if (m_postMatchDelayTimer <= 0)
			{
				onGameCompleted();
			}
		}
	}

	// update loading screen
	if (m_loadingScreen->isVisible())
	{
		m_loadingScreen->update(dt);
	}
}

void PlayState::draw()
{
	if (m_sceneManager.isLoaded() && !m_loadingScreen->isVisible())
		m_sceneManager->draw();

	if (!m_pauseStateStack.isEmpty())
		m_pauseStateStack.draw();
}

void PlayState::drawUI()
{
	if (!m_pauseStateStack.isEmpty()) {
		m_pauseStateStack.drawUI();
		return;
	}

	Profiler::start("Begin 2D Draw");
	Graphics2D::BeginDraw();
	Profiler::stop();

	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();

	if (m_loadingScreen->isVisible())
	{
		m_loadingScreen->render();
	}
	else if (m_sceneManager.isLoaded())
	{
		if (!m_gameWon)
		{
			if (m_matchStarted && m_renderHud)
			{
				Profiler::start("SceneManager");
				m_sceneManager->drawUI();
				Profiler::stop();

				m_root->render();

				Profiler::start("Damage Effect");
				m_hurtFlash->render();
				m_damageFlash->render();
				m_healingFlash->render();
				Profiler::stop();

				Profiler::start("Bottom right ui");
				m_bottomRightGroupHUD->render();
				Profiler::stop();

				Profiler::start("Leaderboard");
				m_leaderboardUI->render();
				Profiler::stop();

				Profiler::start("PlayerInformation");
				m_playerInformationUI->render();
				Profiler::stop();

				Profiler::start("Jetpack UI");
				m_jetpackUI->render();
				Profiler::stop();

				m_killfeed->render();

				if (m_playerDead)
				{
					int timer = (int)std::ceil(m_respawnCooldown);
					std::wstring message = Localization::getWString(L"ui.game.you_are_dead") + L" \n " + Localization::getWString(L"ui.game.respawning_in") + L" " + std::to_wstring((int)std::ceil(timer));
					m_dead->setText(message);
					m_dead->render();
				}

				if (m_powerupPickUpPopupTimer > 0.f)
					m_powerUpText->render();

				if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE)
				{
					if (m_renderNearDeposit)
					{
						m_nearDeposit->render();
					}
				}

				if (!m_isTutorial)
				{
					m_larryWarning->setVisibility(m_showLarryWarning);

					m_timeLimitUI->calculateTimeLimit((int)std::ceil(m_timeLimit));
					m_timeLimitUI->render();

					m_topGroupHUD->render();
				}

				if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE)
				{
					Profiler::start("Crosshair");
					if (!m_playerDead)
						m_crosshair->render();
					Profiler::stop();
				}
				else
				{
					m_pauseMenu->drawUI();
					if (!Controls::usingGamePad())
						m_mouse.render();
				}

				Profiler::start("FPS");
				m_fpsText->setText(L"FPS: " + std::to_wstring((int)std::ceil(m_fps)));
				m_fpsText->render();
				Profiler::stop();

				// Tutorial UI
				if (m_isTutorial)
					m_tutorial->render();

#if DEV_MODE
				std::wstring protocolText;
				switch (lobbyManager.getType())
				{
				case LobbyMatchType::Sandbox:
					protocolText = L"Sandbox";
					break;
				case LobbyMatchType::Online:
					protocolText = L"Online";
					break;
				case LobbyMatchType::Tutorial:
					protocolText = L"Tutorial";
					break;
				default:
					protocolText = L"Invalid state";
					break;
				}
				m_protocolText->setText(protocolText);
				m_protocolText->render();
#endif

				if (Controls::controlDown(Controls::CONTROLS_OVERVIEW) && !m_inPauseMenu)
					m_loadoutQuickViewUI->render();
			}
			else
			{
				if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
				{
					m_pauseMenu->drawUI();
					if (!Controls::usingGamePad())
						m_mouse.render();
				}
			}
		}
		else
		{
			m_victoryText->render();
			m_defeatText->render();
		}
	}
	Profiler::start("End 2D Draw");
	Graphics2D::EndDraw();
	Profiler::stop();
}

void PlayState::play()
{
	IO::get()->setMouseModeAbsolute();

	if (m_leaderboardUI) {
		I_LobbyMatchCom& lobbyCom = Network::getInstance()->getLobbyManager().getLobby();
		if (lobbyCom.getLobbySettings().isTeams() && m_leaderboardUI->getSize() == 0)
		{
			m_leaderboardUI->createPlayerEntry();
			m_leaderboardUI->updateLeaderboard(0, CLIENT_ID_NULL, 0, str2wstr(Network::getInstance()->getName()), 0, 0, 0xffffff, 0);
		}
	}

}

void PlayState::pause()
{
	//Is never called
}

void PlayState::restart()
{

}
