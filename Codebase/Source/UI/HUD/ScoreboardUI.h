#pragma once
#include "_UIWidgets.h"

class playerScoreBlock : public UIComponent {
private:
	struct block
	{
		//std::shared_ptr<UIRectangle> background;
		//std::shared_ptr<Text> text;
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

public:
	playerScoreBlock();
	~playerScoreBlock();
};


class ScoreboardUI : public UIComponent {
private:
	//std::shared_ptr<UIGroup> m_root;

	//std::shared_ptr<CustomText> m_header;
public:
	ScoreboardUI();
	~ScoreboardUI();
};

