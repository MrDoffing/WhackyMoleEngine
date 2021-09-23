#pragma once
#include "StateItem.h"
#include "MenuState.h"
#include "SceneManager.h"
#include "_UIWidgets.h"

class PlayState : public StateItem
{
private:
	SceneManager m_sceneManager;

	// UI examples to showcase how they work
	TextFormat m_textFormat;
	Button m_menuButton;
	std::unique_ptr<TextFormat> m_formatExample;
	std::unique_ptr<Text> m_textExample;
	std::unique_ptr<Image> m_imageExample;
	std::unique_ptr<Button> m_buttonExample;
	std::unique_ptr<Checkbox> m_checkboxExample;

	std::unique_ptr<TextFormat> m_formatSliderExample;
	std::unique_ptr<Slider> m_sliderExample;
	//std::unique_ptr<DropDownSelection> m_dropDownExample;

	std::unique_ptr<Text> m_textX;
	std::unique_ptr<Text> m_textY;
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

