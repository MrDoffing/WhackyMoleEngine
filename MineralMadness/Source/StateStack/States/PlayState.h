#pragma once
#include "StateItem.h"
#include "SceneManager.h"
#include "_UIWidgets.h"

class PlayState : public StateItem
{
private:
	SceneManager m_sceneManager;

	// UI examples to showcase how they work
	TextFormat m_formatExample;
	Text m_textExample;
	Image m_imageExample;
	Button m_buttonExample;
	Checkbox m_checkboxExample;

	TextFormat m_formatSliderExample;
	Slider m_sliderExample;
	//DropDownSelection m_dropDownExample;

	Text m_textX;
	Text m_textY;
public:
	PlayState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

