#include "pch.h"
#include "PostMatchScoreState.h"
#include "States.h"
#include "GamePadHandler.h"
#include "AnimationObject.h"

void PostMatchScoreState::initScoreboard(std::array<ServerToClient::ScoreBoardEntry, MAX_PLAYERS_LOBBY> entries)
{
	// count nr of players
	int nrOfPlayers = 0;
	for (size_t i = 0; i < entries.size(); i++) {
		if (entries[i].id != -1)
			nrOfPlayers++;
		else
			break;
	}

	// sort scoreboard
	qsort(entries.data(), nrOfPlayers, sizeof(ServerToClient::ScoreBoardEntry), [](const void* a, const void* b) {
		const ServerToClient::ScoreBoardEntry* ta = static_cast<const ServerToClient::ScoreBoardEntry*>(a);
	const ServerToClient::ScoreBoardEntry* tb = static_cast<const ServerToClient::ScoreBoardEntry*>(b);
	if (ta->bankedScore == tb->bankedScore)
		return tb->inventoryScore - ta->inventoryScore; // sort on inventory score
	else
		return tb->bankedScore - ta->bankedScore; // sort on bank score
		});

	// set scoreboard entries
	for (size_t i = 0; i < nrOfPlayers; i++) {
		if (entries[i].id != -1)
			m_scoreboardEntries[i]->setData(entries[i]);
		else
			break;
	}

	// set colors on moles
	const std::vector<std::shared_ptr<AnimationObject>>* animatedObjects = m_rootScene->getGameObjects<AnimationObject>();
	if (animatedObjects) {
		int nrOfAnimationToColor = min(nrOfPlayers, animatedObjects->size());
		std::vector<std::shared_ptr<AnimationObject>> animatedObjectsCopy = *animatedObjects;
		for (int i = 0; i < animatedObjectsCopy.size(); i++) {
			if (i < nrOfAnimationToColor)
				animatedObjectsCopy[i]->getAnimation().setColor(entries[i].color);
			else
				animatedObjectsCopy[i]->detachFromParent();
		}
	}
}

PostMatchScoreState::PostMatchScoreState() : StateItem("PostMatchScoreState")
{
	std::shared_ptr<TextFormat> mainTitleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 60.0f);
	std::shared_ptr<TextFormat> descriptiveTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
	descriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	descriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> smallDescriptiveTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.f);
	smallDescriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	smallDescriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> generalTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	generalTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	generalTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	std::shared_ptr<TextFormat> sectionHeaderTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	sectionHeaderTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	sectionHeaderTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	float2 screenSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonTextFormat, L"BACK", 10.0f);
	m_title = std::make_shared<Text>(GridPosition(float2(), float2(1000.0f, 60.f), HorAlign::Center, VerAlign::Bottom), mainTitleTextFormat, L"Scoreboard");
	m_title->setTranslation(screenSize.x / 2, 200);

	m_group = std::make_shared<UIGroup>();
	m_group->setTranslation(screenSize / 2);

	//{
	//	float2 pos(0,0);
	//	float2 size(100, 100);
	//	std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(GridPosition(pos, size));
	//	m_group->addChild(shape);
	//}

	TeamColors cols;
	{ // Panel
		float edgePadding = 5.f;
		float itemStep = 5.f;
		float2 itemSize(660.f + 20.f, 50.f * MAX_PLAYERS_LOBBY + itemStep * (MAX_PLAYERS_LOBBY - 1));
		float2 sectionSize(itemSize.x + edgePadding * 2, itemSize.y + edgePadding * 2);
		std::shared_ptr<WindowPanel> panel = std::make_shared<WindowPanel>(GridPosition(float2(), sectionSize), L"");
		m_group->addChild(panel);
		std::shared_ptr<UIGroup> panelContent = std::make_shared<UIGroup>();
		panelContent->setTranslation(-sectionSize.x / 2 + edgePadding, -sectionSize.y / 2);
		panel->addChild(panelContent);
		{ // Header
			struct HeaderInfo {
				std::wstring text;
				float width;
			};
			std::vector<HeaderInfo> headers = {
				HeaderInfo{L"Name", 250},
				HeaderInfo{L"Score", 90},
				HeaderInfo{L"Inventory", 140},
				HeaderInfo{L"Kills", 90},
				HeaderInfo{L"Deaths", 90}
			};
			float headerXOffset = edgePadding + 10.f;
			for (size_t i = 0; i < headers.size(); i++)
			{
				float2 pos(headerXOffset, 0);
				float2 size(headers[i].width, 50);
				std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), descriptiveTextFormat, L"");
				shape->setTranslation(-sectionSize.x / 2, -sectionSize.y / 2 - 25.f);
				shape->setText(headers[i].text);
				panel->addChild(shape);
				headerXOffset += headers[i].width;
			}
		}
		{
			for (size_t i = 0; i < m_scoreboardEntries.size(); i++)
			{
				std::shared_ptr<PlayerScoreItem> scoreItem = std::make_shared<PlayerScoreItem>();
				scoreItem->setTranslation(0, edgePadding + (50.f + itemStep) * i);
				panelContent->addChild(scoreItem);
				m_scoreboardEntries[i] = scoreItem;
			}
		}
	}

	m_rootScene = std::make_shared<ObjectRoot>();
	m_rootScene->load_rootScene("ffaScore");

	Camera& camera = Graphics::getInstance()->getActiveCamera();
	camera.setPosition(float3(5.666f, 4.736f, 3.755f));
	camera.setRotation(DirectX::SimpleMath::Quaternion(0.048f, -0.505f, 0.028f, 0.861f));
}

void PostMatchScoreState::init()
{
}

void PostMatchScoreState::update(double dt)
{
	CommonMenuFoundation::update(dt);
	// Back button
	if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadPressed(GamePadButton::B))
	{
		Client::getInstance()->m_gameState = ClientGameState::lobby;
		pop_multi<MenuState>(false);
	}

	// init scoreboard
	auto& playerScores = Client::getInstance()->m_scoreBoard;
	if (playerScores.size() > 0 && !m_hasInitScore) {
		m_hasInitScore = true;

		initScoreboard(playerScores);
	}

	m_rootScene->update(dt);
}

void PostMatchScoreState::draw()
{
	m_rootScene->draw();
}

void PostMatchScoreState::drawUI()
{
	Graphics2D::BeginDraw();

	m_title->render();
	m_backButton->render();

	m_group->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void PostMatchScoreState::play()
{
	IO::get()->setMouseModeAbsolute();
	Client::getInstance()->m_networkActive = true;
}

void PostMatchScoreState::pause()
{
}

void PostMatchScoreState::restart()
{
}
