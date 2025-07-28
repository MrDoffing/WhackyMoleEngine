#pragma once
#include "_UIWidgets.h"

class playerScoreBlock : public UIComponent {
private:
	struct block
	{
		std::shared_ptr<UIRectangle> background;
		std::shared_ptr<Text> text;
	};

	ClientID m_id;
	block m_position;
	block m_player;
	block m_throwable;
	block m_movement;
	block m_melee;
	block m_kills;
	block m_deaths;
	block m_inventory;
	block m_score;

	const float m_textFontSize = 25.0f;
	const float m_backgroundHeight = 10.0f;


public:
	playerScoreBlock() noexcept;
	~playerScoreBlock() = default;
	float2 getTotalSize();

	enum scoreCategory {
		POSITION,
		NAME,
		TOOL,
		KILLS,
		DEATHS,
		INVENTORY,
		SCORE
	};

	float getBlockWidth(scoreCategory category);
	void setBlockWidth(scoreCategory category);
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

	std::shared_ptr<UIRectangle> m_topBackground;
	std::shared_ptr<UIRectangle> m_bottomBackground;
	std::shared_ptr<UIRectangle> m_leftBackground;
	std::shared_ptr<UIRectangle> m_rightBackground;

	std::shared_ptr<SVGLoader> m_winnerCrown;

	std::vector<playerScoreBlock> m_scoreboard;
public:
	ScoreboardUI();
	~ScoreboardUI() = default;
};

