#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"

// UI examples to showcase how they work
class StartUIState : public StateItem
{
private:
	// These are the basic types or formats we will need
	std::unique_ptr<TextFormat> m_buttonTextFormat;
	std::unique_ptr<TextFormat> m_titleTextFormat;
	std::unique_ptr<TextFormat> m_textBodyFormat;
	std::unique_ptr<TextFormat> m_dropDownBodyFormat;

	std::unique_ptr<Image> m_doge;

	std::unique_ptr<Checkbox> m_test1;
	std::unique_ptr<Checkbox> m_test2;
	std::unique_ptr<Checkbox> m_test3;
	std::unique_ptr<Checkbox> m_test4;

	std::unique_ptr<Button> m_backButton;
	std::unique_ptr<Checkbox> m_checkbox1;
	std::unique_ptr<Checkbox> m_checkbox2;
	std::unique_ptr<Slider> m_sliderExample;
	std::unique_ptr<Text> m_textX;
	std::unique_ptr<Text> m_textY;
	std::unique_ptr<DropDownSelection> m_dropDownExample;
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

