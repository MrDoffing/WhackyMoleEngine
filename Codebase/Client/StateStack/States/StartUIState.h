#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"

// UI examples to showcase how they work
class StartUIState : public StateItem
{
private:
	//std::unique_ptr<Image> m_topLeft;
	//std::unique_ptr<Image> m_top;
	//std::unique_ptr<Image> m_topRight;
	//std::unique_ptr<Image> m_center;
	//std::unique_ptr<Image> m_bottomLeft;
	//std::unique_ptr<Image> m_bottom;
	//std::unique_ptr<Image> m_bottomRight;


	std::unique_ptr<Image> m_doge;
	std::unique_ptr<Button> m_backButton;
	std::unique_ptr<Button> m_playButton;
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