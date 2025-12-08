#include "pch.h"
#include "ScoreboardUI.h"
#include "Network.h"
#include "Localization.h"
#include <cmath>

playerScoreBlock::playerScoreBlock() noexcept
{
	m_root = std::make_shared<UIGroup>();
	UINode::addChild(m_root);

	float2 origo = float2(0.0f, 0.0f);
	float2 pos = float2(0.0f, 0.0f);
	float2 size = float2(50.0f, 50.0f);

	//Create text formats
	m_generalBlockTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), m_generalBlockTextFontSize);
	m_generalBlockTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	m_generalBlockTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_bigBlockTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), m_bigBlockTextFontSize);
	m_bigBlockTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	m_bigBlockTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_nameTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), m_bigBlockTextFontSize);
	m_nameTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_nameTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	//General Background
	pos = float2(origo.x, origo.y);
	size = float2(getTotalWidth(), m_backgroundHight);
	m_background = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_background->setSolidFillColor(m_playerColor);
	m_root->addChild(m_background);


	//Scoreboard position
	pos = getBlockPosition(scoreCategory::POSITION);
	size = float2(getBlockWidth(scoreCategory::POSITION), getBlockWidth(scoreCategory::POSITION));
	m_position.background = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_position.background->setSolidFillColor(m_blockBackgroundColor);
	m_position.background->setRoundness(m_miniRoundness);

	m_position.text = std::make_shared<Text>(
		UIPosition(pos, size, HorAlign::Left, VerAlign::Top),
		m_bigBlockTextFormat,
		L"X");
	m_position.text->setColor(m_HightlightTextColor);
	m_background->addChild(m_position.background);
	m_position.background->addChild(m_position.text);


	//Player name
	pos = getBlockPosition(scoreCategory::NAME);
	size = float2(getBlockWidth(scoreCategory::NAME), m_generalBlockHeight);
	m_player.background = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_player.background->setSolidFillColor(m_blockBackgroundColor);
	m_player.background->setRoundness(m_roundness);

	m_player.text = std::make_shared<Text>(
		UIPosition(float2(pos.x + (m_generalBlockHeight * 0.2f), pos.y), size, HorAlign::Left, VerAlign::Top),
		m_nameTextFormat,
		L"PLAYER NAME");
	m_player.text->setColor(m_playerColor);
	m_background->addChild(m_player.background);
	m_player.background->addChild(m_player.text);


	//Throwable tool
	pos = getBlockPosition(scoreCategory::THROWABLE_TOOL);
	size = float2(getBlockWidth(scoreCategory::THROWABLE_TOOL), getBlockWidth(scoreCategory::THROWABLE_TOOL));
	m_throwable.background = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_throwable.background->setSolidFillColor(m_blockBackgroundColor);
	m_throwable.background->setRoundness(m_miniRoundness);

	m_throwable.text = std::make_shared<Text>(
		UIPosition(pos, size, HorAlign::Left, VerAlign::Top),
		m_generalBlockTextFormat,
		L"");
	m_throwable.text->setColor(m_generalTextColor);
	m_background->addChild(m_throwable.background);
	m_throwable.background->addChild(m_throwable.text);

	pos = float2(getBlockPosition(scoreCategory::THROWABLE_TOOL).x + (getBlockWidth(scoreCategory::THROWABLE_TOOL) * 0.5f), getBlockPosition(scoreCategory::THROWABLE_TOOL).y + (getBlockWidth(scoreCategory::THROWABLE_TOOL) * 0.5f));
	size = float2(getBlockWidth(scoreCategory::THROWABLE_TOOL) - m_iconOffset, getBlockWidth(scoreCategory::THROWABLE_TOOL) - m_iconOffset);
	m_throwableIcon = std::make_shared<SVGLoader>(UIPosition(pos, size, HorAlign::Center, VerAlign::Center), L"Scoreboard_Crown.svg");
	m_throwable.background->addChild(m_throwableIcon);


	//Movement tool
	pos = getBlockPosition(scoreCategory::MOVEMENT_TOOL);
	size = float2(getBlockWidth(scoreCategory::MOVEMENT_TOOL), getBlockWidth(scoreCategory::MOVEMENT_TOOL));
	m_movement.background = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_movement.background->setSolidFillColor(m_blockBackgroundColor);
	m_movement.background->setRoundness(m_miniRoundness);

	m_movement.text = std::make_shared<Text>(
		UIPosition(pos, size, HorAlign::Left, VerAlign::Top),
		m_generalBlockTextFormat,
		L"");
	m_movement.text->setColor(m_generalTextColor);
	m_background->addChild(m_movement.background);
	m_movement.background->addChild(m_movement.text);

	pos = float2(getBlockPosition(scoreCategory::MOVEMENT_TOOL).x + (getBlockWidth(scoreCategory::MOVEMENT_TOOL) * 0.5f), getBlockPosition(scoreCategory::MOVEMENT_TOOL).y + (getBlockWidth(scoreCategory::MOVEMENT_TOOL) * 0.5f));
	size = float2(getBlockWidth(scoreCategory::MOVEMENT_TOOL) - m_iconOffset, getBlockWidth(scoreCategory::MOVEMENT_TOOL) - m_iconOffset);
	m_movementIcon = std::make_shared<SVGLoader>(UIPosition(pos, size, HorAlign::Center, VerAlign::Center), L"Scoreboard_Crown.svg");
	m_movement.background->addChild(m_movementIcon);


	//Meele tool
	pos = getBlockPosition(scoreCategory::MELEE_TOOL);
	size = float2(getBlockWidth(scoreCategory::MELEE_TOOL), getBlockWidth(scoreCategory::MELEE_TOOL));
	m_melee.background = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_melee.background->setSolidFillColor(m_blockBackgroundColor);
	m_melee.background->setRoundness(m_miniRoundness);

	m_melee.text = std::make_shared<Text>(
		UIPosition(pos, size, HorAlign::Left, VerAlign::Top),
		m_generalBlockTextFormat,
		L"");
	m_melee.text->setColor(m_generalTextColor);
	m_background->addChild(m_melee.background);
	m_melee.background->addChild(m_melee.text);

	pos = float2(getBlockPosition(scoreCategory::MELEE_TOOL).x + (getBlockWidth(scoreCategory::MELEE_TOOL) * 0.5f), getBlockPosition(scoreCategory::MELEE_TOOL).y + (getBlockWidth(scoreCategory::MELEE_TOOL) * 0.5f));
	size = float2(getBlockWidth(scoreCategory::MELEE_TOOL) - m_iconOffset, getBlockWidth(scoreCategory::MELEE_TOOL) - m_iconOffset);
	m_meleeIcon = std::make_shared<SVGLoader>(UIPosition(pos, size, HorAlign::Center, VerAlign::Center), L"Scoreboard_Crown.svg");
	m_melee.background->addChild(m_meleeIcon);


	//Kills
	pos = getBlockPosition(scoreCategory::KILLS);
	size = float2(getBlockWidth(scoreCategory::KILLS), m_generalBlockHeight);
	m_kills.background = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_kills.background->setSolidFillColor(m_blockBackgroundColor);
	m_kills.background->setRoundness(m_roundness);

	m_kills.text = std::make_shared<Text>(
		UIPosition(pos, size, HorAlign::Left, VerAlign::Top),
		m_generalBlockTextFormat,
		L"X");
	m_kills.text->setColor(m_generalTextColor);
	m_background->addChild(m_kills.background);
	m_kills.background->addChild(m_kills.text);

	//Deaths
	pos = getBlockPosition(scoreCategory::DEATHS);
	size = float2(getBlockWidth(scoreCategory::DEATHS), m_generalBlockHeight);
	m_deaths.background = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_deaths.background->setSolidFillColor(m_blockBackgroundColor);
	m_deaths.background->setRoundness(m_roundness);

	m_deaths.text = std::make_shared<Text>(
		UIPosition(pos, size, HorAlign::Left, VerAlign::Top),
		m_generalBlockTextFormat,
		L"X");
	m_deaths.text->setColor(m_generalTextColor);
	m_background->addChild(m_deaths.background);
	m_deaths.background->addChild(m_deaths.text);


	//Inventory
	pos = getBlockPosition(scoreCategory::INVENTORY);
	size = float2(getBlockWidth(scoreCategory::INVENTORY), m_generalBlockHeight);
	m_inventory.background = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_inventory.background->setSolidFillColor(m_blockBackgroundColor);
	m_inventory.background->setRoundness(m_roundness);

	m_inventory.text = std::make_shared<Text>(
		UIPosition(pos, size, HorAlign::Left, VerAlign::Top),
		m_generalBlockTextFormat,
		L"XXX");
	m_inventory.text->setColor(m_generalTextColor);
	m_background->addChild(m_inventory.background);
	m_inventory.background->addChild(m_inventory.text);

	//Score
	pos = getBlockPosition(scoreCategory::SCORE);
	size = float2(getBlockWidth(scoreCategory::SCORE), m_generalBlockHeight);
	m_score.background = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_score.background->setSolidFillColor(m_blockBackgroundColor);
	m_score.background->setRoundness(m_roundness);

	m_score.text = std::make_shared<Text>(
		UIPosition(pos, size, HorAlign::Left, VerAlign::Top),
		m_generalBlockTextFormat,
		L"XXX");
	m_score.text->setColor(m_generalTextColor);
	m_background->addChild(m_score.background);
	m_score.background->addChild(m_score.text);
}

float2 playerScoreBlock::getBlockPosition(scoreCategory category)
{
	//We presume position is top left of the object
	float2 position = float2(0.0f, 0.0f);
	if (category == scoreCategory::POSITION) {
		position = float2(
			m_blockPadding, 
			(m_backgroundHight - m_positionBlockWidth) * 0.5f
		);
	}
	else if (category == scoreCategory::NAME) {
		position = float2(
			m_blockPadding + 
			m_positionBlockWidth + m_blockPadding,
			(m_backgroundHight - m_generalBlockHeight) * 0.5f
		);
	}
	else if (category == scoreCategory::THROWABLE_TOOL) {
		position = float2(
			m_blockPadding + 
			m_positionBlockWidth + m_blockPadding + 
			m_playerNameBlockWidth + m_blockPadding,
			(m_backgroundHight - m_toolBlockWidth) * 0.5f
		);
	}
	else if (category == scoreCategory::MOVEMENT_TOOL) {
		position = float2(
			m_blockPadding +
			m_positionBlockWidth + m_blockPadding +
			m_playerNameBlockWidth + m_blockPadding +
			m_toolBlockWidth + m_blockPadding,
			(m_backgroundHight - m_toolBlockWidth) * 0.5f
		);
	}
	else if (category == scoreCategory::MELEE_TOOL) {
		position = float2(
			m_blockPadding +
			m_positionBlockWidth + m_blockPadding +
			m_playerNameBlockWidth + m_blockPadding +
			m_toolBlockWidth + m_blockPadding +
			m_toolBlockWidth + m_blockPadding,
			(m_backgroundHight - m_toolBlockWidth) * 0.5f
		);
	}
	else if (category == scoreCategory::KILLS) {
		position = float2(
			m_blockPadding + 
			m_positionBlockWidth + m_blockPadding + 
			m_playerNameBlockWidth + m_blockPadding +
			m_toolBlockWidth + m_blockPadding +
			m_toolBlockWidth + m_blockPadding +
			m_toolBlockWidth + m_blockPadding,
			(m_backgroundHight - m_generalBlockHeight) * 0.5f
		);
	}
	else if (category == scoreCategory::DEATHS) {
		position = float2(
			m_blockPadding + 
			m_positionBlockWidth + m_blockPadding + 
			m_playerNameBlockWidth + m_blockPadding +
			m_toolBlockWidth + m_blockPadding +
			m_toolBlockWidth + m_blockPadding +
			m_toolBlockWidth + m_blockPadding +
			m_killsBlockWidth + m_blockPadding,
			(m_backgroundHight - m_generalBlockHeight) * 0.5f
		);
	}
	else if (category == scoreCategory::INVENTORY) {
		position = float2(
			m_blockPadding +
			m_positionBlockWidth + m_blockPadding +
			m_playerNameBlockWidth + m_blockPadding +
			m_toolBlockWidth + m_blockPadding +
			m_toolBlockWidth + m_blockPadding +
			m_toolBlockWidth + m_blockPadding +
			m_killsBlockWidth + m_blockPadding +
			m_deathsBlockWidth + m_blockPadding,
			(m_backgroundHight - m_generalBlockHeight) * 0.5f
		);
	}
	else if (category == scoreCategory::SCORE) {
		position = float2(
			m_blockPadding +
			m_positionBlockWidth + m_blockPadding +
			m_playerNameBlockWidth + m_blockPadding +
			m_toolBlockWidth + m_blockPadding +
			m_toolBlockWidth + m_blockPadding +
			m_toolBlockWidth + m_blockPadding +
			m_killsBlockWidth + m_blockPadding +
			m_deathsBlockWidth + m_blockPadding +
			m_InventoryBlockWidth + m_blockPadding,
			(m_backgroundHight - m_generalBlockHeight) * 0.5f
		);
	}
	return position;
}

float playerScoreBlock::getBlockWidth(scoreCategory category)
{
	float length = 0.0f;
	if (category == scoreCategory::POSITION) {
		length = m_positionBlockWidth;
	}
	else if (category == scoreCategory::NAME) {
		length = m_playerNameBlockWidth;
	}
	else if (category == scoreCategory::THROWABLE_TOOL) {
		length = m_toolBlockWidth;
	}
	else if (category == scoreCategory::MOVEMENT_TOOL) {
		length = m_toolBlockWidth;
	}
	else if (category == scoreCategory::MELEE_TOOL) {
		length = m_toolBlockWidth;
	}
	else if (category == scoreCategory::KILLS) {
		length = m_killsBlockWidth;
	}
	else if (category == scoreCategory::DEATHS) {
		length = m_deathsBlockWidth;
	}
	else if (category == scoreCategory::INVENTORY) {
		length = m_InventoryBlockWidth;
	}
	else if (category == scoreCategory::SCORE) {
		length = m_scoreBlockWidth;
	}
	return length;
}

float playerScoreBlock::getTotalWidth()
{
	float width = m_blockPadding + m_positionBlockWidth +
		m_blockPadding + m_playerNameBlockWidth +
		m_blockPadding + m_toolBlockWidth +
		m_blockPadding + m_toolBlockWidth +
		m_blockPadding + m_toolBlockWidth +
		m_blockPadding + m_killsBlockWidth +
		m_blockPadding + m_deathsBlockWidth +
		m_blockPadding + m_InventoryBlockWidth +
		m_blockPadding + m_scoreBlockWidth +
		m_blockPadding;

	return width;
}

float playerScoreBlock::getTotalHight()
{
	return m_backgroundHight;
}

void playerScoreBlock::setLeaderboardPosition(int position)
{
	m_position.background->setVisibility(true);
	m_position.text->setVisibility(true);
	if (position == 1)
	{
		//change color to gold
		m_position.text->getFillBrush().createLinearGradient(
			float2(m_position.background->getUIPosition().getRect().bottom, m_position.background->getUIPosition().getRect().left),
			float2(m_position.background->getUIPosition().getRect().top, m_position.background->getUIPosition().getRect().right),
			{
			D2D1::GradientStop(0.3f, D2D1::ColorF(0xF9C22B, 1.0f)),
			D2D1::GradientStop(0.6f, D2D1::ColorF(0xF4851C, 1.0f)),
			});
	}
	else if (position == 2)
	{
		//change color to silver
		m_position.text->getFillBrush().createLinearGradient(
			float2(m_position.background->getUIPosition().getRect().bottom, m_position.background->getUIPosition().getRect().left),
			float2(m_position.background->getUIPosition().getRect().top, m_position.background->getUIPosition().getRect().right),
			{
			D2D1::GradientStop(0.3f, D2D1::ColorF(0x9BABB2, 1.0f)),
			D2D1::GradientStop(0.6f, D2D1::ColorF(0x7E718A, 1.0f)),
			});
	}
	else if (position == 3)
	{
		//change color to bronze
		m_position.text->getFillBrush().createLinearGradient(
			float2(m_position.background->getUIPosition().getRect().bottom, m_position.background->getUIPosition().getRect().left),
			float2(m_position.background->getUIPosition().getRect().top, m_position.background->getUIPosition().getRect().right),
			{
			D2D1::GradientStop(0.3f, D2D1::ColorF(0xE6904E, 1.0f)),
			D2D1::GradientStop(0.6f, D2D1::ColorF(0xCD683D, 1.0f)),
			});
	}
	m_position.text->setText(std::to_wstring(position));
}

void playerScoreBlock::setLeaderboardPositionVisible(bool visible)
{
	m_position.background->setVisibility(visible);
	m_position.text->setVisibility(visible);
	if (!visible)
		m_position.text->setText(L"");
}

void playerScoreBlock::setPlayerName(std::wstring name)
{
	m_player.text->setText(name);
}

void playerScoreBlock::setPlayerColor(UINT32 color)
{
	m_background->setSolidFillColor(color);
	m_player.text->setColor(color);
}

void playerScoreBlock::setThrowableTool(ExplosionToolType tool)
{
	float2 pos = float2(
		getBlockPosition(scoreCategory::THROWABLE_TOOL).x + (getBlockWidth(scoreCategory::THROWABLE_TOOL) * 0.5f), 
		getBlockPosition(scoreCategory::THROWABLE_TOOL).y + (getBlockWidth(scoreCategory::THROWABLE_TOOL) * 0.5f)
	);
	float2 size = float2(0.0f, 0.0f);
	switch (tool)
	{
	case ExplosionToolType::Dynamite:
		size = float2(getBlockWidth(scoreCategory::THROWABLE_TOOL) - m_miniIconOffset, getBlockWidth(scoreCategory::THROWABLE_TOOL) - m_miniIconOffset);
		m_throwableIcon->setUIPosition(UIPosition(pos, size, HorAlign::Center, VerAlign::Center));
		m_throwableIcon->load(L"loadout_Explosion_Dynamite_Small.svg");
		break;
	case ExplosionToolType::RocketLauncher:
		size = float2(getBlockWidth(scoreCategory::THROWABLE_TOOL) - m_iconOffset, getBlockWidth(scoreCategory::THROWABLE_TOOL) - m_iconOffset);
		m_throwableIcon->setUIPosition(UIPosition(pos, size, HorAlign::Center, VerAlign::Center));
		m_throwableIcon->load(L"loadout_Explosion_RocketLauncher_Small.svg");
		break;
	case ExplosionToolType::DetonableSticky:
		size = float2(getBlockWidth(scoreCategory::THROWABLE_TOOL) - m_miniIconOffset, getBlockWidth(scoreCategory::THROWABLE_TOOL) - m_miniIconOffset);
		m_throwableIcon->setUIPosition(UIPosition(pos, size, HorAlign::Center, VerAlign::Center));
		m_throwableIcon->load(L"loadout_Explosion_DetonableSticky_Small.svg");
		break;
	case ExplosionToolType::MagneticBomb:
		size = float2(getBlockWidth(scoreCategory::THROWABLE_TOOL) - m_miniIconOffset, getBlockWidth(scoreCategory::THROWABLE_TOOL) - m_miniIconOffset);
		m_throwableIcon->setUIPosition(UIPosition(pos, size, HorAlign::Center, VerAlign::Center));
		m_throwableIcon->load(L"loadout_Explosion_MagneticBomb_Small.svg");
		break;
	}
}

void playerScoreBlock::setMovementTool(MovementToolType tool)
{
	float2 pos = float2(
		getBlockPosition(scoreCategory::MOVEMENT_TOOL).x + (getBlockWidth(scoreCategory::MOVEMENT_TOOL) * 0.5f),
		getBlockPosition(scoreCategory::MOVEMENT_TOOL).y + (getBlockWidth(scoreCategory::MOVEMENT_TOOL) * 0.5f)
	);
	float2 size = float2(0.0f, 0.0f);
	switch (tool)
	{
	case MovementToolType::Grapple:
		size = float2(getBlockWidth(scoreCategory::MOVEMENT_TOOL) - m_iconOffset, getBlockWidth(scoreCategory::MOVEMENT_TOOL) - m_iconOffset);
		m_movementIcon->setUIPosition(UIPosition(pos, size, HorAlign::Center, VerAlign::Center));
		m_movementIcon->load(L"loadout_Movement_Grapple_Small.svg");
		break;
	case MovementToolType::Jetpack:
		size = float2(getBlockWidth(scoreCategory::MOVEMENT_TOOL) - m_miniIconOffset, getBlockWidth(scoreCategory::MOVEMENT_TOOL) - m_miniIconOffset);
		m_movementIcon->setUIPosition(UIPosition(pos, size, HorAlign::Center, VerAlign::Center));
		m_movementIcon->load(L"loadout_Movement_Jetpack_Small.svg");
		break;
	case MovementToolType::RocketJump:
		size = float2(getBlockWidth(scoreCategory::MOVEMENT_TOOL) - m_iconOffset, getBlockWidth(scoreCategory::MOVEMENT_TOOL) - m_iconOffset);
		m_movementIcon->setUIPosition(UIPosition(pos, size, HorAlign::Center, VerAlign::Center));
		m_movementIcon->load(L"loadout_Movement_RocketJump_Small.svg");
		break;
	}
}

void playerScoreBlock::setMeleeTool(MeleeToolType tool)
{
	float2 pos = float2(
		getBlockPosition(scoreCategory::MELEE_TOOL).x + (getBlockWidth(scoreCategory::MELEE_TOOL) * 0.5f),
		getBlockPosition(scoreCategory::MELEE_TOOL).y + (getBlockWidth(scoreCategory::MELEE_TOOL) * 0.5f)
	);
	float2 size = float2(0.0f, 0.0f);
	switch (tool)
	{
	case MeleeToolType::Pickaxe:
		size = float2(getBlockWidth(scoreCategory::MELEE_TOOL) - m_iconOffset, getBlockWidth(scoreCategory::MELEE_TOOL) - m_iconOffset);
		m_meleeIcon->setUIPosition(UIPosition(pos, size, HorAlign::Center, VerAlign::Center));
		m_meleeIcon->load(L"loadout_Melee_Pickaxe_Small.svg");
		break;
	case MeleeToolType::Shovel:
		size = float2(getBlockWidth(scoreCategory::MELEE_TOOL) - m_iconOffset, getBlockWidth(scoreCategory::MELEE_TOOL) - m_iconOffset);
		m_meleeIcon->setUIPosition(UIPosition(pos, size, HorAlign::Center, VerAlign::Center));
		m_meleeIcon->load(L"loadout_Melee_Shovel_Small.svg");
		break;
	case MeleeToolType::Drill:
		size = float2(getBlockWidth(scoreCategory::MELEE_TOOL) - m_miniIconOffset, getBlockWidth(scoreCategory::MELEE_TOOL) - m_miniIconOffset);
		m_meleeIcon->setUIPosition(UIPosition(pos, size, HorAlign::Center, VerAlign::Center));
		m_meleeIcon->load(L"loadout_Melee_Drill_Small.svg");
		break;
	case MeleeToolType::Vacuum:
		size = float2(getBlockWidth(scoreCategory::MELEE_TOOL) - m_iconOffset, getBlockWidth(scoreCategory::MELEE_TOOL) - m_iconOffset);
		m_meleeIcon->setUIPosition(UIPosition(pos, size, HorAlign::Center, VerAlign::Center));
		m_meleeIcon->load(L"loadout_Melee_Pickaxe_Small.svg");
		break;
	}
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

void playerScoreBlock::refreshUI()
{
}

float ScoreboardUI::getInteralScoreboardHeight()
{
	float height = m_nrOfPlayers;
	return 0.0f;
}

void ScoreboardUI::applyLayoutDimensions()
{
	float2 origo = float2(0.0f, 0.0f);
	float2 pos;
	float2 size;

	pos = float2(origo.x + m_frameWidth + m_paddingWidth, origo.y + m_frameWidth + m_paddingWidth);
	size = float2(m_scoreboardWidth, m_scoreboardHeight);
	m_baseBackground->setUIPosition(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));

	pos = float2(origo.x + m_frameWidth, origo.y + m_frameWidth + m_paddingWidth + m_scoreboardHeight + m_paddingWidth);
	size = float2(m_paddingWidth + m_scoreboardWidth + m_paddingWidth, m_frameWidth);
	m_bottomFrame->setUIPosition(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));

	pos = float2(origo.x + m_frameWidth, origo.y + m_frameWidth + m_paddingWidth + m_scoreboardHeight);
	size = float2(m_paddingWidth + m_scoreboardWidth + m_paddingWidth, m_paddingWidth);
	m_bottomFramePadding->setUIPosition(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));

	m_leftFrame->createShape({
		float2(origo.x,  m_frameWidth),
		float2(origo.x, origo.y + m_frameWidth + m_paddingWidth + m_scoreboardHeight + m_paddingWidth),
		float2(m_frameWidth, origo.y + m_frameWidth + m_paddingWidth + m_scoreboardHeight + m_paddingWidth + m_frameWidth),
		float2(m_frameWidth, origo.y),
		});

	pos = float2(origo.x + m_frameWidth, origo.y + m_frameWidth);
	size = float2(m_paddingWidth, m_paddingWidth + m_scoreboardHeight + m_paddingWidth);
	m_leftFramePadding->setUIPosition(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));

	m_rightFrame->createShape({
		float2(origo.x + m_frameWidth + m_paddingWidth + m_scoreboardWidth + m_paddingWidth,  origo.y),
		float2(origo.x + m_frameWidth + m_paddingWidth + m_scoreboardWidth + m_paddingWidth, origo.y + m_frameWidth + m_paddingWidth + m_scoreboardHeight + m_paddingWidth + m_frameWidth),
		float2(origo.x + m_frameWidth + m_paddingWidth + m_scoreboardWidth + m_paddingWidth + m_frameWidth, origo.y + m_frameWidth + m_paddingWidth + m_scoreboardHeight + m_paddingWidth),
		float2(origo.x + m_frameWidth + m_paddingWidth + m_scoreboardWidth + m_paddingWidth + m_frameWidth, origo.y + m_frameWidth),
		});

	pos = float2(origo.x + m_frameWidth + m_paddingWidth + m_scoreboardWidth, origo.y + m_frameWidth);
	size = float2(m_paddingWidth, m_paddingWidth + m_scoreboardHeight + m_paddingWidth);
	m_rightFramePadding->setUIPosition(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
}

void ScoreboardUI::refreshUI()
{
}

void ScoreboardUI::draw(const D2D1::Matrix3x2F& transform)
{
	float2 screenSize((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
	m_root->setTranslation(screenSize.x * 0.02f, screenSize.y * 0.08f);
	m_root->render();
}



ScoreboardUI::ScoreboardUI(int nrOfPlayers)
{
	float2 screenSize((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
	m_root = std::make_shared<UIGroup>();
	UINode::addChild(m_root);

	//We have not added any entries yet, so we create a temp just to get the measurements
	playerScoreBlock temp;
	m_nrOfPlayers = (float)nrOfPlayers;
	m_scoreboardWidth = temp.getTotalWidth();
	m_playerRowHeight = temp.getTotalHight();
	m_scoreboardHeight = (m_nrOfPlayers * m_playerRowHeight) + (m_paddingWidth * (m_nrOfPlayers - 1.0f));

	// origio is top left of the whole scoreboard
	float2 origo = float2(0.0f, 0.0f);
	float2 pos = float2(0.0f, 0.0f);
	float2 size = float2(50.0f, 50.0f);

	//Create formats
	m_headerTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), m_headerFontSize);
	m_headerTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	m_headerTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_titleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), m_titleFontSize);
	m_titleTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	m_titleTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);


	//Scoreboard frame and background
	pos = float2(origo.x + m_frameWidth + m_paddingWidth, origo.y + m_frameWidth + m_paddingWidth);
	size = float2(m_scoreboardWidth, m_scoreboardHeight);
	m_baseBackground = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_baseBackground->setSolidFillColor(m_baseBackgroundColor);
	m_root->addChild(m_baseBackground);

	//Top frame
	pos = float2(origo.x + m_frameWidth, origo.y);
	size = float2(m_paddingWidth + m_scoreboardWidth + m_paddingWidth, m_frameWidth);
	m_topFrame = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_topFrame->setSolidFillColor(m_FrameColor);

	pos = float2(origo.x + m_frameWidth, origo.y + m_frameWidth);
	size = float2(m_paddingWidth + m_scoreboardWidth + m_paddingWidth, m_paddingWidth);
	m_topFramePadding = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_topFramePadding->setSolidFillColor(m_paddingColor);

	m_root->addChild(m_topFrame);
	m_root->addChild(m_topFramePadding);

	//Bottom frame
	pos = float2(origo.x + m_frameWidth, origo.y + m_frameWidth + m_paddingWidth + m_scoreboardHeight + m_paddingWidth);
	size = float2(m_paddingWidth + m_scoreboardWidth + m_paddingWidth, m_frameWidth);
	m_bottomFrame = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_bottomFrame->setSolidFillColor(m_FrameColor);

	pos = float2(origo.x + m_frameWidth, origo.y + m_frameWidth + m_paddingWidth + m_scoreboardHeight);
	size = float2(m_paddingWidth + m_scoreboardWidth + m_paddingWidth, m_paddingWidth);
	m_bottomFramePadding = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_bottomFramePadding->setSolidFillColor(m_paddingColor);

	m_root->addChild(m_bottomFrame);
	m_root->addChild(m_bottomFramePadding);

	//Left frame
	m_leftFrame = std::make_shared<UIShape>();
	m_leftFrame->setSolidFillColor(m_FrameColor);
	m_leftFrame->createShape({
	float2(origo.x,  m_frameWidth),	//top left
	float2(origo.x, origo.y + m_frameWidth + m_paddingWidth + m_scoreboardHeight + m_paddingWidth),	//bottom left
	float2(m_frameWidth, origo.y + m_frameWidth + m_paddingWidth + m_scoreboardHeight + m_paddingWidth + m_frameWidth),	//bottom right
	float2(m_frameWidth, origo.y),	//top right
		});

	pos = float2(origo.x + m_frameWidth, origo.y + m_frameWidth);
	size = float2(m_paddingWidth, m_paddingWidth + m_scoreboardHeight + m_paddingWidth);
	m_leftFramePadding = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_leftFramePadding->setSolidFillColor(m_paddingColor);

	m_root->addChild(m_leftFrame);
	m_root->addChild(m_leftFramePadding);


	//Right frame
	m_rightFrame = std::make_shared<UIShape>();
	m_rightFrame->setSolidFillColor(m_FrameColor);
	m_rightFrame->createShape({
	float2(origo.x + m_frameWidth + m_paddingWidth + m_scoreboardWidth + m_paddingWidth,  origo.y),	//top left
	float2(origo.x + m_frameWidth + m_paddingWidth + m_scoreboardWidth + m_paddingWidth, origo.y + m_frameWidth + m_paddingWidth + m_scoreboardHeight + m_paddingWidth + m_frameWidth),	//bottom left
	float2(origo.x + m_frameWidth + m_paddingWidth + m_scoreboardWidth + m_paddingWidth + m_frameWidth, origo.y + m_frameWidth + m_paddingWidth + m_scoreboardHeight + m_paddingWidth),	//bottom right
	float2(origo.x + m_frameWidth + m_paddingWidth + m_scoreboardWidth + m_paddingWidth + m_frameWidth, origo.y + m_frameWidth),	//top right
		});

	pos = float2(origo.x + m_frameWidth + m_paddingWidth + m_scoreboardWidth, origo.y + m_frameWidth);
	size = float2(m_paddingWidth, m_paddingWidth + m_scoreboardHeight + m_paddingWidth);
	m_rightFramePadding = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
	m_rightFramePadding->setSolidFillColor(m_paddingColor);

	m_root->addChild(m_rightFrame);
	m_root->addChild(m_rightFramePadding);

	//Header text
	pos = float2(m_frameWidth + m_paddingWidth + temp.getBlockPosition(temp.scoreCategory::KILLS).x, 0.0f);
	size = float2(temp.getBlockWidth(temp.scoreCategory::KILLS), m_frameWidth);
	m_killsHeader = std::make_shared<Text>(
		UIPosition(pos, size, HorAlign::Left, VerAlign::Top),
		m_headerTextFormat,
		Localization::getInstance().getWString(L"ui.post_match.scoreboard.eliminations"));
	m_killsHeader->setColor(m_headerTextColor);
	m_topFrame->addChild(m_killsHeader);

	pos = float2(m_frameWidth + m_paddingWidth + temp.getBlockPosition(temp.scoreCategory::DEATHS).x, 0.0f);
	size = float2(temp.getBlockWidth(temp.scoreCategory::DEATHS), m_frameWidth);
	m_deathsHeader = std::make_shared<Text>(
		UIPosition(pos, size, HorAlign::Left, VerAlign::Top),
		m_headerTextFormat,
		Localization::getInstance().getWString(L"ui.post_match.scoreboard.defeats"));
	m_deathsHeader->setColor(m_headerTextColor);
	m_topFrame->addChild(m_deathsHeader);

	pos = float2(m_frameWidth + m_paddingWidth + temp.getBlockPosition(temp.scoreCategory::INVENTORY).x, 0.0f);
	size = float2(temp.getBlockWidth(temp.scoreCategory::INVENTORY), m_frameWidth);
	m_inventoryHeader = std::make_shared<Text>(
		UIPosition(pos, size, HorAlign::Left, VerAlign::Top),
		m_headerTextFormat,
		Localization::getInstance().getWString(L"ui.post_match.scoreboard.inventory"));
	m_inventoryHeader->setColor(m_headerTextColor);
	m_topFrame->addChild(m_inventoryHeader);

	pos = float2(m_frameWidth + m_paddingWidth + temp.getBlockPosition(temp.scoreCategory::SCORE).x, 0.0f);
	size = float2(temp.getBlockWidth(temp.scoreCategory::SCORE), m_frameWidth);
	m_scoreHeader = std::make_shared<Text>(
		UIPosition(pos, size, HorAlign::Left, VerAlign::Top),
		m_headerTextFormat,
		Localization::getInstance().getWString(L"ui.post_match.scoreboard.score"));
	m_scoreHeader->setColor(m_headerTextColor);
	m_topFrame->addChild(m_scoreHeader);

	//Scoreboard Title
	pos = float2(m_frameWidth + m_paddingWidth + (m_scoreboardWidth * 0.5f), (screenSize.y * 0.02f) - m_frameWidth - m_paddingWidth);
	size = float2(m_scoreboardWidth, m_frameWidth * 2.0f);
	m_scoreboardTitle = std::make_shared<Text>(
		UIPosition(pos, size, HorAlign::Center, VerAlign::Bottom),
		m_titleTextFormat,
		Localization::getInstance().getWString(L"ui.post_match.title"));
	m_scoreboardTitle->setColor(m_headerTextColor);
	m_topFrame->addChild(m_scoreboardTitle);


	//Crown icon
	float offset = 1.0f; //I dunno, it just looked better
	pos = float2(m_frameWidth + m_paddingWidth + 
		temp.getBlockPosition(temp.scoreCategory::POSITION).x + (temp.getBlockWidth(temp.scoreCategory::POSITION) * 0.5f) + offset,
		m_frameWidth + m_paddingWidth + temp.getBlockPosition(temp.scoreCategory::POSITION).y + offset);
	m_winnerCrown = std::make_shared<SVGLoader>(UIPosition(pos, m_crownSize, HorAlign::Center, VerAlign::Bottom), L"Scoreboard_Crown.svg");
	m_root->addChild(m_winnerCrown);

	applyLayoutDimensions();
}

void ScoreboardUI::setRowCount(int count)
{
	if (count <= 0)
		count = 1;

	float newCount = (float)count;
	if (std::fabs(newCount - m_nrOfPlayers) < 0.001f)
		return;

	m_nrOfPlayers = newCount;
	m_scoreboardHeight = (m_nrOfPlayers * m_playerRowHeight) + (m_paddingWidth * (m_nrOfPlayers - 1.0f));
	applyLayoutDimensions();
}

void ScoreboardUI::createPlayerEntry(std::wstring name, UINT32 color, ExplosionToolType explosionTool, MovementToolType movementTool, MeleeToolType meleeTool, int kills, int deaths, int bagAmount, int depositAmount, bool showPosition, int positionOverride)
{
	std::shared_ptr<playerScoreBlock> newEntry = std::make_shared<playerScoreBlock>();
	if (showPosition)
	{
		if (positionOverride >= 0)
			newEntry->setLeaderboardPosition(positionOverride);
		else
			newEntry->setLeaderboardPosition((int)m_scoreboard.size() + 1);
	}
	else
		newEntry->setLeaderboardPositionVisible(false);
	newEntry->setPlayerName(name);
	newEntry->setPlayerColor(color);
	newEntry->setThrowableTool(explosionTool);
	newEntry->setMovementTool(movementTool);
	newEntry->setMeleeTool(meleeTool);
	newEntry->setPlayerKills(kills);
	newEntry->setPlayerDeaths(deaths);
	newEntry->setBagAmount(bagAmount);
	newEntry->setDepositAmount(depositAmount);

	float2 pos = float2(m_frameWidth + m_paddingWidth, m_frameWidth + m_paddingWidth + ((float)m_scoreboard.size() * newEntry->getTotalHight()) + ((float)m_scoreboard.size() * m_paddingWidth));
	newEntry->setTranslation(pos);
	m_baseBackground->addChild(newEntry);

	m_scoreboard.push_back(newEntry);

	if ((int)m_scoreboard.size() > (int)m_nrOfPlayers)
		setRowCount((int)m_scoreboard.size());
}

void ScoreboardUI::clearPlayerEntries()
{
	for (const auto& entry : m_scoreboard)
		m_baseBackground->removeChild(entry);
	m_scoreboard.clear();
	setRowCount(0);
}
