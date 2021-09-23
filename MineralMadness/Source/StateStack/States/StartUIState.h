#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"

class StartUIState : public StateItem
{
private:
	TextFormat m_textFormat;

	Image m_doge;
	Button m_backButton;
	Checkbox m_checkbox1;
	Checkbox m_checkbox2;
	Text m_textX;
	Text m_textY;

	Text m_dogeText[5];

public:
	StartUIState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

