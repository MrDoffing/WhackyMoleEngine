#include "pch.h"
#include "PostMatchScoreState.h"
#include "States.h"
#include "GamePadHandler.h"
#include "Localization.h"
#include "GameplayEvents.h"

void PostMatchScoreState::initScoreboard(std::vector<ServerToClient::ScoreBoardEntry> entries, bool teams)
{
	const float edgePadding = 5.f;
	const float itemStep = 5.f;

	m_scoreboardPanelContent = std::make_shared<UIGroup>();
	float2 sectionSize;
	if (teams) {
		std::vector<TeamEntry> teamEntries;
		for (const auto& playerEntry : entries)
		{
			int teamEntryIdx = -1;
			for (size_t iTeam = 0; iTeam < teamEntries.size(); iTeam++)
			{
				if (playerEntry.teamIndex == teamEntries[iTeam].teamIndex)
					teamEntryIdx = (int)iTeam;
			}
			if (teamEntryIdx == -1) {
				teamEntries.push_back(TeamEntry());
				teamEntries.back().teamIndex = playerEntry.teamIndex;
				teamEntryIdx = (int)teamEntries.size() - 1;
			}
			TeamEntry& team = teamEntries[teamEntryIdx];
			team.bankScore += playerEntry.bankedScore;
			team.inventoryScore += playerEntry.inventoryScore;
			team.kills += playerEntry.kills;
			team.deaths += playerEntry.deaths;
			team.entries.push_back(playerEntry);
		}
		// sort teams
		qsort(teamEntries.data(), teamEntries.size(), sizeof(TeamEntry), teamEntryCompareFunction);
		// sort players in teams
		for (size_t i = 0; i < teamEntries.size(); i++)
			qsort(teamEntries[i].entries.data(), teamEntries[i].entries.size(), sizeof(ServerToClient::ScoreBoardEntry), scoreboardEntryCompareFunction);
		// set scoreboard entries
		const float teamStep = 10.f;
		float offset = 0.f;
		m_scoreboardPanelContent->clearChildren();
		for (size_t iTeam = 0; iTeam < teamEntries.size(); iTeam++)
		{
			const TeamEntry& teamEntry = teamEntries[iTeam];
			std::shared_ptr<UIGroup> teamUIEntry = createTeamHeaderEntry(teamEntry);
			teamUIEntry->setTranslation(0, offset);
			m_scoreboardPanelContent->addChild(teamUIEntry);
			offset += (50.f + itemStep);
			for (size_t iPlayer = 0; iPlayer < teamEntry.entries.size(); iPlayer++)
			{
				const ServerToClient::ScoreBoardEntry& playerEntry = teamEntry.entries[iPlayer];
				std::shared_ptr<UIGroup> playerUIEntry = createPlayerEntry(playerEntry);
				playerUIEntry->setTranslation(0, offset);
				m_scoreboardPanelContent->addChild(playerUIEntry);
				offset += (50.f + itemStep);
			}
			offset += teamStep; // extra padding between teams
		}
		// set colors on moles (temp solution)
		qsort(entries.data(), entries.size(), sizeof(ServerToClient::ScoreBoardEntry), scoreboardEntryCompareFunction);
		const std::vector<std::shared_ptr<AnimationObject>>* animatedObjects = m_rootScene->getGameObjects<AnimationObject>();
		if (animatedObjects) {
			size_t nrOfAnimationToColor = min(entries.size(), (int)animatedObjects->size());
			std::vector<std::shared_ptr<AnimationObject>> animatedObjectsCopy = *animatedObjects;
			for (size_t i = 0; i < animatedObjectsCopy.size(); i++) {
				if (i < nrOfAnimationToColor)
					animatedObjectsCopy[i]->getAnimation().setColor(getTeamColor(entries[i].teamIndex).getRGB());
				else
					animatedObjectsCopy[i]->detachFromParent();
			}
		}

		sectionSize = float2(770.f + 20.f, ((int)teamEntries.size() + entries.size()) * (50.f + itemStep) - itemStep + ((int)teamEntries.size() - 1) * teamStep);
		setupBackgroundPanel(sectionSize);
		m_scoreboardPanelContent->setTranslation(-sectionSize.x / 2, -sectionSize.y / 2);
		m_scoreboardPanel->addChild(m_scoreboardPanelContent);
	}
	else {
		// sort scoreboard
		qsort(entries.data(), entries.size(), sizeof(ServerToClient::ScoreBoardEntry), scoreboardEntryCompareFunction);

		// set scoreboard entries
		for (size_t i = 0; i < entries.size(); i++)
		{
			m_scoreboard->createPlayerEntry(
				entries[i].playerName, 
				getTeamColor(entries[i].teamIndex).m_color,
				entries[i].loadout.m_explosionToolType, 
				entries[i].loadout.m_movementToolType, 
				entries[i].loadout.m_meleeToolType, 
				entries[i].kills, entries[i].deaths, 
				entries[i].inventoryScore, 
				entries[i].bankedScore
			);
		}

		// set colors on moles
		const std::vector<std::shared_ptr<AnimationObject>>* animatedObjects = m_rootScene->getGameObjects<AnimationObject>();
		if (animatedObjects) {
			int nrOfAnimationToColor = (int)min(entries.size(), animatedObjects->size());
			std::vector<std::shared_ptr<AnimationObject>> animatedObjectsCopy = *animatedObjects;
			for (int i = 0; i < animatedObjectsCopy.size(); i++) {
				if (i < nrOfAnimationToColor)
					animatedObjectsCopy[i]->getAnimation().setColor(getTeamColor(entries[i].teamIndex).getRGB());
				else
					animatedObjectsCopy[i]->detachFromParent();
			}
		}
	}
}

void PostMatchScoreState::setupBackgroundPanel(float2 size)
{
	float edgePadding = 5.f;
	float itemStep = 5.f;
	float2 sectionSize(size.x + edgePadding * 2, size.y + edgePadding * 2);
	std::shared_ptr<WindowPanel> panel = std::make_shared<WindowPanel>(GridPosition(float2(), sectionSize), L"");
	m_scoreboardPanel = panel;
	m_group->addChild(panel);
	std::shared_ptr<UIGroup> panelHeader = std::make_shared<UIGroup>();
	panelHeader->setTranslation(-sectionSize.x / 2, -sectionSize.y / 2 - 25.f);
	m_scoreboardPanelHeader = panelHeader;
	panel->addChild(panelHeader);
	{ // Header
		struct HeaderInfo {
			std::wstring text;
			float width;
		};
		std::vector<HeaderInfo> headers = {
			HeaderInfo{Localization::getInstance().getWString(L"ui.common.name"), 250},
			HeaderInfo{Localization::getInstance().getWString(L"ui.post_match.scoreboard.score"), 90},
			HeaderInfo{Localization::getInstance().getWString(L"ui.post_match.scoreboard.inventory"), 140},
			HeaderInfo{Localization::getInstance().getWString(L"ui.post_match.scoreboard.eliminations"), 150},
			HeaderInfo{Localization::getInstance().getWString(L"ui.post_match.scoreboard.defeats"), 140}
		};
		float headerXOffset = edgePadding + 10.f;
		for (size_t i = 0; i < headers.size(); i++)
		{
			float2 pos(headerXOffset, 0);
			float2 size(headers[i].width, 50);
			std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), m_descriptiveTextFormat, L"");
			shape->setText(headers[i].text);
			panelHeader->addChild(shape);
			headerXOffset += headers[i].width;
		}
	}
}

std::shared_ptr<UIGroup> PostMatchScoreState::createPlayerEntry(const ServerToClient::ScoreBoardEntry& scoreEntry) const
{
	std::shared_ptr<UIGroup> group = std::make_shared<UIGroup>();
	bool isPlayer = (scoreEntry.id != CLIENT_ID_NULL);

	std::wstring texts[(uint8_t)ScoreboardElements::LENGTH] = {
		std::wstring(scoreEntry.playerName.begin(), scoreEntry.playerName.end()),
		std::to_wstring(scoreEntry.bankedScore),
		std::to_wstring(scoreEntry.inventoryScore),
		std::to_wstring(scoreEntry.kills),
		std::to_wstring(scoreEntry.deaths),
	};

	float edgePadding = 10.f;

	float2 widgetSize(770 + edgePadding * 2, 50);

	{ // background (color)
		float2 pos(0, 0);
		float2 size = widgetSize;
		std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top));
		shape->setSolidFillColor(Color(0xffffff, 0.15f));
		if (isPlayer)
			shape->setSolidFillColor(Color(getTeamColor(scoreEntry.teamIndex).m_color, 0.5f));
		shape->setRoundness(5.f);
		group->addChild(shape);
	}

	float elementWidths[(uint8_t)ScoreboardElements::LENGTH] = {
		250,	// name
		90,		// score
		140,	// inventory
		150,	// kills
		140		// deaths
	};
	float headerXOffset = edgePadding;
	for (size_t i = 0; i < (uint8_t)ScoreboardElements::LENGTH; i++)
	{
		float2 pos(headerXOffset, 0);
		float2 size(elementWidths[i], widgetSize.y);
		std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), m_descriptiveTextFormat, L"---");
		if (isPlayer)
			shape->setText(texts[i]);
		else
			shape->setVisibility(false);
		group->addChild(shape);
		headerXOffset += elementWidths[i];
	}

	return group;
}

std::shared_ptr<UIGroup> PostMatchScoreState::createTeamHeaderEntry(const TeamEntry& teamEntry) const
{
	std::shared_ptr<UIGroup> group = std::make_shared<UIGroup>();

	const std::vector<LobbyTeamInfo> teamInfo = Network::getInstance()->getLobbyManager().getLobby().getLobbyTeams();
	std::wstring teamName = teamInfo[teamEntry.teamIndex].m_teamName;
	Color teamColor = TeamVariables::getTeamColor(teamInfo[teamEntry.teamIndex].m_teamColor);

	std::wstring texts[(uint8_t)ScoreboardElements::LENGTH] = {
		teamName,
		std::to_wstring(teamEntry.bankScore),
		std::to_wstring(teamEntry.inventoryScore),
		std::to_wstring(teamEntry.kills),
		std::to_wstring(teamEntry.deaths),
	};

	float horizontalEdgePadding = 10.f;

	const float itemStep = 5.f;

	float2 widgetSize(770 + horizontalEdgePadding * 2, 50);

	{ // background (color)
		float2 pos(0, 0);
		//float2 size(widgetSize.x, (1+(int)teamEntry.entries.size()) * (50.f + itemStep));
		float2 size(widgetSize.x, 50.f);
		std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top));
		shape->setSolidFillColor(Color(teamColor.getRGB() * 0.5f, 1.f));
		shape->setRoundness(5.f);
		group->addChild(shape);
	}

	{ // line
		float2 pos(0, 50.f);
		float2 size(widgetSize.x, 5.f);
		std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Left, VerAlign::Bottom));
		shape->setSolidFillColor(Color(Lerp<float3>(teamColor.getRGB(), float3(1.f), 0.75f), 1.0f));
		shape->setRoundness(2.5f);
		group->addChild(shape);
	}

	float elementWidths[(uint8_t)ScoreboardElements::LENGTH] = {
		250,	// name
		90,		// score
		140,	// inventory
		150,	// kills
		140		// deaths
	};
	float headerXOffset = horizontalEdgePadding;
	for (size_t i = 0; i < (uint8_t)ScoreboardElements::LENGTH; i++)
	{
		float2 pos(headerXOffset, 0);
		float2 size(elementWidths[i], widgetSize.y);
		std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), m_headerTextFormat, L"---");
		shape->setText(texts[i]);
		group->addChild(shape);
		headerXOffset += elementWidths[i];
	}

	return group;
}

int PostMatchScoreState::scoreboardEntryCompareFunction(const void* a, const void* b)
{
	const ServerToClient::ScoreBoardEntry* ta = static_cast<const ServerToClient::ScoreBoardEntry*>(a);
	const ServerToClient::ScoreBoardEntry* tb = static_cast<const ServerToClient::ScoreBoardEntry*>(b);
	if (ta->bankedScore == tb->bankedScore)
		return tb->inventoryScore - ta->inventoryScore; // sort on inventory score
	else
		return tb->bankedScore - ta->bankedScore; // sort on bank score
}

int PostMatchScoreState::teamEntryCompareFunction(const void* a, const void* b)
{
	const TeamEntry* ta = static_cast<const TeamEntry*>(a);
	const TeamEntry* tb = static_cast<const TeamEntry*>(b);
	if (ta->bankScore == tb->bankScore)
		return tb->inventoryScore - ta->inventoryScore; // sort on inventory score
	else
		return tb->bankScore - ta->bankScore; // sort on bank score
}

Color PostMatchScoreState::getTeamColor(int teamIndex) const
{
	const std::vector<LobbyTeamInfo> teamInfo = Network::getInstance()->getLobbyManager().getLobby().getLobbyTeams();
	return TeamVariables::getTeamColor(teamInfo[teamIndex].m_teamColor);
}

void PostMatchScoreState::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (ForceLeaveScoreboardStateEvent::getEventID() == id)
	{
		StateItem::pop_one(false);
	}
}

PostMatchScoreState::PostMatchScoreState() : StateItem("PostMatchScoreState")
{
	EventListener::attach<ForceLeaveScoreboardStateEvent>();

	m_scoreboard = std::make_shared<ScoreboardUI>(Network::getInstance()->m_scoreBoard.size());


	std::shared_ptr<TextFormat> mainTitleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 60.0f);
	std::shared_ptr<TextFormat> descriptiveTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 25.0f);
	descriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	descriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> smallDescriptiveTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 20.f);
	smallDescriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	smallDescriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	std::shared_ptr<TextFormat> generalTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	generalTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	generalTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	std::shared_ptr<TextFormat> sectionHeaderTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	sectionHeaderTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	sectionHeaderTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_descriptiveTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 20.0f);
	m_descriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_descriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_headerTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	m_headerTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_headerTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	float2 screenSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonTextFormat, Localization::getInstance().getWString(L"ui.common.back"), 10.0f);
	m_title = std::make_shared<Text>(GridPosition(float2(), float2(1000.0f, 60.f), HorAlign::Center, VerAlign::Top), mainTitleTextFormat, Localization::getInstance().getWString(L"ui.post_match.title"));
	m_title->setTranslation(screenSize.x / 4, 50.f);

	m_group = std::make_shared<UIGroup>();
	m_group->setTranslation(screenSize.x / 4, screenSize.y / 2);

	m_rootScene = std::make_shared<ObjectRoot>();
	m_rootScene->load_rootScene("ffaScore");

	m_eye_L.load("Mole_Eyes_Happy_L.fbx");
	m_eye_R.load("Mole_Eyes_Happy_R.fbx");
	m_hat.load("Mole_Hat_Mining.fbx");
	m_pickaxe.load("Pickaxe.fbx");

	const std::vector<std::shared_ptr<AnimationObject>>& objects = *m_rootScene->getGameObjects<AnimationObject>();
	for (int i = 0; i < objects.size(); i++)
		if (objects[0]->getNodeName() == "mole")
			m_character = objects[0];

}

void PostMatchScoreState::init()
{
}

void PostMatchScoreState::destruct()
{
}

void PostMatchScoreState::update(float dt)
{
	CommonMenuFoundation::update(dt);
	// Back button
	if (Controls::controlDown(Controls::BACK))
		m_backButton->setGamepadDown(true);
	if (m_backButton->checkMouseClick() || Controls::controlReleased(Controls::BACK))
	{
		m_backButton->setGamepadDown(false);
		pop_multi<MenuState>(false);
	}

	// init scoreboard
	auto& playerScores = Network::getInstance()->m_scoreBoard;
	if (playerScores.size() > 0 && !m_hasInitScore) {
		m_hasInitScore = true;

		initScoreboard(playerScores, Network::getInstance()->getLobbyManager().getLobby().getLobbySettings().isTeams());
	}

	m_rootScene->update(dt);

	{ // animate camera
		m_cameraAnimTimer += dt;
		Camera& camera = Graphics::getInstance()->getActiveCamera();
		const float3 camOriginPos = float3(4.826f, 4.308f, 5.557f);
		const DirectX::SimpleMath::Quaternion camOriginRot = DirectX::SimpleMath::Quaternion(0.060f, 0.530f, -0.038f, 0.845f);
		Transformation trans;
		trans.setPosition(camOriginPos);
		trans.setRotation(camOriginRot);
		float3 camLookAt = trans.getPosition() + trans.getForward() * 1.5f;
		const float panningIntensity = 0.1f;
		const float panningSpeed = 0.05f;
		float2 panning = float2(
			panningIntensity * cos(panningSpeed * m_cameraAnimTimer * 7.f),
			panningIntensity * sin(panningSpeed * m_cameraAnimTimer * 5.0f)
		);
		trans.move(trans.getRight() * panning.x + trans.getUp() * panning.y);
		trans.lookAt(camLookAt);
		camera.setPosition(trans.getPosition());
		camera.setRotation(trans.getRotation());
	}
}

void PostMatchScoreState::draw()
{
	m_rootScene->draw();

	if (m_character.get() != nullptr)
	{
		float4x4 matrix = m_character->getHierarchyMatrix();
		m_hat.draw(m_character->getAnimation().getBoneMatrix(13) * matrix);
		m_eye_L.draw(m_character->getAnimation().getBoneMatrix(21) * matrix);
		m_eye_R.draw(m_character->getAnimation().getBoneMatrix(24) * matrix);

		float4x4 drawMatrix = float4x4::CreateScale(1.0f) * float4x4::CreateRotationX(DirectX::XM_PI / 2) * float4x4::CreateTranslation(float3(0.02f, 0.f, 0.02f));
		m_pickaxe.draw(drawMatrix * m_character->getAnimation().getBoneMatrix(49) * matrix);
	}

}

void PostMatchScoreState::drawUI()
{
	Graphics2D::BeginDraw();

	m_scoreboard->render();

	//m_title->render();
	m_backButton->render();

	m_group->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void PostMatchScoreState::play()
{
	IO::get()->setMouseModeAbsolute();
}

void PostMatchScoreState::pause()
{
}

void PostMatchScoreState::restart()
{
}
