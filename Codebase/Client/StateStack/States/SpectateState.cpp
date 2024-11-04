#include "pch.h"
#include "SpectateState.h"
#include "Controls.h"
#include "Profiler.h"
#include "States.h"

void SpectateState::calculateTimeLimit(int seconds)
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

void SpectateState::onEvent(const Event* e)
{
	EventID id = e->getID();

	if (GameTimeEvent::getEventID() == id)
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
	else if (UpdateKillfeedEvent::getEventID() == id)
	{
		const UpdateKillfeedEvent* v = static_cast<const UpdateKillfeedEvent*>(e);
		Killfeed::KillFeedInput input;
		input.murderName = v->murder;
		input.murderColor = v->murderColor;
		input.weaponImageFile = v->weapon;
		input.victimName = v->victim;
		input.victimColor = v->victimColor;
		input.isPlayer = v->whoIsPlayer;
		m_killfeed->addKill(input);
	}
}

void SpectateState::drawLoadingScreen()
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
	case SpectateState::Tips_FadeIn:
		tipsAnim = Map(m_tipsTimer, 0, m_tipsFadeTime, 0, 0.5f);
		tipsOpacity = 1 - abs((float)pow(tipsAnim * 2 - 1, 3));
		tipsOffset = (float)pow(tipsAnim * 2 - 1, 3);
		break;
	case SpectateState::Tips_Visible:
		tipsOpacity = 1.f;
		tipsOffset = 0.f;
		break;
	case SpectateState::Tips_FadeOut:
		tipsAnim = Map(m_tipsTimer, 0, m_tipsFadeTime, 0.5f, 1.f);
		tipsOpacity = 1 - abs((float)pow(tipsAnim * 2 - 1, 3));
		tipsOffset = (float)pow(tipsAnim * 2 - 1, 3);
		break;
	case SpectateState::Tips_Hidden:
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

	float2 center = float2(clientSize.x - 150, clientSize.y - 60);
	float2 pickaxePosition = center + float2(-35, 0);
	float2 mineralPosition = center + float2(30, -45);

	float pickSpeed = 1.f;
	float pickAnim = anim * DirectX::XM_PI * 1.f * pickSpeed;

	m_svg_pickaxe->setAbsolutePosition(pickaxePosition.x, pickaxePosition.y);
	m_svg_pickaxe->setTranslation(pickaxePosition.x - 0, pickaxePosition.y - 80);
	float pickRot = -(1 - (float)pow(1 - abs(cos(pickAnim)), 6)) * 30 - 30;
	m_svg_pickaxe->setRotation(pickRot);
	m_svg_pickaxe->render();

	float mineralAnim = anim;
	mineralAnim = Map(mineralAnim, 0.5f, 0.7f, 0, 1);
	mineralAnim = Clamp<float>(mineralAnim, 0, 1);

	m_svg_mineral->setAbsolutePosition(mineralPosition.x, mineralPosition.y);
	m_svg_mineral->setTranslation(mineralPosition.x - 40, mineralPosition.y - 40);
	float mineralRot = sin(mineralAnim * DirectX::XM_PI * 2 * 1) * 10;
	m_svg_mineral->setRotation(mineralRot);
	float mineralScale = Map(-sin(mineralAnim * DirectX::XM_PI * 4), -1, 1, 0.9f, 1.1f);
	m_svg_mineral->setScale(mineralScale);
	m_svg_mineral->render();

	// loading state text
	m_waitingText->setAbsolutePosition(center.x, center.y + 30);
	m_waitingText->render();

	// mouse
	m_mouse.render();
}

SpectateState::SpectateState() : StateItem("SpectateState")
{
	m_sceneManager.load();

	EventListener::attach<DelegatePlayerHealthEvent>();
	EventListener::attach<DelegatePlayerInventoryEvent>();
	EventListener::attach<PlayerNearDepositStationEvent>();
	EventListener::attach<GrapplingCooldownEvent>();
	EventListener::attach<GrapplingChargeEvent>();
	EventListener::attach<GrapplingReachabilityEvent>();
	EventListener::attach<BombCooldownEvent>();
	EventListener::attach<PlayerDeadEvent>();
	EventListener::attach<GameTimeEvent>();
	EventListener::attach<FPSEvent>();
	EventListener::attach<NetworkProtocolEvent>();
	EventListener::attach<DropAmountEvent>();
	EventListener::attach<RenderDamageFlashEvent>();
	EventListener::attach<RenderHitMarkerEvent>();
	EventListener::attach<UpdateKillfeedEvent>();

	float2 screenSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	// UI
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> textBodyFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);
	std::shared_ptr<TextFormat> textDeadMessage = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);

	std::shared_ptr<TextFormat> textTimeLimit = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 40.0f);
	std::shared_ptr<TextFormat> textLoading = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
	std::shared_ptr<TextFormat> textObjective = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 18.0f);
	std::shared_ptr<TextFormat> textTips = std::make_shared<TextFormat>(L"Blogger Sans", 30.0f);

	std::shared_ptr<TextFormat> textIconFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);

	std::shared_ptr<TextFormat> textFPS = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);
	std::shared_ptr<TextFormat> textNetworkProtocol = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);
	std::shared_ptr<TextFormat> textHotspotSpawnNotice = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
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

	// Top of the HUD
	m_timeLimitText = std::make_unique<Text>(GridPosition(GRID_X::X13, GRID_Y::Y1, 200.0f, 80.0f, GRID_POSITION_TYPE::TOP), textTimeLimit, L"Time Left:");
	m_timeLimitIcon = std::make_unique<SVGLoader>(GridPosition(GRID_X::X7, GRID_Y::Y1, 40.0f, 40.0f, GRID_POSITION_TYPE::TOP), L"time8_8.svg");
	m_hotspotNotice = std::make_unique<HotspotEventNotice>(GridPosition(GRID_X::X10, GRID_Y::Y5, 200.0f, 80.0f, GRID_POSITION_TYPE::TOP), textHotspotSpawnNotice, L"A hotspot has spawned!");

	// Top left of the HUD, currently server information
	m_fpsText = std::make_unique<Text>(GridPosition(GRID_X::XMIN, GRID_Y::YMIN, 150.0f, 80.0f, GRID_POSITION_TYPE::TOP_LEFT), textFPS, L"FPS");
	m_protocolText = std::make_unique<Text>(GridPosition(GRID_X::XMIN, GRID_Y::Y1, 150.0f, 80.0f, GRID_POSITION_TYPE::TOP_LEFT), textNetworkProtocol, L"protocol");


	m_killfeed = std::make_unique<Killfeed>(GridPosition(GRID_X::XMIN, GRID_Y::YMIN, 450.0f, 80.0f, GRID_POSITION_TYPE::TOP_RIGHT));

	// Waiting for players
	m_waitingText = std::make_unique<Text>(GridPosition(0, 0, 1000, 50), textLoading, L"Loading...");
	m_tipsText = std::make_unique<Text>(GridPosition(0, 0, 1000, 50), textTips, L"Tips 101");
	m_blackImage = std::make_unique<Image>(GridPosition(0.0f, 0.f, (float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y), L"Black.png");
	m_waitingImage = std::make_unique<Image>(GridPosition(0.0f, 0.f, (float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y), L"Loading.png");

	// pickaxe & mineral animation
	m_svg_pickaxe = std::make_unique<SVGLoader>(GridPosition(0, 0, 80.0f, 80.0f), L"pickaxe.svg");
	m_svg_mineral = std::make_unique<SVGLoader>(GridPosition(GRID_X::X7, GRID_Y::Y1, 80.0f, 80.0f, GRID_POSITION_TYPE::TOP), L"minerals.svg");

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
}

void SpectateState::init()
{

}

void SpectateState::update(double dt)
{
	if (m_sceneManager.isLoaded())
	{
		if (Client::getInstance()->m_gameState == ClientGameState::scoreboard) {
			pop_one(false);
			Client::getInstance()->resetReadySet();
			AudioController::getInstance()->flush(SoundType::Effect);
		}
		if (Client::getInstance()->m_gameState == ClientGameState::disconnected // Disconnected from server
			|| Client::getInstance()->m_gameState == ClientGameState::offline) // Left by choice
		{
			Client::getInstance()->leaveLobby();
			pop_one(false);
			AudioController::getInstance()->flush(SoundType::Effect);
		}

		IO* io = IO::get();
		if (io->keyDown(DirectX::Keyboard::D1))
			m_sceneManager->orbitPlayer(0);
		else if (io->keyDown(DirectX::Keyboard::D2))
			m_sceneManager->orbitPlayer(1);
		else if (io->keyDown(DirectX::Keyboard::D3))
			m_sceneManager->orbitPlayer(2);
		else if (io->keyDown(DirectX::Keyboard::D4))
			m_sceneManager->orbitPlayer(3);
		else if (io->keyDown(DirectX::Keyboard::D5))
			m_sceneManager->orbitPlayer(4);
		else if (io->keyDown(DirectX::Keyboard::D6))
			m_sceneManager->orbitPlayer(5);
		else if (io->keyDown(DirectX::Keyboard::D7))
			m_sceneManager->orbitPlayer(6);
		else if (io->keyDown(DirectX::Keyboard::D8))
			m_sceneManager->orbitPlayer(7);


		if (m_inPauseMenu)
		{
			if (m_pauseMenu.settingsButtonPressed())
			{
				if (Client::getInstance()->m_gameState == ClientGameState::spectateGame)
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
				Client::getInstance()->disconnect();
				pop_one(false);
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

		if (Controls::controlPressed(Controls::PAUSE))
			m_inPauseMenu = !m_inPauseMenu;

		if (m_inPauseMenu)
			IO::get()->setMouseModeAbsolute();
		else
			IO::get()->setMouseModeRelative();

#if DEV_MODE
		if (IO::keyPressed(DirectX::Keyboard::Keys::Back))
			pop_one(false);
#endif

		if (m_inLoadingScreen && m_sceneManager.isLoaded()) // disable loading screen when we have loaded
		{
			m_inLoadingScreen = false;
			IO::get()->setMouseModeRelative();
		}

		Profiler::start("SceneManager");
		m_sceneManager->update(dt);
		Profiler::stop();

		Profiler::start("Update scoreboard");
		std::vector<ServerToClient::ScoreBoardData> playerStats = Client::getInstance()->m_playerStats;

		//Sort the list by score in bank + inventory
		std::vector<ServerToClient::ScoreBoardData> sortedStats;
		while (playerStats.size() > 0)
		{
			int max = (int)playerStats.size() - 1;
			for (int i = 0; i < playerStats.size(); i++)
			{
				if (playerStats.at(i).bank + playerStats.at(i).inventory >= playerStats.at(max).bank + playerStats.at(max).inventory)
				{
					max = i;
				}
			}
			sortedStats.push_back(playerStats.at(max));
			playerStats.erase(playerStats.begin() + max);
		}

		// Divide into seperate vectors dependent on color. Otherwise, put them all at index=0
		std::vector<ServerToClient::ScoreBoardData> sortedStatsGroupedByColor[8];

		TeamColors col;
		for (int i = 0; i < 8; i++)
			for (int j = 0; j < sortedStats.size(); j++)
				if (sortedStats.at(j).color == col.m_colorList[i])
					sortedStatsGroupedByColor[i].push_back(sortedStats.at(j));

		Client::getInstance()->m_playerScoreBank = 0;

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
				}
				else
				{
					createNewEntry(entryIndex, stats, false);
				}

				entryIndex++;
				colorIndex++;
			}
		}

		//If m_scoreBoard.size() > entryIndex -> someone has left the game -> clear vectors for next Update()
		if (m_scoreBoard.size() > entryIndex)
		{
			m_scoreBoard.clear();
		}
		Profiler::stop();

		// Update UI animation and feedback
		m_hotspotNotice->update(dt);
		m_killfeed->updateKillfeed(dt);
	}

	// update loading screen
	if (m_inLoadingScreen)
	{
		m_loadingScreenAnimationTimer += (float)dt;

		switch (m_tipsState)
		{
		case SpectateState::Tips_FadeIn: {
			m_tipsTimer += (float)dt;
			if (m_tipsTimer > m_tipsFadeTime) {
				m_tipsTimer = 0;
				m_tipsState = Tips_Visible;
			}
			break;
		}
		case SpectateState::Tips_Visible: {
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
		case SpectateState::Tips_FadeOut: {
			m_tipsTimer += (float)dt;
			if (m_tipsTimer > m_tipsFadeTime) {
				m_tipsTimer = 0;
				m_tipsState = Tips_Hidden;
			}
			break;
		}
		case SpectateState::Tips_Hidden: {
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

void SpectateState::createNewEntry(int i, std::string stats, bool header)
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

void SpectateState::draw()
{
	if (m_sceneManager.isLoaded())
		m_sceneManager->draw();
}

void SpectateState::drawUI()
{
	Graphics2D::BeginDraw();

	if (m_sceneManager.isLoaded())
	{
		m_sceneManager->drawUI();

		calculateTimeLimit((int)std::ceil(Client::getInstance()->m_gameTimeLimit));
		m_timeLimitText->render();
		m_timeLimitIcon->render();

		if (Controls::controlDown(Controls::SCOREBOARD))
		{
			for (int i = 0; i < m_scoreBoard.size(); i++)
			{
				m_scoreBoard.at(i).background->render();
				m_scoreBoard.at(i).text->render();
			}
		}

		if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
		{
			m_pauseMenu.drawUI();
			m_mouse.render();
		}

		m_fpsText->setText(L"FPS: " + std::to_wstring((int)std::ceil(m_fps)));
		m_fpsText->render();

#if DEV_MODE
		std::wstring wstr = L"offline";
		if (Client::getInstance()->m_gameState != ClientGameState::offline)
		{
			wstr = L"TCP/UDP";
		}
		m_protocolText->setText(wstr);
		m_protocolText->render();
#endif
		m_hotspotNotice->render();
	}

	if (m_inLoadingScreen)
		drawLoadingScreen();

	Graphics2D::EndDraw();
}

void SpectateState::play()
{
	IO::get()->setMouseModeAbsolute();
}

void SpectateState::pause()
{
	//Is never called
}

void SpectateState::restart()
{

}
