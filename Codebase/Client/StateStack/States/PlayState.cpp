#include "pch.h"
#include "PlayState.h"
#include "Controls.h"
#include "Profiler.h"
#include "States.h"
#include "Worm.h"

void PlayState::calculateTimeLimit(int seconds)
{
	//Calculate time for the string
	std::wstring minutesLeft = std::to_wstring(seconds / 60);
	std::wstring secondsLeft = std::to_wstring(seconds % 60);
	if (secondsLeft.size() < 2)
	{
		secondsLeft = L"0" + secondsLeft;
	}
	if (minutesLeft.size() < 2)
	{
		minutesLeft = L"0" + minutesLeft;
	}

	// Calculate time for the icon
	float gameTime = (float)(Client::getInstance()->m_lobbySettings.gameTime * 60);
	if (seconds < m_timeIntervalCounter * (gameTime / 8.0f))
	{
		m_timeLimitIcon = std::make_unique<SVGLoader>(GridPosition(GRID_X::X7, GRID_Y::Y1, 40.0f, 40.0f, GRID_POSITION_TYPE::TOP), (L"time" + std::to_wstring(m_timeIntervalCounter) + L"_8.svg"));
		m_timeIntervalCounter--;
	}

	m_timeLimitText->setText(minutesLeft + L" : " + secondsLeft);
}

void PlayState::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (DelegatePlayerHealthEvent::getEventID() == id)
	{
		const DelegatePlayerHealthEvent* v = static_cast<const DelegatePlayerHealthEvent*>(e);
		float percentage = v->currentHealth / v->maxHealth;

		if (percentage < 1.0f)
			m_damageEffect.setOpactiy((1.0f - percentage));
		else
			m_damageEffect.setOpactiy(0.0f);

		m_healthBar->setCurrentHealth(v->currentHealth, v->maxHealth);
	}
	else if (DelegatePlayerInventoryEvent::getEventID() == id)
	{
		const DelegatePlayerInventoryEvent* v = static_cast<const DelegatePlayerInventoryEvent*>(e);

		std::wstring name = std::wstring(Client::getInstance()->m_name.begin(), Client::getInstance()->m_name.end());
		std::wstring inventory = std::to_wstring(v->mineralInventory);
		std::wstring deposit = std::to_wstring(v->mineralBank);
		float3 temp = Client::getInstance()->m_playerColor;
		unsigned long color = (((int)(temp.x * 255) & 0xff) << 16) + (((int)(temp.y * 255) & 0xff) << 8) + ((int)(temp.z * 255) & 0xff);

		if (Client::getInstance()->m_teams)
			m_playerInformation->updateInformation(0, 0, name, inventory, deposit, color, 0);

		m_objectiveText->setText(L"Deposit  " + std::to_wstring(Client::getInstance()->m_lobbySettings.pointsGoal - v->mineralBank) + L" minerals");
	}
	else if (PlayerNearDepositStationEvent::getEventID() == id)
	{
		if (!m_gameWon)
		{
			const PlayerNearDepositStationEvent* v = static_cast<const PlayerNearDepositStationEvent*>(e);
			m_renderNearDeposit = v->nearby;
			if (v->depositing)
				m_nearDeposit->setText(L"Depositing - " + std::to_wstring(v->depositNumber) + L"\n(" + std::to_wstring(100 * v->stationInventory / v->stationCapacity) + L"%)");
			else
				m_nearDeposit->setText(L"Collect minerals to deposit\n(" + std::to_wstring(100 * v->stationInventory / v->stationCapacity) + L"%)");
		}
	}
	else if (PlayerDeadEvent::getEventID() == id)
	{
		const PlayerDeadEvent* v = static_cast<const PlayerDeadEvent*>(e);
		m_playerDead = v->dead;
		m_respawnCooldown = v->timer;

		m_playerInformation->inventoryChange(-v->inventoryScore / 2, v->timer);
		for (size_t i = 0; i < m_powerupEffectStateList.size(); i++) {
			PowerupEffectUIInfo& info = m_powerupEffectStateList[i];
			if (info.isActive())
				setPowerupUIProperties((PowerupType)i, false); // disable ui for powerup if it was active
			info.timer = 0;
		}
		m_healingFlash.setOpactiy(0.0f);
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
		m_crosshair.updateFeedback(v->percentage);
		if (!m_powerupEffectStateList[PowerupType::QuickGrapple].isActive())
			m_grappleCooldown->updateCooldown(v->percentage);
	}
	else if (GrapplingChargeEvent::getEventID() == id)
	{
		const GrapplingChargeEvent* v = static_cast<const GrapplingChargeEvent*>(e);
		//m_grappleCooldown->updateChargeFeedback(v->chargesRemaining);
		m_crosshair.setGrappleCharges(v->chargesRemaining);
	}
	else if (GrapplingReachabilityEvent::getEventID() == id)
	{
		const GrapplingReachabilityEvent* v = static_cast<const GrapplingReachabilityEvent*>(e);
		m_crosshair.showCanReachFeedback(v->reachability);
	}
	else if (JetpackChargeEvent::getEventID() == id)
	{
		const JetpackChargeEvent* v = static_cast<const JetpackChargeEvent*>(e);
		m_jetpackUI->setCharge(v->percentage);
	}
	else if (DropAmountEvent::getEventID() == id)
	{
		const DropAmountEvent* v = static_cast<const DropAmountEvent*>(e);

		m_playerInformation->inventoryChange(v->minerals, 1.0f);
	}
	else if (RenderDamageFlashEvent::getEventID() == id)
	{
		if (Client::getInstance()->m_playerHealth < 100.f)
		{
			m_flashCooldown = 1.0f;
			m_damageFlash.setOpactiy(m_flashCooldown);
		}
	}
	else if (HealingEvent::getEventID() == id)
	{
		const HealingEvent* v = static_cast<const HealingEvent*>(e);
		m_healingFlash.setOpactiy(1.2f - v->healthPercentage * 1.25f);
	}
	else if (BombCooldownEvent::getEventID() == id)
	{
		const BombCooldownEvent* v = static_cast<const BombCooldownEvent*>(e);
		if (!m_powerupEffectStateList[PowerupType::Cluster].isActive())
			m_bombCooldown->updateCooldown(v->percentage);
	}
	else if (RenderHitMarkerEvent::getEventID() == id)
	{
		const RenderHitMarkerEvent* v = static_cast<const RenderHitMarkerEvent*>(e);
		m_crosshair.setCrosshairType(v->weapontype);
		m_crosshair.resetHitmarker();

	}
	else if (UpdateKillfeedEvent::getEventID() == id)
	{
		const UpdateKillfeedEvent* v = static_cast<const UpdateKillfeedEvent*>(e);
		m_killfeed->addKill(v->murder, v->weapon, v->victim);
	}
	else if (Event_PowerupEffect::getEventID() == id) {
		const Event_PowerupEffect* data = static_cast<const Event_PowerupEffect*>(e);
		bool isLocalClient = (data->clientId == Client::getInstance()->getClientId());
		if (isLocalClient && data->isActivated) {
			m_powerupEffectStateList[data->type].duration = data->duration;
			m_powerupEffectStateList[data->type].timer = data->duration;
			PowerupType type = (PowerupType)data->type;
			/*
			* Note that function only calls when powerup is activated.
			* Powerups will be disabled in update when local timer reaches zero.
			*/
			setPowerupUIProperties((PowerupType)data->type, data->isActivated);

			m_UIPowerupSlots->popPowerup();
		}
	}
	else if (Event_PickedUpPowerup::getEventID() == id) {
		const Event_PickedUpPowerup* data = static_cast<const Event_PickedUpPowerup*>(e);
		bool isLocalClient = (data->clientId == Client::getInstance()->getClientId());
		if (isLocalClient) {
			PowerupType type = (PowerupType)data->type;
			switch (type)
			{
			case Cluster:
				m_powerUpText->setText(L"Cluster bombs picked up!");
				break;
			case FastPick:
				m_powerUpText->setText(L"Quick pickaxe picked up!");
				break;
			case QuickGrapple:
				m_powerUpText->setText(L"Infinite grapple picked up!");
				break;
			case EnemyOnScanner:
				m_powerUpText->setText(L"Heat scanner picked up!");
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
		m_postMatchDelayTimer = 5.f;
		m_gameWonText->setVisibility(true);

		//Determine who is the winner
		ClientID winner = CLIENT_ID_NULL;
		ServerToClient::ScoreBoardEntry winner_entry;
		for (size_t i = 0; i < Client::getInstance()->m_scoreBoard.size(); i++)
		{
			bool isBetter = false;
			const ServerToClient::ScoreBoardEntry& player_entry = Client::getInstance()->m_scoreBoard[i];
			if (player_entry.id == CLIENT_ID_NULL)
				continue;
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

		bool isWinner = (winner == Client::getInstance()->getClientId());
		m_gameWonText->setText(isWinner ? "VICTORY" : "DEFEAT");
	}
	else if (SupplyLoadoutQuickViewEvent::getEventID() == id) {
		const SupplyLoadoutQuickViewEvent* data = static_cast<const SupplyLoadoutQuickViewEvent*>(e);
		m_loadoutQuickViewUI->setInfo(*data);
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

void PlayState::setPowerupUIProperties(PowerupType type, bool isActive)
{
	switch (type)
	{
	case Cluster:
		if (isActive) {
			m_bombCooldown->updateCooldown(1.0f);
			m_bombCooldown->setWidgetColor(0xf9c22b);
			m_bombCooldown->setIcon(L"clusterBombs.svg");
			m_powerUpText->setText(L"Cluster bombs picked up!");
		}
		else {
			m_bombCooldown->updateCooldown(0.0f);
			m_bombCooldown->setWidgetColor(0x8d8e9e);
			m_bombCooldown->setOutlineColor(0xffffff);
			m_bombCooldown->setIcon(L"bomb.svg");
		}
		break;
	case FastPick:
		if (isActive) {
			m_pickaxeCooldown->updateCooldown(1.0f);
			m_pickaxeCooldown->setWidgetColor(0xf9c22b);
			m_pickaxeCooldown->setIcon(L"pickaxeSpeed.svg");
			m_powerUpText->setText(L"Quick pickaxe picked up!");
		}
		else {
			m_pickaxeCooldown->updateCooldown(0.0f);
			m_pickaxeCooldown->setWidgetColor(0x8d8e9e);
			m_pickaxeCooldown->setOutlineColor(0xffffff);
			m_pickaxeCooldown->setIcon(L"pickaxe.svg");
		}
		break;
	case QuickGrapple:
		if (isActive) {
			m_grappleCooldown->updateCooldown(1.0f);
			m_grappleCooldown->setWidgetColor(0xf9c22b);
			m_grappleCooldown->setIcon(L"grappleInfinity.svg");
			m_powerUpText->setText(L"Infinite grapple picked up!");
		}
		else {
			m_grappleCooldown->updateCooldown(0.0f);
			m_grappleCooldown->setWidgetColor(0x8d8e9e);
			m_grappleCooldown->setOutlineColor(0xffffff);
			m_grappleCooldown->setIcon(L"grapple.svg");
		}
		break;
	case EnemyOnScanner:
		if (isActive) {
			m_scannerCooldown->updateCooldown(1.0f);
			m_scannerCooldown->setWidgetColor(0xf9c22b);
			//m_scannerCooldown->setIcon(L"grappleInfinity.svg");
			m_powerUpText->setText(L"Heat scanner picked up!");
		}
		else {
			m_scannerCooldown->updateCooldown(0.0f);
			m_scannerCooldown->setWidgetColor(0x8d8e9e);
			m_scannerCooldown->setOutlineColor(0xffffff);
			//m_scannerCooldown->setIcon(L"scan.svg");
		}
		break;
	}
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
	EventListener::attach<Event_PowerupEffect>();
	EventListener::attach<Event_PickedUpPowerup>();
	EventListener::attach<BenchmarkEvent>();
	EventListener::attach<GameOverEvent>();
	EventListener::attach<SupplyLoadoutQuickViewEvent>();

	float2 screenSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	// UI
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> textBodyFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);
	std::shared_ptr<TextFormat> textDeadMessage = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);

	std::shared_ptr<TextFormat> textTimeLimit = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 40.0f);
	std::shared_ptr<TextFormat> textLoading = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> textObjective = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 18.0f);
	std::shared_ptr<TextFormat> textTips = std::make_shared<TextFormat>(L"Blogger Sans", 30.0f);

	std::shared_ptr<TextFormat> textIconFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);

	std::shared_ptr<TextFormat> textFPS = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);
	std::shared_ptr<TextFormat> textNetworkProtocol = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);
	std::shared_ptr<TextFormat> textHotspotSpawnNotice = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 40.0f);
	std::shared_ptr<TextFormat> textPowerupPickup = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> textControlsFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);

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

	{ // Control Widget Group
		const float2 screenEdgeOffset(25, 130);
		m_controlWidgetGroup = std::make_unique<UIGroup>();
		m_controlWidgetGroup->setTranslation(screenSize - screenEdgeOffset);
	}

	// Bottom right corner of the HUD
	float2 edgeOffset(25, 60);
	float2 abilityStep(0, 50 + 20);
	float2 gridCellSize(screenSize.x / 20.f, screenSize.y / 20);
	m_healthBar = std::make_unique<Healthbar>(GridPosition(float2(0, 0), float2(250.0f, 30.0f), HorAlign::Right, VerAlign::Center), 100.0f);
	m_healthBar->setTranslation(screenSize - edgeOffset - abilityStep * 0);
	m_grappleCooldown = std::make_unique<Cooldown>(GridPosition(float2(0, 0), float2(50.f, 50.f), HorAlign::Right, VerAlign::Center), L"grapple.svg");
	m_grappleCooldown->setTranslation(screenSize - edgeOffset - abilityStep * 1);
	m_bombCooldown = std::make_unique<Cooldown>(GridPosition(float2(0, 0), float2(50.f, 50.f), HorAlign::Right, VerAlign::Center), L"bomb.svg");
	m_bombCooldown->setTranslation(screenSize - edgeOffset - abilityStep * 2);
	m_pickaxeCooldown = std::make_unique<Cooldown>(GridPosition(float2(0, 0), float2(50.f, 50.f), HorAlign::Right, VerAlign::Center), L"pickaxe.svg");
	m_pickaxeCooldown->setTranslation(screenSize - edgeOffset - abilityStep * 3);
	m_scannerCooldown = std::make_unique<Cooldown>(GridPosition(float2(0, 0), float2(50.f, 50.f), HorAlign::Right, VerAlign::Center), L"scan.svg");
	m_scannerCooldown->setTranslation(screenSize - edgeOffset - abilityStep * 4);
	m_scoreboardCooldown = std::make_unique<Cooldown>(GridPosition(float2(0, 0), float2(50.f, 50.f), HorAlign::Right, VerAlign::Center), L"podium.svg");
	m_scoreboardCooldown->setTranslation(screenSize - edgeOffset - abilityStep * 5);

	// Texts describing controls
	m_grappleControl = std::make_unique<Text>(GridPosition(float2(), float2(200.0f, 50.0f), HorAlign::Right, VerAlign::Center), textControlsFormat, Controls::getBinding(Controls::GRAPPLE));
	m_grappleControl->setTranslation(screenSize - (edgeOffset + float2(50 + 20, 0)) - abilityStep * 1);
	m_bombControl = std::make_unique<Text>(GridPosition(float2(), float2(200.0f, 50.0f), HorAlign::Right, VerAlign::Center), textControlsFormat, Controls::getBinding(Controls::SECONDARY));
	m_bombControl->setTranslation(screenSize - (edgeOffset + float2(50 + 20, 0)) - abilityStep * 2);
	m_pickaxeControl = std::make_unique<Text>(GridPosition(float2(), float2(200.0f, 50.0f), HorAlign::Right, VerAlign::Center), textControlsFormat, Controls::getBinding(Controls::PRIMARY));
	m_pickaxeControl->setTranslation(screenSize - (edgeOffset + float2(50 + 20, 0)) - abilityStep * 3);
	m_scannerControl = std::make_unique<Text>(GridPosition(float2(), float2(200.0f, 50.0f), HorAlign::Right, VerAlign::Center), textControlsFormat, Controls::getBinding(Controls::SCAN));
	m_scannerControl->setTranslation(screenSize - (edgeOffset + float2(50 + 20, 0)) - abilityStep * 4);
	m_scoreboardControl = std::make_unique<Text>(GridPosition(float2(), float2(200.0f, 50.0f), HorAlign::Right, VerAlign::Center), textControlsFormat, Controls::getBinding(Controls::SCOREBOARD));
	m_scoreboardControl->setTranslation(screenSize - (edgeOffset + float2(50 + 20, 0)) - abilityStep * 5);

	// Control Widgets
	addControlWidget(L"listIcon.svg", Controls::CONTROLS_OVERVIEW); // shows controls for loadout
	addControlWidget(L"podium.svg", Controls::SCOREBOARD);
	addControlWidget(L"scan.svg", Controls::SCAN);
	addControlWidget(L"weapon_switch_icon.svg", Controls::INTERACT);

	// These do not use cooldown
	m_pickaxeCooldown->updateCooldown(0.0f);
	m_scoreboardCooldown->updateCooldown(0.0f);

	// Set skew of all bottom right elements
	m_healthBar->setSkew(0.0f, 5.0f);
	m_bombCooldown->setSkew(0.0f, 5.0f);
	m_grappleCooldown->setSkew(0.0f, 5.0f);
	m_pickaxeCooldown->setSkew(0.0f, 5.0f);
	m_scannerCooldown->setSkew(0.0f, 5.0f);
	m_scoreboardCooldown->setSkew(0.0f, 5.0f);
	m_bombControl->setSkew(0.0f, 5.0f);
	m_grappleControl->setSkew(0.0f, 5.0f);
	m_scannerControl->setSkew(0.0f, 5.0f);
	m_pickaxeControl->setSkew(0.0f, 5.0f);
	m_scoreboardControl->setSkew(0.0f, 5.0f);

	// Bottom left corner of the HUD
	m_playerInformation = std::make_unique<PlayerInformation>(GridPosition(GRID_X::X1, GRID_Y::Y1, 300.0f, 100.0f, GRID_POSITION_TYPE::BOTTOM_LEFT));
	m_playerInformation->setSkew(0.0f, -5.0f);

	// Top of the HUD
	m_timeLimitText = std::make_unique<Text>(GridPosition(GRID_X::X13, GRID_Y::Y1, 200.0f, 80.0f, GRID_POSITION_TYPE::TOP), textTimeLimit, L"Time Left:");
	m_timeLimitIcon = std::make_unique<SVGLoader>(GridPosition(GRID_X::X7, GRID_Y::Y1, 40.0f, 40.0f, GRID_POSITION_TYPE::TOP), L"time8_8.svg");
	m_hotspotNotice = std::make_unique<HotspotEventNotice>(GridPosition(GRID_X::X10, GRID_Y::Y7, 800.0f, 80.0f, GRID_POSITION_TYPE::TOP), textHotspotSpawnNotice, L"A hotspot has spawned!");
	m_objectiveText = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y3, 250.0f, 50.0f, GRID_POSITION_TYPE::TOP), textObjective, L"Objective:");
	m_depositInfo = std::make_unique<DepositInfo>();
	m_larryWarning = std::make_unique<SVGLoader>(GridPosition(float2(), float2(80.0f, 80.0f)), L"LarryWarning.svg");
	m_larryWarning->setTranslation(float2(screenSize.x / 2, 250));

	// Botton of the HUD
	m_powerUpText = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y3, 500.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM), textPowerupPickup, L":");

	// Top left of the HUD, currently server information
	m_fpsText = std::make_unique<Text>(GridPosition(GRID_X::XMIN, GRID_Y::YMIN, 150.0f, 80.0f, GRID_POSITION_TYPE::TOP_LEFT), textFPS, L"FPS");
	//m_fpsText->setColor(0xd5e04b, 1.0f);
	m_protocolText = std::make_unique<Text>(GridPosition(GRID_X::XMIN, GRID_Y::Y1, 150.0f, 80.0f, GRID_POSITION_TYPE::TOP_LEFT), textNetworkProtocol, L"protocol");
	//m_protocolText->setColor(0xd5e04b, 1.0f);
	m_killfeed = std::make_unique<Killfeed>(GridPosition(GRID_X::XMIN, GRID_Y::YMIN, 450.0f, 80.0f, GRID_POSITION_TYPE::TOP_RIGHT));

	// Event text at the center
	m_nearDeposit = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y15, 300.0f, 50.0f, GRID_POSITION_TYPE::CENTER), textBodyFormat, L"Collect minerals to deposit");
	m_dead = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y10, 300.0f, 50.0f, GRID_POSITION_TYPE::CENTER), textDeadMessage, L"You are dead!");

	// Waiting for players
	m_waitingText = std::make_unique<Text>(GridPosition(float2(), float2(300, 75)), textLoading, L"Loading...");
	m_tipsText = std::make_unique<Text>(GridPosition(0, 0, 1000, 50), textTips, L"Tips 101");
	m_blackImage = std::make_unique<Image>(GridPosition(0.0f, 0.f, (float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y), L"Black.png");
	m_waitingImage = std::make_unique<Image>(GridPosition(0.0f, 0.f, (float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y), L"Loading.png");

	// pickaxe & mineral animation
	m_svg_pickaxe = std::make_unique<SVGLoader>(GridPosition(float2(), float2(80.f, 80.f), HorAlign::Left, VerAlign::Bottom), L"pickaxe.svg");
	m_svg_mineral = std::make_unique<SVGLoader>(GridPosition(float2(), float2(80.f, 80.f), HorAlign::Center, VerAlign::Bottom), L"minerals.svg");

	m_tipsLibrary.push_back(L"Moles are insectivores, eating 70-100% of their weight in worms, grubs and insects each day");
	m_tipsLibrary.push_back(L"Moles can dig up to 18 feet in one hour");
	m_tipsLibrary.push_back(L"Unfortunately, though adorable in appearance, moles should not be kept as pets");
	m_tipsLibrary.push_back(L"With a grappling hook and couple of dynamites, moles become deadly miners");
	m_tipsLibrary.push_back(L"Deep underground, moles mostly live on blood, sweat and tears from their enemies");
	m_tipsLibrary.push_back(L"Power-ups that give moles various boosts can be found underground in geodes");
	m_tipsLibrary.push_back(L"Deposit stations are used to store all minerals collected by moles");
	m_tipsLibrary.push_back(L"Because of moles competitive nature, they have a hard time sharing with others");
	m_tipsLibrary.push_back(L"Because of global warming, unstable mineral deposits may explode and generate a high-density bubble of minerals");
	m_tipsLibrary.push_back(L"Moles are stress sensitive animals which is why mining sessions are done in short intervals");
	m_tipsLibrary.push_back(L"Moles' desire for minerals have always been one of the world's greatest mysteries");

	m_tipsText->setText(m_tipsLibrary[rand() % m_tipsLibrary.size()]);

	m_UIPowerupSlots = std::make_unique<PowerupSlots>();
	m_UIPowerupSlots->setTranslation(screenSize - float2(430, 75));
	//m_UIPowerupSlots->setSkew(float2(0.f, 5.f));

	m_healingFlash.setHealing(true);
	m_healingFlash.setVisibility(false);

	m_gameWonText = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y15, 200.0f, 80.0f, GRID_POSITION_TYPE::TOP), textTimeLimit, L"DEFEAT");
	m_gameWonText->setVisibility(false);

	{ // jetpack UI
		m_jetpackUI = std::make_unique<JetpackUI>();
		m_jetpackUI->setTranslation(float2(screenSize.x / 4.f, screenSize.y / 2.f));
	}
	{ // scanner UI
		m_scannerUI = std::make_unique<ScannerUI>();
		m_scannerUI->setTranslation(float2(screenSize.x / 2.f, screenSize.y));
	}
	{ // Loadout Quick View UI
		m_loadoutQuickViewUI = std::make_unique<LoadoutQuickViewUI>(GridPosition(float2(0, 0), screenSize, HorAlign::Left, VerAlign::Top));
	}

	m_sceneManager.load();
}

void PlayState::init()
{
	m_gameWon = false;
}

void PlayState::update(double dt)
{
	if (m_sceneManager.isLoaded())
	{
		if (Client::getInstance()->m_gameState == ClientGameState::scoreboard)
		{
			push<PostMatchScoreState>();
			Client::getInstance()->resetReadySet();
			AudioController::getInstance()->flush(SoundType::Effect);
		}
		// This check is not necessary as PostMatchScoreState pops to MenuState
		// But it remains to improve application stability.
		if (Client::getInstance()->m_gameState == ClientGameState::lobby)
		{
			pop_one(false);
			Client::getInstance()->resetReadySet();
			AudioController::getInstance()->flush(SoundType::Effect);
		}

		if (Client::getInstance()->m_gameState == ClientGameState::disconnected)
		{
			pop_one(false);
			AudioController::getInstance()->flush(SoundType::Effect);
		}

		if (m_inPauseMenu)
		{
			m_pauseMenu.update();

			if (m_pauseMenu.settingsButtonPressed())
			{
				if (Client::getInstance()->m_gameState == ClientGameState::inGame)
				{
					if (Client::getInstance()->m_gameTimeLimit > 1.0f)
						push<SettingsUIState>();
				}
				else
				{
					push<SettingsUIState>();
				}
			}

			if (m_pauseMenu.controlsButtonPressed())
			{
				if (Client::getInstance()->m_gameState == ClientGameState::inGame)
				{
					if (Client::getInstance()->m_gameTimeLimit > 1.0f)
						push<ControlsUIState>();
				}
				else
				{
					push<ControlsUIState>();
				}
			}
			if (m_pauseMenu.backButtonPressed())
			{
				if (Client::getInstance()->m_steamConnected)
					Client::getInstance()->disconnect();
				pop_one(false);
				AudioController::getInstance()->flush(SoundType::Effect);
			}

			if (GP::getInstance()->gamePadPressed(GamePadButton::B))
				m_inPauseMenu = false;
		}

		// check if done loading scene this frame
		if (!m_loaded)
		{
			m_loaded = true;
			m_waitingText->setText(L"Waiting For Players...");
			Client::getInstance()->doneLoadingMap();
		}

		m_bombControl->setText(Controls::getBinding(Controls::SECONDARY));
		m_grappleControl->setText(Controls::getBinding(Controls::GRAPPLE));
		m_scannerControl->setText(Controls::getBinding(Controls::SCAN));
		m_pickaxeControl->setText(Controls::getBinding(Controls::PRIMARY));
		m_scoreboardControl->setText(Controls::getBinding(Controls::SCOREBOARD));

		if (!m_powerupEffectStateList[PowerupType::EnemyOnScanner].isActive()) {
			m_scannerCooldown->updateCooldown(m_sceneManager->getScene().m_mc->getScannerCooldown());
			m_scannerCooldown->setCooldownColor(m_sceneManager->getScene().m_mc->isWaitingForScannerCooldown() ? 0xae2334 : 0x8d8e9e);
		}

		if (Controls::controlPressed(Controls::PAUSE))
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
			pop_one(false);
			AudioController::getInstance()->flush(SoundType::Effect);
		}
#endif

		if (Client::getInstance()->m_gameState == ClientGameState::inGame || !Client::getInstance()->m_networkActive) //If we are online only run if we have started a match, if not, then hop-and-play
		{
			if (m_inLoadingScreen)
			{
				// disable loading screen
				m_inLoadingScreen = false;
				IO::get()->setMouseModeRelative();
			}

			Profiler::start("SceneManager");
			m_sceneManager->update(dt);
			Profiler::stop();
		}

		if (m_gameWon)
		{
			m_postMatchDelayTimer -= (float)dt;

			if (m_postMatchDelayTimer <= 0)
			{
				Client::getInstance()->m_gameState = ClientGameState::scoreboard;
			}
		}

		Profiler::start("Update scoreboard");
		std::vector<ServerToClient::ScoreBoardData> playerStats = Client::getInstance()->m_playerStats;

		//Sort the list by score in bank + inventory
		std::vector<ServerToClient::ScoreBoardData> sortedStats = playerStats;
		qsort(sortedStats.data(), sortedStats.size(), sizeof(ServerToClient::ScoreBoardData), [](const void* a, const void* b) {
			ServerToClient::ScoreBoardData* ta = (ServerToClient::ScoreBoardData*)a;
		ServerToClient::ScoreBoardData* tb = (ServerToClient::ScoreBoardData*)b;
		return (tb->bank + tb->inventory) - (ta->bank + ta->inventory);
			});

		//If teams -> Divide into seperate vectors dependent on color. Otherwise, put them all at index=0
		std::vector<ServerToClient::ScoreBoardData> sortedStatsGroupedByColor[8];
		if (Client::getInstance()->m_teams)
		{
			TeamColors col;

			for (int i = 0; i < 8; i++)
				for (int j = 0; j < sortedStats.size(); j++)
					if (sortedStats.at(j).color == col.m_colorList[i])
						sortedStatsGroupedByColor[i].push_back(sortedStats.at(j));

			Client::getInstance()->m_playerScoreBank = 0;
		}
		else
			sortedStatsGroupedByColor[0] = sortedStats;

		//Update info in scoreboard
		int teamScore[8] = { 0 };
		int entryIndex = 0;
		int colorIndex = 0;
		for (int col = 0; col < 8; col++)
		{
			if (sortedStatsGroupedByColor[col].size() == 0) //If noone is in this team -> skip to next iteration.
				continue;

			for (int i = 0; i < sortedStatsGroupedByColor[col].size(); i++)
				teamScore[col] += sortedStatsGroupedByColor[col].at(i).bank;

			//Display team name and total score if teams=true
			if (Client::getInstance()->m_teams)
			{
				TeamColors names;
				if (entryIndex < m_scoreBoard.size())
				{
					std::string team = names.m_teamNames[col] + ": " + std::to_string(teamScore[col]);
					m_scoreBoard.at(entryIndex).text->setText(std::wstring(team.begin(), team.end()));
				}
				else
				{
					createNewEntry(entryIndex, names.m_teamNames[col], true);

					unsigned long hex = (((int)(names.m_colorList[col].x * 255) & 0xff) << 16)
						+ (((int)(names.m_colorList[col].y * 255) & 0xff) << 8)
						+ ((int)(names.m_colorList[col].z * 255) & 0xff);

					m_scoreBoard.at(entryIndex).background->setColor(hex);
				}

				entryIndex++;
			}

			//Display players + stats
			for (int i = 0; i < sortedStatsGroupedByColor[col].size(); i++)
			{
				float3 color = sortedStatsGroupedByColor[col].at(i).color;
				unsigned long hex = (((int)(color.x * 255) & 0xff) << 16)
					+ (((int)(color.y * 255) & 0xff) << 8)
					+ ((int)(color.z * 255) & 0xff);

				if (Client::getInstance()->m_teams && color == Client::getInstance()->m_playerColor)
					Client::getInstance()->m_playerScoreBank += sortedStatsGroupedByColor[col].at(i).bank;

				std::string stats = sortedStatsGroupedByColor[col].at(i).name;
				stats.append(" [" + std::to_string((int)std::ceil(sortedStatsGroupedByColor[col].at(i).ping)) + " ms]\n");
				stats.append("Bank: " + std::to_string(sortedStatsGroupedByColor[col].at(i).bank));
				stats.append("   ");
				stats.append("Inventory: " + std::to_string(sortedStatsGroupedByColor[col].at(i).inventory));

				// Information for playerInformation widget
				ClientID id = sortedStatsGroupedByColor[col].at(i).id;
				std::wstring name = std::wstring(sortedStatsGroupedByColor[col].at(i).name.begin(), sortedStatsGroupedByColor[col].at(i).name.end());
				std::wstring inventory = std::to_wstring(sortedStatsGroupedByColor[col].at(i).inventory);
				std::wstring deposit = std::to_wstring(sortedStatsGroupedByColor[col].at(i).bank);
				int ping = (int)std::ceil(sortedStatsGroupedByColor[col].at(i).ping);

				if (entryIndex < m_scoreBoard.size())
				{
					TeamColors names;
					m_scoreBoard.at(entryIndex).text->setText(std::wstring(stats.begin(), stats.end()));
					m_scoreBoard.at(entryIndex).background->setColor(hex);

					if (!Client::getInstance()->m_teams)
						m_playerInformation->updateInformation(id, entryIndex, name, inventory, deposit, hex, ping);
				}
				else
				{
					createNewEntry(entryIndex, stats, false);

					if (!Client::getInstance()->m_teams)
						m_playerInformation->createNewEntry(id, entryIndex, name, inventory, deposit, hex, ping);
				}

				entryIndex++;
				colorIndex++;
			}
		}

		//If m_scoreBoard.size() > entryIndex -> someone has left the game -> clear vectors for next Update()
		if (m_scoreBoard.size() > entryIndex)
		{
			m_scoreBoard.clear();

			if (!Client::getInstance()->m_teams)
				m_playerInformation->clearEntries();
		}

		m_playerInformation->setSkew(0.0f, -5.0f);
		m_playerInformation->update(dt);
		Profiler::stop();

		// Should the damage flash be rendered
		if (m_flashCooldown >= 0.0f)
		{
			m_flashCooldown -= (float)dt;
			m_damageFlash.setOpactiy(m_flashCooldown);
		}

		//Larry warning
		if (Client::getInstance()->m_playerScoreInventory >= MINERAL_AGGRO_COUNT && Client::getInstance()->m_lobbySettings.wormCount > 0)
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
		m_crosshair.updateHitmarker(dt);
		m_hotspotNotice->update(dt);
		m_depositInfo->update(dt);
		m_killfeed->updateKillfeed(dt);
		m_healthBar->updateAnimation(dt);
		m_jetpackUI->update(dt);
		m_scannerUI->update(dt);
		m_scannerUI->setCharge(
			1.f - m_sceneManager->getScene().m_mc->getScannerCooldown(),	// charge
			m_sceneManager->getScene().m_mc->isScannerActive(),				// isActive
			m_sceneManager->getScene().m_mc->isWaitingForScannerCooldown());// waiting for full charge

		// Update cooldowns for powerups
		for (size_t i = 0; i < m_powerupEffectStateList.size(); i++) {
			PowerupEffectUIInfo& powerupInfo = m_powerupEffectStateList[i];
			PowerupType type = (PowerupType)i;
			if (powerupInfo.isActive()) {
				powerupInfo.timer -= (float)dt;
				float normCooldown = Clamp<float>(powerupInfo.timer / powerupInfo.duration, 0, 1);
				switch (type)
				{
				case Cluster:
					m_bombCooldown->updateCooldown(normCooldown);
					break;
				case FastPick:
					m_pickaxeCooldown->updateCooldown(normCooldown);
					break;
				case QuickGrapple:
					m_grappleCooldown->updateCooldown(normCooldown);
					break;
				case EnemyOnScanner:
					m_scannerCooldown->updateCooldown(normCooldown);
					break;
				}

				if (!powerupInfo.isActive()) {
					setPowerupUIProperties(type, false);
				}
			}
		}

		// update powerup pickup popup timer
		m_powerupPickUpPopupTimer = max(m_powerupPickUpPopupTimer - (float)dt, 0);

		// Loadout Quick View
		if (Controls::controlPressed(Controls::CONTROLS_OVERVIEW) && !m_inPauseMenu)
			m_loadoutQuickViewUI->activate();
		m_loadoutQuickViewUI->update(dt);
	}

	// update loading screen
	if (m_inLoadingScreen)
	{
		m_loadingScreenAnimationTimer += (float)dt;

		switch (m_tipsState)
		{
		case PlayState::Tips_FadeIn: {
			m_tipsTimer += (float)dt;
			if (m_tipsTimer > m_tipsFadeTime) {
				m_tipsTimer = 0;
				m_tipsState = Tips_Visible;
			}
			break;
		}
		case PlayState::Tips_Visible: {
			bool activated = Controls::controlPressed(Controls::ControlFunction::PRIMARY) ||
				Controls::controlPressed(Controls::ControlFunction::GRAPPLE) ||
				Controls::controlPressed(Controls::ControlFunction::INTERACT) ||
				Controls::controlPressed(Controls::ControlFunction::JUMP);
			if (activated) {
				m_tipsTimer = 0;
				m_tipsState = Tips_FadeOut;
			}
			break;
		}
		case PlayState::Tips_FadeOut: {
			m_tipsTimer += (float)dt;
			if (m_tipsTimer > m_tipsFadeTime) {
				m_tipsTimer = 0;
				m_tipsState = Tips_Hidden;
			}
			break;
		}
		case PlayState::Tips_Hidden: {
			m_tipsTimer += (float)dt;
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

void PlayState::createNewEntry(int i, std::string stats, bool header)
{
	if (header)
	{
		std::shared_ptr<TextFormat> format = std::make_shared<TextFormat>(L"Blogger Sans", 24.0f);
		format->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
		format->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
		GRID_Y row = static_cast<GRID_Y>(3 + i * 2);

		TeamEntry newEntry;
		newEntry.text = std::make_unique<Text>(GridPosition(GRID_X::X2, row, 200.0f, 48.0f, GRID_POSITION_TYPE::TOP_LEFT), format, std::wstring(stats.begin(), stats.end()));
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
		newEntry.text = std::make_unique<Text>(GridPosition(GRID_X::X2, row, 200.0f, 48.0f, GRID_POSITION_TYPE::TOP_LEFT), format, std::wstring(stats.begin(), stats.end()));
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
}

void PlayState::drawUI()
{
	Profiler::start("Begin 2D Draw");
	Graphics2D::BeginDraw();
	Profiler::stop();
	if (m_inLoadingScreen)
	{
		drawLoadingScreen();
	}
	else if (m_sceneManager.isLoaded())
	{
		if (!m_gameWon)
		{
			if ((Client::getInstance()->m_gameState == ClientGameState::inGame || !Client::getInstance()->m_networkActive) && m_renderHud)
			{
				Profiler::start("SceneManager");
				m_sceneManager->drawUI();
				Profiler::stop();

				Profiler::start("Damage Effect");
				m_damageEffect.render();
				m_damageFlash.render();
				m_healingFlash.render();
				Profiler::stop();

				//Profiler::start("Cooldowns");
				//m_bombCooldown->render();
				//m_grappleCooldown->render();
				//m_pickaxeCooldown->render();
				//m_scannerCooldown->render();

				//m_bombControl->render();
				//m_grappleControl->render();
				//m_scannerControl->render();
				//m_pickaxeControl->render();
				//Profiler::stop();

				Profiler::start("Control Widgets");
				m_controlWidgetGroup->render();
				Profiler::stop(); // Control Widgets

				Profiler::start("HealthBar");
				m_healthBar->render();
				Profiler::stop();

				Profiler::start("Leaderboard");
				m_playerInformation->render();
				Profiler::stop();

				Profiler::start("LarryWarning");
				if (m_showLarryWarning)
					m_larryWarning->render();
				Profiler::stop();

				Profiler::start("Jetpack UI");
				m_jetpackUI->render();
				Profiler::stop();

				m_scannerUI->render();

				if (Client::getInstance()->m_gameState != ClientGameState::offline)
				{
					//m_scoreboardCooldown->render();
					//m_scoreboardControl->render();
					m_killfeed->render();

					if (m_playerDead)
					{
						int timer = (int)std::ceil(m_respawnCooldown);
						std::wstring message = L"You are dead! \n Respawning in " + std::to_wstring((int)std::ceil(timer));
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
				}

				if (Client::getInstance()->m_gameState != ClientGameState::offline)
				{
					calculateTimeLimit((int)std::ceil(Client::getInstance()->m_gameTimeLimit));
					m_timeLimitText->render();
					m_timeLimitIcon->render();
					m_objectiveText->render();

					if (Controls::controlDown(Controls::SCOREBOARD) && Client::getInstance()->m_teams)
					{
						for (int i = 0; i < m_scoreBoard.size(); i++)
						{
							m_scoreBoard.at(i).background->render();
							m_scoreBoard.at(i).text->render();
						}
					}
				}

				if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE)
				{
					Profiler::start("Crosshair");
					if (!m_playerDead)
						m_crosshair.render();
					Profiler::stop();
				}
				else
				{
					m_pauseMenu.drawUI();
					if (!Controls::usingGamePad())
						m_mouse.render();
				}

				Profiler::start("FPS");
				m_fpsText->setText(L"FPS: " + std::to_wstring((int)std::ceil(m_fps)));
				m_fpsText->render();
				Profiler::stop();

#if DEV_MODE
				std::wstring wstr = L"offline";
				if (Client::getInstance()->m_gameState != ClientGameState::offline)
					wstr = L"TCP/UDP";
				m_protocolText->setText(wstr);
				m_protocolText->render();
#endif
				Profiler::start("Hotspot");
				m_hotspotNotice->render();
				Profiler::stop();

				m_depositInfo->render();
				//m_UIPowerupSlots->render();

				if (Controls::controlDown(Controls::CONTROLS_OVERVIEW) && !m_inPauseMenu)
					m_loadoutQuickViewUI->render();
			}
			else
			{
				if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
				{
					m_pauseMenu.drawUI();
					if (!Controls::usingGamePad())
						m_mouse.render();
				}
			}
		}
		else
		{
			m_gameWonText->render();
		}
	}
	Profiler::start("End 2D Draw");
	Graphics2D::EndDraw();
	Profiler::stop();
}

void PlayState::play()
{
	IO::get()->setMouseModeAbsolute();

	if ((Client::getInstance()->m_teams || Client::getInstance()->m_gameState == ClientGameState::offline) && m_playerInformation->getSize() == 0)
		m_playerInformation->createNewEntry(0, 0, str2wstr(Client::getInstance()->m_name), L"0", L"0", 0xffffff, 0);
}

void PlayState::pause()
{
	//Is never called
}

void PlayState::restart()
{

}
