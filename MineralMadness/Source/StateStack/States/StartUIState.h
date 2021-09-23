#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"

class StartUIState : public StateItem
{
private:
	// UI examples to showcase how they work
	std::unique_ptr<TextFormat> m_textFormat;
	std::unique_ptr<TextFormat> m_formatSliderExample;

	std::unique_ptr<Image> m_doge;
	std::unique_ptr<Button> m_backButton;
	std::unique_ptr<Checkbox> m_checkbox1;
	std::unique_ptr<Checkbox> m_checkbox2;
	std::unique_ptr<Slider> m_sliderExample;
	std::unique_ptr<Text> m_textX;
	std::unique_ptr<Text> m_textY;
	//std::unique_ptr<DropDownSelection> m_dropDownExample;

	std::unique_ptr<Text> m_dogeText[5];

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

