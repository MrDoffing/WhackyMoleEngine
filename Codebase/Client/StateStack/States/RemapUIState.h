#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "Controls.h"

class RemapUIState : public StateItem
{
private:
	struct ControlEntry
	{
		std::shared_ptr<Button> m_button;
		std::shared_ptr<Text> m_text;
		Controls::ControlFunction m_function;

		ControlEntry(std::wstring title, Controls::ControlFunction function, int entryNr)
		{
			std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 24.0f);
			std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
			buttonTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
			titleTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
			titleTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);

			m_button = std::make_shared<Button>(GridPosition(GRID_X::X15, GRID_Y(3 + entryNr * 2), 280.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, Controls::getBinding(function), 10.0f);
			m_text = std::make_shared<Text>(GridPosition(GRID_X::X4, GRID_Y(3 + entryNr * 2), 200.0f, 45.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, title);
			m_function = function;
		}
	};

	std::unique_ptr<Text> m_title;
	std::unique_ptr<Text> m_inputPrompt;

	std::unique_ptr<Button> m_backButton;
	std::unique_ptr<Button> m_resetButton;

	std::vector<ControlEntry> m_remapButtons;

	std::unique_ptr<Image> m_background;
	MouseIcon m_mouse;

	bool m_remap = false;
	Controls::ControlFunction m_remapFunction;

	bool remapControls();
	void resetCurrentBindings();

public:
	RemapUIState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

