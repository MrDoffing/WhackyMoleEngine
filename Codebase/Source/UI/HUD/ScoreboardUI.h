#pragma once
#include "_UIWidgets.h"

class playerScoreBlock : public UIComponent {
private:
	struct block
	{
		std::shared_ptr<UIRectangle> background;
		std::shared_ptr<Text> text;
	};

	std::shared_ptr<TextFormat> m_generalBlockTextFormat;
	std::shared_ptr<TextFormat> m_bigBlockTextFormat;
	std::shared_ptr<TextFormat> m_nameTextFormat;
	const float m_generalBlockTextFontSize = 25.0f;
	const float m_bigBlockTextFontSize = 32.0f;

	std::shared_ptr<UIGroup> m_root;

	block m_position;
	block m_player;
	block m_throwable;
	std::shared_ptr<SVGLoader> m_throwableIcon;
	block m_movement;
	std::shared_ptr<SVGLoader> m_movementIcon;
	block m_melee;
	std::shared_ptr<SVGLoader> m_meleeIcon;
	block m_kills;
	block m_deaths;
	block m_inventory; //what's left in the bag
	block m_score;	//what is in the deposit station

	std::shared_ptr<UIRectangle> m_background;
	Color m_playerColor = Color(0x71AA34, 1.0f);	//This is only a temp color
	Color m_blockBackgroundColor = Color(0x2E222F, 1.0f);
	Color m_generalTextColor = Color(0x7F708A, 1.0f);
	Color m_HightlightTextColor = Color(0xFFFFFF, 1.0f);

	const float m_backgroundHight = 50.0f;
	const float m_generalBlockHeight = 40.0f;
	const float m_blockPadding = 5.0f;
	const float m_roundness = 7.5f;
	const float m_miniRoundness = 3.5f;
	const float m_iconOffset = 7.5f;
	const float m_miniIconOffset = 12.5f;

	const float m_positionBlockWidth = 32.5f;
	const float m_playerNameBlockWidth = 300.0f;
	const float m_toolBlockWidth = 30.0f;
	const float m_killsBlockWidth = 150.0f;
	const float m_deathsBlockWidth = 150.0f;
	const float m_InventoryBlockWidth = 125.0f;
	const float m_scoreBlockWidth = 100.0f;
public:
	playerScoreBlock() noexcept;
	~playerScoreBlock() = default;

	enum scoreCategory {
		POSITION,
		NAME,
		THROWABLE_TOOL,
		MOVEMENT_TOOL,
		MELEE_TOOL,
		KILLS,
		DEATHS,
		INVENTORY,
		SCORE
	};

	float2 getBlockPosition(scoreCategory category);
	float getBlockWidth(scoreCategory category);
	float getTotalWidth();
	float getTotalHight();

	void setLeaderboardPosition(int position);
	void setLeaderboardPositionVisible(bool visible);
	void setPlayerName(std::wstring name);
	void setPlayerColor(UINT32 color);
	void setThrowableTool(ExplosionToolType tool);
	void setMovementTool(MovementToolType tool);
	void setMeleeTool(MeleeToolType tool);
	void setPlayerKills(int kills);
	void setPlayerDeaths(int deaths);
	void setBagAmount(int amount);
	void setDepositAmount(int amount);

	void refreshUI() override;
};


class ScoreboardUI : public UIComponent {
private:
	std::shared_ptr<UIGroup> m_root;

	std::shared_ptr<Text> m_scoreboardTitle;
	std::shared_ptr<TextFormat> m_headerTextFormat;
	std::shared_ptr<TextFormat> m_titleTextFormat;
	std::shared_ptr<Text> m_playerNameHeader;
	std::shared_ptr<Text> m_toolsHeader;
	std::shared_ptr<Text> m_killsHeader;
	std::shared_ptr<Text> m_deathsHeader;
	std::shared_ptr<Text> m_inventoryHeader;
	std::shared_ptr<Text> m_scoreHeader;
	const float m_headerFontSize = 20.0f;
	const float m_titleFontSize = 65.0f;

	const Color m_headerTextColor = Color(0xFFFFFF, 1.0f);
	const Color m_baseBackgroundColor = Color(0x2E222F, 1.0f);
	const Color m_FrameColor = Color(0x3D3445, 1.0f);
	const Color m_paddingColor = Color(0x7F708A, 1.0f);

	const float m_frameWidth = 25.0f;
	const float m_paddingWidth = 2.5f;

	float m_scoreboardWidth;
	float m_scoreboardHeight;
	float m_nrOfPlayers;
	float m_playerRowHeight;

	float m_playerScoreboardBlockWidth = 50.0f;
	std::shared_ptr<UIRectangle> m_baseBackground;
	std::shared_ptr<UIRectangle> m_topFrame;
	std::shared_ptr<UIRectangle> m_topFramePadding;
	std::shared_ptr<UIRectangle> m_bottomFrame;
	std::shared_ptr<UIRectangle> m_bottomFramePadding;
	std::shared_ptr<UIShape> m_leftFrame;
	std::shared_ptr<UIRectangle> m_leftFramePadding;
	std::shared_ptr<UIShape> m_rightFrame;
	std::shared_ptr<UIRectangle> m_rightFramePadding;

	const float2 m_crownSize = float2(45.0f, 33.4f);
	std::shared_ptr<SVGLoader> m_winnerCrown;

	std::vector<std::shared_ptr<playerScoreBlock>> m_scoreboard;

	float getInteralScoreboardHeight();
	void applyLayoutDimensions();
	void refreshUI() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	ScoreboardUI(int nrOfPlayers);
	~ScoreboardUI() = default;
	void setRowCount(int count);
	void createPlayerEntry(std::wstring name, UINT32 color, ExplosionToolType explosionTool, MovementToolType movementTool, MeleeToolType meleeTool, int kills, int deaths, int bagAmount, int depositAmount, bool showPosition = true, int positionOverride = -1);
	void clearPlayerEntries();
};

