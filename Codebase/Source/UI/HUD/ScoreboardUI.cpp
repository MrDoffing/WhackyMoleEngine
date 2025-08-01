#include "pch.h"
#include "ScoreboardUI.h"
#include "Localization.h"

void playerScoreBlock::draw(const D2D1::Matrix3x2F& transform)
{
}

playerScoreBlock::playerScoreBlock() noexcept
{
	
}

void playerScoreBlock::setLeaderboardPosition(int position)
{
	m_position.text->setText(std::to_wstring(position));
}

void playerScoreBlock::setPlayerName(std::wstring name)
{
	m_player.text->setText(name);
}

void playerScoreBlock::setPlayerColor(UINT32 color)
{
	m_background->setSolidFillColor(color);
}

void playerScoreBlock::setThrowableTool()
{
	//set what picture to load
}

void playerScoreBlock::setMovementTool()
{
	//set what picture to load
}

void playerScoreBlock::setMeleeTool()
{
	//set what picture to load
}

void playerScoreBlock::setPlayerKills(int kills)
{
	m_kills.text->setText(std::to_wstring(kills));
}

void playerScoreBlock::setPlayerDeaths(int deaths)
{
	m_deaths.text->setText(std::to_wstring(deaths));
}

void playerScoreBlock::setBagAmount(int amount)
{
	m_inventory.text->setText(std::to_wstring(amount));
}

void playerScoreBlock::setDepositAmount(int amount)
{
	m_score.text->setText(std::to_wstring(amount));
}

void ScoreboardUI::draw(const D2D1::Matrix3x2F& transform)
{
	m_root->render();
}



ScoreboardUI::ScoreboardUI()
{
	float2 screenSize((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
	m_root = std::make_shared<UIGroup>();
	UINode::addChild(m_root);

	// origio is top left of the whole scoreboard
	float2 origo = float2(0.0f, 0.0f);
	float2 pos = float2(0.0f, 0.0f);
	float2 size = float2(50.0f, 50.0f);

	//Player background
	pos = float2(origo.x + m_backgroundWidth, origo.y);
	size = float2(m_backgroundLength, m_backgroundWidth);
	m_topBackground = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_topBackground->setSolidFillColor(Color(0xD62939, 1.0f));

	pos = float2(origo.x + m_backgroundWidth, origo.y + m_backgroundWidth);
	size = float2(m_backgroundLength, m_paddingWidth);
	m_topPadding = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_topPadding->setSolidFillColor(Color(0xF9C22B, 1.0f));

	pos = float2(origo.x + m_backgroundWidth, origo.y + m_backgroundWidth + m_paddingWidth + (m_nrOfPlayers * m_playerScoreboardBlockWidth) + m_paddingWidth);
	size = float2(m_backgroundLength, m_backgroundWidth);
	m_bottomBackground = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_bottomBackground->setSolidFillColor(Color(0xD62939, 1.0f));

	pos = float2(origo.x + m_backgroundWidth, origo.y + m_backgroundWidth + m_paddingWidth + (m_nrOfPlayers * m_playerScoreboardBlockWidth));
	size = float2(m_backgroundLength, m_paddingWidth);
	m_bottomPadding = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_bottomPadding->setSolidFillColor(Color(0xF9C22B, 1.0f));

	m_leftBackground = std::make_shared<UIShape>();
	m_leftBackground->setSolidFillColor(Color(0xF9C22B, 1.0f));
	m_leftBackground->createShape({
	float2(origo.x,  m_backgroundWidth),	//top left
	float2(origo.x, origo.y + m_backgroundWidth + m_paddingWidth + (m_nrOfPlayers * m_playerScoreboardBlockWidth) + m_paddingWidth),	//bottom left
	float2(m_backgroundWidth, origo.y + m_backgroundWidth + m_paddingWidth + (m_nrOfPlayers * m_playerScoreboardBlockWidth) + m_paddingWidth + m_backgroundWidth),	//bottom right
	float2(m_backgroundWidth, origo.y),	//top right
		});
	/*
	m_leftBackground->createShape({
		float2(origo.x,  -m_horizonalBackgroundSize.x),
		float2(origo.x, m_horizonalBackgroundSize.y),
		float2(-m_horizonalBackgroundSize.x, m_horizonalBackgroundSize.y - m_horizonalBackgroundSize.x),
		float2(-m_horizonalBackgroundSize.x, origo.y),
		});

		*/

	pos = float2(origo.x + m_backgroundWidth, origo.y + m_backgroundWidth);
	size = float2(m_paddingWidth, (m_nrOfPlayers * m_playerScoreboardBlockWidth));
	m_leftPadding = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_leftPadding->setSolidFillColor(Color(0xD62939, 1.0f));

	m_root->addChild(m_topBackground);
	m_root->addChild(m_topPadding);
	m_root->addChild(m_bottomBackground);
	m_root->addChild(m_bottomPadding);
	m_root->addChild(m_leftBackground);
	m_root->addChild(m_leftPadding);


	m_root->setTranslation(screenSize.x * 0.03f, screenSize.y * 0.08f);
}

void ScoreboardUI::createPlayerEntry(std::wstring name, UINT32 color, int kills, int deaths, int bagAmount, int depositAmount)
{
	playerScoreBlock newEntry;
	newEntry.setLeaderboardPosition(m_scoreboard.size() + 1);
	newEntry.setPlayerName(name);
	newEntry.setPlayerColor(color);

	newEntry.setPlayerKills(kills);
	newEntry.setPlayerDeaths(deaths);
	newEntry.setBagAmount(bagAmount);
	newEntry.setDepositAmount(depositAmount);

	m_scoreboard.push_back(newEntry);
}
