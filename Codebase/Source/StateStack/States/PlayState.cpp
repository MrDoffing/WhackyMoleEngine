#include "pch.h"
#include "PlayState.h"
#include "Controls.h"
#include "Profiler.h"
#include "States.h"
#include "Worm.h"
#include "MatchState.h"
#include "Localization.h"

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
		std::wstring deposit = std::to_wstring(v->mineralBank);

		std::vector<LobbyPlayerInfo> playerInfos = lobbyCom.getLobbyPlayers();
		auto infoIter = std::find_if(playerInfos.begin(), playerInfos.end(), [](const auto& item) { return item.m_steamId == Network::getInstance()->getSteamId(); });
		Color teamColor;
		if (infoIter != playerInfos.end())
			teamColor = TeamVariables::getTeamColor(infoIter->m_playerColor);

		if (lobbyCom.getLobbySettings().isTeams())
			m_leaderboardUI->updateLeaderboard(CLIENT_ID_NULL, 0, name, v->mineralInventory, v->mineralBank, teamColor.m_color, 0);
		//m_playerInformation->updateInformation(CLIENT_ID_NULL, 0, name, inventory, deposit, teamColor.m_color, 0);

		m_objectiveText->setText(Localization::getWString(L"ui.common.deposit") + L" " + std::to_wstring(lobbyCom.getLobbySettings().pointsGoal - v->mineralBank) + L" " + Localization::getWString(L"ui.game.minerals"));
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

		//m_playerInformation->inventoryChange(v->minerals, 1.0f);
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
		if (victimIter == playerStates.end() || killerIter == playerStates.end())
		{
			ErrorLogger::logError("Could not find player id");
			return;
		}
		const auto& victimData = (*victimIter)->getData();
		const auto& killerData = (*killerIter)->getData();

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

		const Network::PostMatchScoreboard& scoreboard = Network::getInstance()->m_scoreBoard;
		const std::vector<ServerToClient::ScoreBoardEntry>& entries = scoreboard.entries;

		//Determine who is the winner
		ClientID winner = CLIENT_ID_NULL;
		ServerToClient::ScoreBoardEntry winner_entry;
		ServerToClient::ScoreBoardEntry client_entry;
		for (auto& player_entry : entries)
		{
			bool isBetter = false;
			if (player_entry.id == CLIENT_ID_NULL)
				continue;
			if (player_entry.id == Network::getInstance()->getClientId())
				client_entry = player_entry;
			if (winner == CLIENT_ID_NULL) {
				isBetter = true;
			}
			else {
				// Compare (bankedScore -> inventoryScore -> kills -> deaths)
				if (player_entry.bankedScore > winner_entry.bankedScore)
					isBetter = true; // switch winner
				else if (player_entry.bankedScore == winner_entry.bankedScore) {
					if (player_entry.inventoryScore > winner_entry.inventoryScore)
						isBetter = true; // switch winner
					else if (player_entry.inventoryScore == winner_entry.inventoryScore) {
						if (player_entry.kills > winner_entry.kills)
							isBetter = true; // switch winner
						else if (player_entry.kills == winner_entry.kills) {
							if (player_entry.deaths < winner_entry.deaths)
								isBetter = true; // switch winner
							else if (player_entry.deaths == winner_entry.deaths) {
								// nah, its a draw, but we dont allow draw so do nothing :)
								// kind of impossible to reach here in practice
							}
						}
					}
				}
			}
			if (isBetter) {
				winner = player_entry.id;
				winner_entry = player_entry;
			}
		}

		bool isWinner = (winner == Network::getInstance()->getClientId());
		if (isWinner) {
			m_victoryText->setVisibility(true);
			m_defeatText->setVisibility(false);
		}
		else {
			m_defeatText->setVisibility(true);
			m_victoryText->setVisibility(false);
		}

		//Log match info to file
		if (!m_matchLogged)
			logMatchInfo(client_entry);
	}
	else if (SupplyLoadoutQuickViewEvent::getEventID() == id) {
		const SupplyLoadoutQuickViewEvent* data = static_cast<const SupplyLoadoutQuickViewEvent*>(e);
		m_loadoutQuickViewUI->setInfo(*data);
	}
	else if (StartMatchEvent::getEventID() == id) {
		m_matchStarted = true;
		m_matchLogged = false;
	}
}

void PlayState::drawLoadingScreen()
{
	float2 clientSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	// background image
	float x = (float)Graphics::getInstance()->getClientSize().x;
	float y = (float)Graphics::getInstance()->getClientSize().y;
	x = y * 16.0f / 9.0f;
	float xLeft = (float(Graphics::getInstance()->getClientSize().x) - x) * 0.5f;
	m_blackImage->setAbsolutePosition(0.0f, x, 0.0f, y);
	m_waitingImage->setAbsolutePosition(xLeft, xLeft + x, 0.0f, y);
	m_blackImage->render();
	m_waitingImage->render();

	// tips text
	float tipsOpacity = 0;
	float tipsOffset = 0;
	float tipsAnim = 0;
	switch (m_tipsState)
	{
	case PlayState::Tips_FadeIn:
		tipsAnim = Map(m_tipsTimer, 0, m_tipsFadeTime, 0, 0.5f);
		tipsOpacity = 1 - abs((float)pow(tipsAnim * 2 - 1, 3));
		tipsOffset = (float)pow(tipsAnim * 2 - 1, 3);
		break;
	case PlayState::Tips_Visible:
		tipsOpacity = 1.f;
		tipsOffset = 0.f;
		break;
	case PlayState::Tips_FadeOut:
		tipsAnim = Map(m_tipsTimer, 0, m_tipsFadeTime, 0.5f, 1.f);
		tipsOpacity = 1 - abs((float)pow(tipsAnim * 2 - 1, 3));
		tipsOffset = (float)pow(tipsAnim * 2 - 1, 3);
		break;
	case PlayState::Tips_Hidden:
		tipsOpacity = 0.f;
		tipsOffset = 0.f;
		break;
	default:
		break;
	}
	m_tipsText->setAbsolutePosition(clientSize.x / 2.f, clientSize.y / 2.f + 60);
	m_tipsText->setTranslation(tipsOffset * m_tipsFadeOffset, 0);
	m_tipsText->setOpacity(tipsOpacity);
	m_tipsText->render();

	// icon animation
	float animLoop = 0.5f;
	float anim = Map(fmod(m_loadingScreenAnimationTimer, animLoop), 0, animLoop, 0, 1);

	float2 center = float2(clientSize.x - 150, clientSize.y - 100);
	float2 pickaxePosition = center + float2(-40 - 20, 0);
	float2 mineralPosition = center + float2(20, 0);

	float pickSpeed = 1.f;
	float pickAnim = anim * DirectX::XM_PI * 1.f * pickSpeed;

	m_svg_pickaxe->setTranslation(pickaxePosition.x, pickaxePosition.y);
	float pickRot = -(1 - (float)pow(1 - abs(cos(pickAnim)), 6)) * 30 - 30;
	m_svg_pickaxe->setRotation(pickRot);
	m_svg_pickaxe->render();

	float mineralAnim = anim;
	mineralAnim = Map(mineralAnim, 0.5f, 0.7f, 0, 1);
	mineralAnim = Clamp<float>(mineralAnim, 0, 1);

	m_svg_mineral->setTranslation(mineralPosition.x, mineralPosition.y);
	float mineralRot = sin(mineralAnim * DirectX::XM_PI * 2 * 1) * 10;
	m_svg_mineral->setRotation(mineralRot);
	float mineralScale = Map(-sin(mineralAnim * DirectX::XM_PI * 4), -1, 1, 0.9f, 1.1f);
	m_svg_mineral->setScale(mineralScale);
	m_svg_mineral->render();

	// loading state text
	m_waitingText->setTranslation(center.x, center.y + 75.f / 2 + 15);
	m_waitingText->render();

	// mouse
	if (!Controls::usingGamePad())
		m_mouse.render();
}

void PlayState::addControlWidget(std::wstring svgIcon, Controls::ControlFunction function)
{
	const size_t index = m_controlWidgets.size();
	const float2 skew(0.f, 5.0f);
	const float2 stepOffset(0, -50 - 20);
	const float2 position = stepOffset * (float)index;

	std::shared_ptr<ControlWidget> widget = std::make_shared<ControlWidget>();
	widget->init(svgIcon, function);
	widget->setTranslation(position);
	widget->setSkew(skew);

	m_controlWidgets.push_back(widget);
	m_controlWidgetGroup->addChild(widget);
}

void PlayState::logMatchInfo(ServerToClient::ScoreBoardEntry playerResults)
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
	}
	else if (m_isChallengeMode) {
		push<PostMatchScoreState>();
		lobbyManager.leaveMatchLobby();
		{ // Upload score
			Network::PostMatchScoreboard scoreboard = Network::getInstance()->m_scoreBoard;
			auto entryIter = std::find_if(scoreboard.entries.begin(), scoreboard.entries.end(), [](const auto& item) { return item.id == Network::getInstance()->getClientId(); });
			if (entryIter != scoreboard.entries.end()) {
				const ServerToClient::ScoreBoardEntry entry = *entryIter;
				Network::getInstance()->getLeaderboardManager().uploadScore("Mineral Collection Time Trial", entry.bankedScore, false);
			}
		}
	}
	else {
		push<PostMatchScoreState>();
	}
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

	float2 screenSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	// UI TEST
	HUDTest = std::make_unique<Image>(GridPosition(0.0f, 0.f, (float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y), L"MineralMadnessHUD2.png");

	// UI
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	std::shared_ptr<TextFormat> textBodyFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 20.0f);
	std::shared_ptr<TextFormat> textDeadMessage = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);

	std::shared_ptr<TextFormat> textTimeLimit = std::make_shared<TextFormat>(UIFonts::GameUI::General, 40.0f);
	std::shared_ptr<TextFormat> textLoading = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	std::shared_ptr<TextFormat> textObjective = std::make_shared<TextFormat>(UIFonts::GameUI::General, 18.0f);
	std::shared_ptr<TextFormat> textTips = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);

	std::shared_ptr<TextFormat> textIconFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);

	std::shared_ptr<TextFormat> textFPS = std::make_shared<TextFormat>(UIFonts::GameUI::General, 20.0f);
	std::shared_ptr<TextFormat> textNetworkProtocol = std::make_shared<TextFormat>(UIFonts::GameUI::General, 20.0f);
	std::shared_ptr<TextFormat> textHotspotSpawnNotice = std::make_shared<TextFormat>(UIFonts::GameUI::General, 40.0f);
	std::shared_ptr<TextFormat> textPowerupPickup = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	std::shared_ptr<TextFormat> textControlsFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 20.0f);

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
	m_victoryText = std::make_shared<CustomText>(GridPosition(float2(0.0f, 0.0f), float2(500.0f, 318.0f), HorAlign::Center, VerAlign::Center),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			150.0f,
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getWString(L"ui.game.victory"),
		CustomText::textStyle::Victory
	);
	m_victoryText->init();
	m_victoryText->setIsRootParent();
	m_victoryText->setTranslation(float2((screenSize.x * 0.5f) - (m_victoryText->getTextMesurement().x * 0.5f), 150.0f + m_victoryText->getTextMesurement().y));

	m_defeatText = std::make_shared<CustomText>(GridPosition(float2(0.0f, 0.0f), float2(500.0f, 318.0f), HorAlign::Center, VerAlign::Center),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			150.0f,
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getWString(L"ui.game.defeat"),
		CustomText::textStyle::Defeat
	);
	m_defeatText->init();
	m_defeatText->setIsRootParent();
	m_defeatText->setTranslation(float2((screenSize.x * 0.5f) - (m_defeatText->getTextMesurement().x * 0.5f), 150.0f + m_defeatText->getTextMesurement().y));



	// Crosshair
	m_crosshair = std::make_unique<Crosshair>();
	m_crosshair->setTranslation(screenSize / 2.f);
	m_crosshair->setIsRootParent(true);

	// Pause Menu
	m_pauseMenu = std::make_shared<PauseMenu>();

	// Bottom right corner of the HUD
	m_bottomRightGroupHUD = std::make_unique<UIGroup>();
	m_bottomRightGroupHUD->setTranslation(screenSize * float2(1920.f - 25.f, 1080.f - 60.f) / float2(1920.f, 1080.f));
	m_bottomRightGroupHUD->setIsRootParent(true);

	m_healthBar = std::make_shared<Healthbar>(GridPosition(float2(0, 0), float2(250.0f, 30.0f), HorAlign::Right, VerAlign::Center), 100.0f);
	m_healthBar->setSkew(0.0f, 5.0f);
	m_bottomRightGroupHUD->addChild(m_healthBar);

	// UI Powerup Slots
	m_UIPowerupSlots = std::make_shared<PowerupSlots>();
	m_UIPowerupSlots->setTranslation(-405.f, -15.f);
	m_bottomRightGroupHUD->addChild(m_UIPowerupSlots);
	//m_UIPowerupSlots->setSkew(float2(0.f, 5.f));

	{ // Control Widget Group
		const float2 screenEdgeOffset(0, -70);
		m_controlWidgetGroup = std::make_shared<UIGroup>();
		m_controlWidgetGroup->setTranslation(screenEdgeOffset);
	}
	m_bottomRightGroupHUD->addChild(m_controlWidgetGroup);

	// Texts describing controls
	constexpr float2 testStep = float2(-50 - 20, 0);

	// Control Widgets
	addControlWidget(L"listIcon.svg", Controls::CONTROLS_OVERVIEW); // shows controls for loadout
	addControlWidget(L"podium.svg", Controls::SCOREBOARD);
	addControlWidget(L"scan.svg", Controls::SCANNER);
	addControlWidget(L"weapon_switch_icon.svg", Controls::INTERACT);

	// Leaderboard at the bottom left corner of the HUD
	m_leaderboardUI = std::make_unique<GameInformation>();
	m_leaderboardUI->setTranslation(22.f, screenSize.y - 31.f);
	m_leaderboardUI->setScale(0.8f);
	m_leaderboardUI->setIsRootParent(true);

	// Top of the HUD
	m_timeLimitUI = std::make_unique<TimeLimitUI>();
	m_timeLimitUI->setTranslation(screenSize.x / 2, 0.f);
	m_timeLimitUI->setScale(0.8f);
	m_timeLimitUI->setIsRootParent(true);

	m_topGroupHUD = std::make_shared<UIGroup>();
	m_topGroupHUD->setTranslation(screenSize.x / 2.f, 0.f);
	m_topGroupHUD->setIsRootParent(true);

	m_hotspotNotice = std::make_shared<HotspotEventNotice>(GridPosition(float2(0.f, 7.f * 24.f), float2(800.0f, 80.0f), HorAlign::Center, VerAlign::Top), textHotspotSpawnNotice, Localization::getWString(L"ui.game.hotspot_spawned"));
	m_topGroupHUD->addChild(m_hotspotNotice);
	m_objectiveText = std::make_shared<Text>(GridPosition(float2(0.f, 125.0f), float2(250.0f, 50.0f), HorAlign::Center, VerAlign::Top), textObjective, L"<UNSET>");
	m_topGroupHUD->addChild(m_objectiveText);
	m_larryWarning = std::make_shared<SVGLoader>(GridPosition(float2(0.f, 250.f), float2(80.0f, 80.0f), HorAlign::Center, VerAlign::Center), L"LarryWarning.svg");
	//m_topGroupHUD->addChild(m_larryWarning); // Larry warning is disabled for now
	m_depositInfo = std::make_shared<DepositInfo>();
	m_depositInfo->setTranslation(200.f, 30.f);
	m_topGroupHUD->addChild(m_depositInfo);


	// Botton of the HUD
	m_playerInformationUI = std::make_unique<PlayerInformation>();
	m_playerInformationUI->setTranslation(screenSize.x / 2.0f, screenSize.y - 100.f);
	m_playerInformationUI->setScale(0.85f);
	m_playerInformationUI->setIsRootParent(true);

	m_powerUpText = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y3, 500.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM), textPowerupPickup, L":");
	m_powerUpText->setIsRootParent(true);

	// Top left of the HUD, currently server information
	m_fpsText = std::make_unique<Text>(GridPosition(GRID_X::XMIN, GRID_Y::YMIN, 150.0f, 80.0f, GRID_POSITION_TYPE::TOP_LEFT), textFPS, L"FPS");
	m_fpsText->setIsRootParent(true);
	//m_fpsText->setColor(0xd5e04b, 1.0f);
	m_protocolText = std::make_unique<Text>(GridPosition(GRID_X::XMIN, GRID_Y::Y1, 150.0f, 80.0f, GRID_POSITION_TYPE::TOP_LEFT), textNetworkProtocol, Localization::getWString(L"ui.game.protocol"));
	m_protocolText->setIsRootParent(true);
	//m_protocolText->setColor(0xd5e04b, 1.0f);
	m_killfeed = std::make_unique<Killfeed>(GridPosition(float2(), float2(450.0f, 80.0f), HorAlign::Right, VerAlign::Top));
	m_killfeed->setTranslation(screenSize.x, 0.f);
	m_killfeed->setIsRootParent(true);

	// Event text at the center
	m_nearDeposit = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y15, 300.0f, 50.0f, GRID_POSITION_TYPE::CENTER), textBodyFormat, Localization::getWString(L"ui.game.collect_minerals_to_deposit"));
	m_nearDeposit->setIsRootParent(true);
	m_dead = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y10, 300.0f, 50.0f, GRID_POSITION_TYPE::CENTER), textDeadMessage, Localization::getWString(L"ui.game.you_are_dead"));
	m_dead->setIsRootParent(true);

	// Waiting for players
	m_waitingText = std::make_unique<Text>(GridPosition(float2(), float2(300, 75)), textLoading, Localization::getWString(L"ui.game.loading"));
	m_tipsText = std::make_unique<Text>(GridPosition(0, 0, 1000, 50), textTips, L"");
	m_blackImage = std::make_unique<Image>(GridPosition(0.0f, 0.f, (float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y), L"Black.png");
	m_waitingImage = std::make_unique<Image>(GridPosition(0.0f, 0.f, (float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y), L"Loading.png");

	// pickaxe & mineral animation
	m_svg_pickaxe = std::make_unique<SVGLoader>(GridPosition(float2(), float2(80.f, 80.f), HorAlign::Left, VerAlign::Bottom), L"pickaxe.svg");
	m_svg_mineral = std::make_unique<SVGLoader>(GridPosition(float2(), float2(80.f, 80.f), HorAlign::Center, VerAlign::Bottom), L"minerals.svg");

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

	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_insectivores"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_digging"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_pets"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_miners"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_underground"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.power_ups"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.deposit_stations"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_competitive"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.global_warming"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_stress"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_mystery"));

	m_tipsText->setText(m_tipsLibrary[rand() % m_tipsLibrary.size()]);

	// Music
	m_loadingMusic.setSound("LoadingScreenMusic", SoundType::Music);
	m_loadingMusic.setEffects(false);

	{ // jetpack UI
		m_jetpackUI = std::make_unique<JetpackUI>();
		m_jetpackUI->setTranslation(float2(screenSize.x / 4.f, screenSize.y / 2.f));
		m_jetpackUI->setIsRootParent(true);
	}
	{ // scanner UI
		m_scannerUI = std::make_shared<ScannerUI>();
		m_playerInformationUI->addChild(m_scannerUI);
	}
	{ // Loadout Quick View UI
		m_loadoutQuickViewUI = std::make_unique<LoadoutQuickViewUI>(GridPosition(float2(0, 0), screenSize, HorAlign::Left, VerAlign::Top));
		m_loadoutQuickViewUI->setIsRootParent(true);
	}

	m_sceneManager.load();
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
		m_tutorial.init();
	}
	if (lobbyManager.getType() == LobbyMatchType::ChallengeMode)
	{
		m_isChallengeMode = true;
	}
}

void PlayState::destruct()
{
	Network::getInstance()->networkShutdown();

	GameOverEvent ev;
	ev.dispatch();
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

		if (m_inPauseMenu)
		{
			if (!m_pauseStateStack.isEmpty())
				m_pauseStateStack.update(dt);
			else
			{
				m_pauseMenu->update();

				if (m_pauseMenu->settingsButtonPressed())
				{
					m_pauseStateStack.push<SettingsUIState>();
				}

				if (m_pauseMenu->controlsButtonPressed())
				{
					m_pauseStateStack.push<ControlsUIState>();
				}
				if (m_pauseMenu->backButtonPressed())
				{
					Network::getInstance()->getLobbyManager().leaveMatchLobby();
					pop_one(false);
					AudioController::getInstance()->flush(SoundType::Effect);
					return; // Must exit func as will crash due to Lobby reset
				}
			}
		}

		// check if done loading scene this frame
		if (!m_loaded)
		{
			m_loaded = true;
			m_waitingText->setText(Localization::getWString(L"ui.game.waiting_for_players"));
			Network::getInstance()->doneLoadingMap();
		}

		//m_bombControl->setText(Controls::getBinding(Controls::PRIMARY_SPECIAL));
		//m_grappleControl->setText(Controls::getBinding(Controls::MOVEMENT));
		//m_scannerControl->setText(Controls::getBinding(Controls::SCANNER));
		//m_pickaxeControl->setText(Controls::getBinding(Controls::PRIMARY));
		//m_scoreboardControl->setText(Controls::getBinding(Controls::SCOREBOARD));

		if (Controls::controlPressed(Controls::PAUSE) && m_pauseStateStack.isEmpty())
			m_inPauseMenu = !m_inPauseMenu;

#if DEV_MODE
		if (IO::get()->keyPressed(DirectX::Keyboard::H))
			m_renderHud = !m_renderHud;
#endif

		if (m_inPauseMenu)
			IO::get()->setMouseModeAbsolute();
		else
			IO::get()->setMouseModeRelative();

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
			if (m_inLoadingScreen)
			{
				// disable loading screen
				m_inLoadingScreen = false;
				IO::get()->setMouseModeRelative();
				m_loadingMusic.fadeOut(1.0f);
			}

			Profiler::start("SceneManager");
			m_sceneManager->update(dt);
			Profiler::stop();
		}

		const bool isTeams = lobbyCom.getLobbySettings().isTeams();

		Profiler::start("Update leaderboard");
		const std::vector<ServerToClient::ScoreBoardEntry> scoreboardEntries = MatchState::getScoreBoardEntries(scene);
		std::vector<ServerToClient::ScoreBoardData> playerStats;
		for (const auto& entry : scoreboardEntries) {
			ServerToClient::ScoreBoardData data;
			data.id = entry.id;
			data.bank = entry.bankedScore;
			data.inventory = entry.inventoryScore;
			data.teamIndex = entry.teamIndex;
			data.name = entry.playerName;
			data.ping = 0;
			playerStats.push_back(data);
		}

		//Sort the list by score in bank + inventory
		std::vector<ServerToClient::ScoreBoardData> sortedStats = playerStats;
		qsort(sortedStats.data(), sortedStats.size(), sizeof(ServerToClient::ScoreBoardData), [](const void* a, const void* b) {
			ServerToClient::ScoreBoardData* ta = (ServerToClient::ScoreBoardData*)a;
			ServerToClient::ScoreBoardData* tb = (ServerToClient::ScoreBoardData*)b;
			return (ta->bank == tb->bank ? tb->inventory - ta->inventory : tb->bank - ta->bank);
			});

		//If teams -> Divide into seperate vectors dependent on color. Otherwise, put them all at index=0
		constexpr size_t MAX_TEAMS = 8;
		std::array<std::vector<ServerToClient::ScoreBoardData>, MAX_TEAMS> sortedStatsGroupedByTeam;
		if (isTeams)
		{
			for (int iTeam = 0; iTeam < sortedStatsGroupedByTeam.size(); iTeam++) {
				for (auto scoreboardData : sortedStats)
				{
					if (scoreboardData.teamIndex == iTeam)
						sortedStatsGroupedByTeam[iTeam].push_back(scoreboardData);
				}
			}
		}
		else
			sortedStatsGroupedByTeam[0] = sortedStats;

		//Update info in leaderboard
		const std::vector<LobbyTeamInfo> lobbyTeams = lobbyCom.getLobbyTeams();
		int leaderboardPosition = 0;
		int colorIndex = 0;
		for (int iTeam = 0; iTeam < sortedStatsGroupedByTeam.size(); iTeam++)
		{
			const std::vector<ServerToClient::ScoreBoardData>& teamScoreboard = sortedStatsGroupedByTeam[iTeam];
			if (teamScoreboard.size() == 0) //If noone is in this team -> skip to next iteration.
				continue;

			int teamScore = 0;
			for (int i = 0; i < teamScoreboard.size(); i++)
				teamScore += teamScoreboard.at(i).bank;

			//Display team name and total score if teams=true
			if (isTeams)
			{
				std::wstring teamName = lobbyTeams[iTeam].m_teamName;
				TeamVariables::ColorType teamColor = lobbyTeams[iTeam].m_teamColor;
				if (leaderboardPosition < m_scoreBoard.size())
				{
					m_scoreBoard.at(leaderboardPosition).text->setText(teamName);
				}
				else
				{
					createNewEntry(leaderboardPosition, teamName, true);

					m_scoreBoard.at(leaderboardPosition).background->setColor(TeamVariables::getTeamColor(teamColor).m_color);
				}

				leaderboardPosition++;
			}

			//Display players + stats
			for (auto playerScoreboard : teamScoreboard)
			{
				Color color = TeamVariables::getTeamColor(lobbyTeams[playerScoreboard.teamIndex].m_teamColor);

				std::wstring stats = playerScoreboard.name;
				stats.append(L" [" + std::to_wstring((int)std::ceil(playerScoreboard.ping)) + L" ms]\n");
				stats.append(Localization::getWString(L"ui.game.bank") + L": " + std::to_wstring(playerScoreboard.bank));
				stats.append(L"   ");
				stats.append(Localization::getWString(L"ui.game.inventory") + L": " + std::to_wstring(playerScoreboard.inventory));

				// Information for playerInformation widget
				ClientID id = playerScoreboard.id;
				std::wstring name = std::wstring(playerScoreboard.name.begin(), playerScoreboard.name.end());
				std::wstring inventory = std::to_wstring(playerScoreboard.inventory);
				std::wstring deposit = std::to_wstring(playerScoreboard.bank);
				int ping = (int)std::ceil(playerScoreboard.ping);

				//Update leaderboard UI
				if (leaderboardPosition < m_scoreBoard.size())
				{
					m_scoreBoard.at(leaderboardPosition).text->setText(stats);
					m_scoreBoard.at(leaderboardPosition).background->setColor(color.m_color);

					if (!isTeams)
						m_leaderboardUI->updateLeaderboard(id, leaderboardPosition, name, playerScoreboard.inventory, playerScoreboard.bank, color.m_color, ping);
					//m_playerInformation->updateInformation(id, entryIndex, name, inventory, deposit, color.m_color, ping);
				}
				else
				{
					createNewEntry(leaderboardPosition, stats, false);

					if (!isTeams)
						m_leaderboardUI->createPlayerEntry(id, leaderboardPosition, name, playerScoreboard.inventory, playerScoreboard.bank, color.m_color, ping);
					//m_playerInformation->createNewEntry(id, leaderboardPosition, name, inventory, deposit, color.m_color, ping);
				}

				leaderboardPosition++;
				colorIndex++;
			}
		}

		//If m_scoreBoard.size() > entryIndex -> someone has left the game -> clear vectors for next Update()
		if (m_scoreBoard.size() > leaderboardPosition)
		{
			m_scoreBoard.clear();

			if (!isTeams)
				m_leaderboardUI->clearEntries();
			//m_playerInformation->clearEntries();
		}

		m_leaderboardUI->update();
		//m_playerInformation->update(dt);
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
		if (m_isTutorial)
			m_tutorial.update(dt);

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
	if (m_inLoadingScreen)
	{
		m_loadingScreenAnimationTimer += dt;

		switch (m_tipsState)
		{
		case PlayState::Tips_FadeIn: {
			m_tipsTimer += dt;
			if (m_tipsTimer > m_tipsFadeTime) {
				m_tipsTimer = 0;
				m_tipsState = Tips_Visible;
			}
			break;
		}
		case PlayState::Tips_Visible: {
			bool activated = Controls::controlPressed(Controls::ControlFunction::PRIMARY) ||
				Controls::controlPressed(Controls::ControlFunction::MOVEMENT) ||
				Controls::controlPressed(Controls::ControlFunction::INTERACT) ||
				Controls::controlPressed(Controls::ControlFunction::JUMP);
			if (activated) {
				m_tipsTimer = 0;
				m_tipsState = Tips_FadeOut;
			}
			break;
		}
		case PlayState::Tips_FadeOut: {
			m_tipsTimer += dt;
			if (m_tipsTimer > m_tipsFadeTime) {
				m_tipsTimer = 0;
				m_tipsState = Tips_Hidden;
			}
			break;
		}
		case PlayState::Tips_Hidden: {
			m_tipsTimer += dt;
			if (m_tipsTimer > m_tipsHiddenTime) {
				m_tipsTimer = 0;
				m_tipsState = Tips_FadeIn;
				m_tipsText->setText(m_tipsLibrary[rand() % m_tipsLibrary.size()]); // pick new tip
			}
			break;
		}
		default:
			break;
		}
	}
}

void PlayState::createNewEntry(int i, std::wstring stats, bool header)
{
	if (header)
	{
		std::shared_ptr<TextFormat> format = std::make_shared<TextFormat>(L"Blogger Sans", 24.0f);
		format->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
		format->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
		GRID_Y row = static_cast<GRID_Y>(3 + i * 2);

		TeamEntry newEntry;
		newEntry.text = std::make_unique<Text>(GridPosition(GRID_X::X2, row, 200.0f, 48.0f, GRID_POSITION_TYPE::TOP_LEFT), format, stats);
		newEntry.background = std::make_shared<PlainSquare>(GridPosition(GRID_X::X1, row, 220.0f, 48.0f, GRID_POSITION_TYPE::TOP_LEFT));
		newEntry.background->setOpacity(0.6f);
		m_scoreBoard.push_back(newEntry);
	}
	else
	{
		std::shared_ptr<TextFormat> format = std::make_shared<TextFormat>(L"Blogger Sans", 16.0f);
		format->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
		format->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
		GRID_Y row = static_cast<GRID_Y>(3 + i * 2);

		TeamEntry newEntry;
		newEntry.text = std::make_unique<Text>(GridPosition(GRID_X::X2, row, 200.0f, 48.0f, GRID_POSITION_TYPE::TOP_LEFT), format, stats);
		newEntry.background = std::make_shared<PlainSquare>(GridPosition(GRID_X::X1, row, 220.0f, 48.0f, GRID_POSITION_TYPE::TOP_LEFT));
		newEntry.background->setOpacity(0.3f);
		newEntry.background->setOutlineRender(false);
		m_scoreBoard.push_back(newEntry);
	}
}

void PlayState::draw()
{
	if (m_sceneManager.isLoaded() && !m_inLoadingScreen)
		m_sceneManager->draw();

	if (m_inPauseMenu && !m_pauseStateStack.isEmpty())
		m_pauseStateStack.draw();
}

void PlayState::drawUI()
{
	if (m_inPauseMenu && !m_pauseStateStack.isEmpty()) {
		m_pauseStateStack.drawUI();
		return;
	}

	Profiler::start("Begin 2D Draw");
	Graphics2D::BeginDraw();
	Profiler::stop();

	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();

	if (m_inLoadingScreen)
	{
		drawLoadingScreen();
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

				//TEST
				//HUDTest->render();
				//TEST

				Profiler::start("Damage Effect");
				m_hurtFlash->render();
				m_damageFlash->render();
				m_healingFlash->render();
				Profiler::stop();

				Profiler::start("Bottom right ui");
				m_bottomRightGroupHUD->render();
				Profiler::stop();

				Profiler::start("Leaderboard");
				//m_playerInformation->render();
				m_leaderboardUI->render();
				Profiler::stop();

				Profiler::start("PlayerInformation");
				m_playerInformationUI->render();
				Profiler::stop();

				Profiler::start("Jetpack UI");
				m_jetpackUI->render();
				Profiler::stop();

				//m_scoreboardCooldown->render();
					//m_scoreboardControl->render();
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

				if (Controls::controlDown(Controls::SCOREBOARD) && lobbyCom.getLobbySettings().isTeams())
				{
					for (int i = 0; i < m_scoreBoard.size(); i++)
					{
						m_scoreBoard.at(i).background->render();
						m_scoreBoard.at(i).text->render();
					}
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
					m_tutorial.drawUI();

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
			//m_gameWonText->render();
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
			m_leaderboardUI->createPlayerEntry(CLIENT_ID_NULL, 0, str2wstr(Network::getInstance()->getName()), 0, 0, 0xffffff, 0);
	}

}

void PlayState::pause()
{
	//Is never called
}

void PlayState::restart()
{

}
