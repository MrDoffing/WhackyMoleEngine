#pragma once
#include "_UIWidgets.h"

class playerScoreBlock : public UIComponent {
private:
	struct block
	{
		std::shared_ptr<UIRectangle> background;
		std::shared_ptr<Text> text;
	};

	block m_position;
	block m_player;
	block m_throwable;
	block m_movement;
	block m_melee;
	block m_kills;
	block m_deaths;
	block m_inventory; //what's left in the bag
	block m_score;	//what is in the deposit station

	std::shared_ptr<UIRectangle> m_background;

	const float m_textFontSize = 25.0f;
	const float m_backgroundHeight = 10.0f;

	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	playerScoreBlock() noexcept;
	~playerScoreBlock() = default;

	enum scoreCategory {
		POSITION,
		NAME,
		TOOL,
		KILLS,
		DEATHS,
		INVENTORY,
		SCORE
	};

	//float getBlockWidth(scoreCategory category);
	//void setBlockWidth(scoreCategory category);

	void setLeaderboardPosition(int position);
	void setPlayerName(std::wstring name);
	void setPlayerColor(UINT32 color);
	void setThrowableTool();
	void setMovementTool();
	void setMeleeTool();
	void setPlayerKills(int kills);
	void setPlayerDeaths(int deaths);
	void setBagAmount(int amount);
	void setDepositAmount(int amount);
};


class ScoreboardUI : public UIComponent {
private:
	std::shared_ptr<UIGroup> m_root;

	std::shared_ptr<CustomText> m_scoreboardHeader;
	std::shared_ptr<Text> m_playerNameHeader;
	std::shared_ptr<Text> m_toolsHeader;
	std::shared_ptr<Text> m_killsHeader;
	std::shared_ptr<Text> m_deathsHeader;
	std::shared_ptr<Text> m_inventoryHeader;
	std::shared_ptr<Text> m_scoreHeader;

	const Color m_backgroundColor = Color(0x3D3445, 1.0f);
	const Color m_paddingColor = Color(0x7F708A, 1.0f);

	const float2 m_verticalBackgroundSize = float2(1000.0f, 25.0f);
	const float2 m_horizonalBackgroundSize = float2(25.0f, 500.0f);
	const float m_backgroundLength = 1000.0f;
	const float m_backgroundWidth = 25.0f;
	float m_paddingWidth = 2.5f;
	float m_nrOfPlayers = 8.0f;
	float m_playerScoreboardBlockWidth = 50.0f;
	std::shared_ptr<UIRectangle> m_topBackground;
	std::shared_ptr<UIRectangle> m_topPadding;
	std::shared_ptr<UIRectangle> m_bottomBackground;
	std::shared_ptr<UIRectangle> m_bottomPadding;
	std::shared_ptr<UIShape> m_leftBackground;
	std::shared_ptr<UIRectangle> m_leftPadding;
	std::shared_ptr<UIShape> m_rightBackground;
	std::shared_ptr<UIRectangle> m_rightPadding;

	std::shared_ptr<SVGLoader> m_winnerCrown;

	std::vector<playerScoreBlock> m_scoreboard;

	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	ScoreboardUI();
	~ScoreboardUI() = default;
	void createPlayerEntry(std::wstring name, UINT32 color, int kills, int deaths, int bagAmount, int depositAmount);
};

