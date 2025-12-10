#include "pch.h"
#include "PostMatchScoreState.h"
#include "States.h"
#include "GamePadHandler.h"
#include "Localization.h"
#include "GameplayEvents.h"
#include <algorithm>
#include <unordered_map>
#include <cwctype>

namespace
{
    bool comparePlayers(const ServerToClient::ScoreboardEntry& a, const ServerToClient::ScoreboardEntry& b)
    {
        if (a.bankedScore == b.bankedScore)
            return a.inventoryScore > b.inventoryScore;
        return a.bankedScore > b.bankedScore;
    }

    bool compareTeams(const ServerToClient::ScoreboardTeamEntry& a, const ServerToClient::ScoreboardTeamEntry& b)
    {
        if (a.bankedScore == b.bankedScore)
            return a.inventoryScore > b.inventoryScore;
        return a.bankedScore > b.bankedScore;
    }
}

void PostMatchScoreState::initScoreboard(const ServerToClient::Scoreboard& scoreboard, bool teams)
{
	auto applyAnimationColours = [&](const std::vector<ServerToClient::ScoreboardEntry>& orderedPlayers)
	{
		const std::vector<std::shared_ptr<AnimationObject>>* animatedObjects = m_rootScene->getGameObjects<AnimationObject>();
		if (!animatedObjects)
			return;

		size_t nrOfAnimationToColor = min(orderedPlayers.size(), static_cast<size_t>(animatedObjects->size()));
		std::vector<std::shared_ptr<AnimationObject>> animatedObjectsCopy = *animatedObjects;
		for (size_t i = 0; i < animatedObjectsCopy.size(); i++)
		{
			if (i < nrOfAnimationToColor)
				animatedObjectsCopy[i]->getAnimation().setColor(getTeamColor(orderedPlayers[i].teamIndex).getRGB());
			else
				animatedObjectsCopy[i]->detachFromParent();
		}
	};

	auto renderFFA = [&](const std::vector<ServerToClient::ScoreboardEntry>& players)
	{
		std::vector<ServerToClient::ScoreboardEntry> sortedPlayers = players;
		std::sort(sortedPlayers.begin(), sortedPlayers.end(), comparePlayers);

		int rowCount = static_cast<int>(sortedPlayers.size());
		if (rowCount <= 0)
			rowCount = 1;
		m_scoreboard->setRowCount(rowCount);

		for (const auto& entry : sortedPlayers)
		{
			m_scoreboard->createPlayerEntry(
				entry.playerName,
				getTeamColor(entry.teamIndex).m_color,
				entry.loadout.m_explosionToolType,
				entry.loadout.m_movementToolType,
				entry.loadout.m_meleeToolType,
				entry.kills,
				entry.deaths,
				entry.inventoryScore,
				entry.bankedScore);
		}

		applyAnimationColours(sortedPlayers);
	};

	m_scoreboard->clearPlayerEntries();
	m_scoreboard->setVisibility(true);

	if (m_scoreboardPanel)
	{
		m_group->removeChild(m_scoreboardPanel);
		m_scoreboardPanel.reset();
		m_scoreboardPanelHeader.reset();
		m_scoreboardPanelContent.reset();
	}

	if (!teams)
	{
		renderFFA(scoreboard.playerEntries);
		return;
	}

	struct TeamDisplayEntry
	{
		ServerToClient::ScoreboardTeamEntry summary{};
		std::vector<ServerToClient::ScoreboardEntry> players;
	};

	std::unordered_map<int, TeamDisplayEntry> teamMap;

	for (const auto& teamEntry : scoreboard.teamEntries)
	{
		if (teamEntry.teamIndex < 0)
			continue;
		TeamDisplayEntry entry;
		entry.summary = teamEntry;
		entry.summary.teamIndex = teamEntry.teamIndex;
		teamMap[teamEntry.teamIndex] = entry;
	}

	const bool hasSummaries = !scoreboard.teamEntries.empty();

	for (const auto& playerEntry : scoreboard.playerEntries)
	{
		if (playerEntry.teamIndex < 0)
			continue;

		TeamDisplayEntry& teamEntry = teamMap[playerEntry.teamIndex];
		if (teamEntry.summary.teamIndex < 0)
		{
			teamEntry.summary.teamIndex = playerEntry.teamIndex;
			teamEntry.summary.bankedScore = 0;
			teamEntry.summary.inventoryScore = 0;
			teamEntry.summary.kills = 0;
			teamEntry.summary.deaths = 0;
		}

		teamEntry.players.push_back(playerEntry);

		if (!hasSummaries)
		{
			teamEntry.summary.bankedScore += playerEntry.bankedScore;
			teamEntry.summary.inventoryScore += playerEntry.inventoryScore;
			teamEntry.summary.kills += playerEntry.kills;
			teamEntry.summary.deaths += playerEntry.deaths;
		}
	}

	std::vector<TeamDisplayEntry> teamDisplay;
	teamDisplay.reserve(teamMap.size());
	for (auto& [teamIndex, data] : teamMap)
	{
		if (data.summary.teamIndex < 0 && data.players.empty())
			continue;

		if (data.summary.teamIndex < 0)
			data.summary.teamIndex = teamIndex;

		std::sort(data.players.begin(), data.players.end(), comparePlayers);
		teamDisplay.push_back(std::move(data));
	}

	if (teamDisplay.empty())
	{
		renderFFA(scoreboard.playerEntries);
		return;
	}

	std::sort(teamDisplay.begin(), teamDisplay.end(), [](const TeamDisplayEntry& a, const TeamDisplayEntry& b) {
		return compareTeams(a.summary, b.summary);
		});

	const std::vector<LobbyTeamInfo> lobbyTeams = Network::getInstance()->getLobbyManager().getLobby().getLobbyTeams();

	int totalRows = 0;
	for (const auto& entry : teamDisplay)
		totalRows += 1 + static_cast<int>(entry.players.size());
	if (totalRows <= 0)
		totalRows = 1;

	m_scoreboard->setRowCount(totalRows);

	std::vector<ServerToClient::ScoreboardEntry> orderedPlayers;
	orderedPlayers.reserve(scoreboard.playerEntries.size());

	const std::wstring indent = L"    ";
	int teamRank = 1;
	for (const auto& display : teamDisplay)
	{
		const int teamIndex = display.summary.teamIndex;
		if (teamIndex < 0 || teamIndex >= static_cast<int>(lobbyTeams.size()))
			continue;

		const LobbyTeamInfo& teamInfo = lobbyTeams[teamIndex];
		Color teamColor = TeamVariables::getTeamColor(teamInfo.m_teamColor);

		PlayerLoadoutInfo representativeLoadout{};
		if (!display.players.empty())
			representativeLoadout = display.players.front().loadout;

		std::wstring teamName = teamInfo.m_teamName;
		std::transform(teamName.begin(), teamName.end(), teamName.begin(), [](wchar_t ch) { return static_cast<wchar_t>(std::towupper(ch)); });

		m_scoreboard->createPlayerEntry(
			teamName,
			teamColor.m_color,
			representativeLoadout.m_explosionToolType,
			representativeLoadout.m_movementToolType,
			representativeLoadout.m_meleeToolType,
			display.summary.kills,
			display.summary.deaths,
			display.summary.inventoryScore,
			display.summary.bankedScore,
			true,
			teamRank);
		teamRank++;

		for (const auto& playerEntry : display.players)
		{
			std::wstring playerName = indent + playerEntry.playerName;
			m_scoreboard->createPlayerEntry(
				playerName,
				teamColor.m_color,
				playerEntry.loadout.m_explosionToolType,
				playerEntry.loadout.m_movementToolType,
				playerEntry.loadout.m_meleeToolType,
				playerEntry.kills,
				playerEntry.deaths,
				playerEntry.inventoryScore,
				playerEntry.bankedScore,
				false);
			orderedPlayers.push_back(playerEntry);
		}
	}

	applyAnimationColours(orderedPlayers);
}

void PostMatchScoreState::setupBackgroundPanel(float2 size)
{
	float edgePadding = 5.f;
	float itemStep = 5.f;
	float2 sectionSize(size.x + edgePadding * 2, size.y + edgePadding * 2);
	std::shared_ptr<WindowPanel> panel = std::make_shared<WindowPanel>(UIPosition(float2(), sectionSize), L"");
	m_scoreboardPanel = panel;
	m_group->addChild(panel);
	std::shared_ptr<UIGroup> panelHeader = std::make_shared<UIGroup>();
	panelHeader->setTranslation(-sectionSize.x / 2, -sectionSize.y / 2 - 25.f);
	m_scoreboardPanelHeader = panelHeader;
	panel->addChild(panelHeader);
	{ // Header
		struct HeaderInfo
		{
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
			std::shared_ptr<Text> shape = std::make_shared<Text>(UIPosition(pos, size, HorAlign::Left, VerAlign::Center), m_descriptiveTextFormat, L"");
			shape->setText(headers[i].text);
			panelHeader->addChild(shape);
			headerXOffset += headers[i].width;
		}
	}
}

std::shared_ptr<UIGroup> PostMatchScoreState::createPlayerEntry(const ServerToClient::ScoreboardEntry& scoreEntry) const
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
		std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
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
		std::shared_ptr<Text> shape = std::make_shared<Text>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top), m_descriptiveTextFormat, L"---");
		if (isPlayer)
			shape->setText(texts[i]);
		else
			shape->setVisibility(false);
		group->addChild(shape);
		headerXOffset += elementWidths[i];
	}

	return group;
}

std::shared_ptr<UIGroup> PostMatchScoreState::createTeamHeaderEntry(const ServerToClient::ScoreboardTeamEntry& teamEntry) const
{
	std::shared_ptr<UIGroup> group = std::make_shared<UIGroup>();

	const std::vector<LobbyTeamInfo> teamInfo = Network::getInstance()->getLobbyManager().getLobby().getLobbyTeams();
	std::wstring teamName = teamInfo[teamEntry.teamIndex].m_teamName;
	Color teamColor = TeamVariables::getTeamColor(teamInfo[teamEntry.teamIndex].m_teamColor);

	std::wstring texts[(uint8_t)ScoreboardElements::LENGTH] = {
		teamName,
		std::to_wstring(teamEntry.bankedScore),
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
		std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
		shape->setSolidFillColor(Color(teamColor.getRGB() * 0.5f, 1.f));
		shape->setRoundness(5.f);
		group->addChild(shape);
	}

	{ // line
		float2 pos(0, 50.f);
		float2 size(widgetSize.x, 5.f);
		std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Bottom));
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
		std::shared_ptr<Text> shape = std::make_shared<Text>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top), m_headerTextFormat, L"---");
		shape->setText(texts[i]);
		group->addChild(shape);
		headerXOffset += elementWidths[i];
	}

	return group;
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
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	m_scoreboard = std::make_shared<ScoreboardUI>(static_cast<int>(Network::getInstance()->m_scoreboard.playerEntries.size()));


	std::shared_ptr<TextFormat> mainTitleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 60.0f);
	std::shared_ptr<TextFormat> descriptiveTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 25.0f);
	descriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	descriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> smallDescriptiveTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 20.f);
	smallDescriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	smallDescriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);
	std::shared_ptr<TextFormat> generalTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);
	generalTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	generalTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	std::shared_ptr<TextFormat> sectionHeaderTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);
	sectionHeaderTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	sectionHeaderTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_descriptiveTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 20.0f);
	m_descriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_descriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_headerTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);
	m_headerTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_headerTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_groupMatchmakingWidget = std::make_shared<GroupMatchmakingWidget>();
	m_groupMatchmakingWidget->setSettingsButtonVisibility(false);
	m_groupMatchmakingWidget->setIsRootParent();

	m_title = std::make_shared<Text>(UIPosition(float2(), float2(1000.0f, 60.f), HorAlign::Center, VerAlign::Top), mainTitleTextFormat, Localization::getInstance().getWString(L"ui.post_match.title"));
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
{}

void PostMatchScoreState::destruct()
{}

void PostMatchScoreState::update(float dt)
{
	m_groupMatchmakingWidget->update(dt);
	CommonMenuFoundation::update(dt);
	// Back button
	if (m_groupMatchmakingWidget->backButtonPressed() || Controls::controlReleased(Controls::BACK))
	{
		pop_multi<MenuState>(false);
	}

	// init scoreboard
	const auto& scoreboard = Network::getInstance()->m_scoreboard;
	if (scoreboard.playerEntries.size() > 0 && !m_hasInitScore) {
		m_hasInitScore = true;

		initScoreboard(scoreboard, Network::getInstance()->getLobbyManager().getLobby().getLobbySettings().isTeams());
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

	m_group->render();
	m_groupMatchmakingWidget->render();
	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void PostMatchScoreState::play()
{
	IO::get()->setMouseModeAbsolute();
}

void PostMatchScoreState::pause()
{}

void PostMatchScoreState::restart()
{}
