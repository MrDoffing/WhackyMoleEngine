#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "Controls.h"
#include "CommonMenuFoundation.h"

class RemapUIState : public StateItem, public CommonMenuFoundation
{
private:
	struct ControlEntry
	{
		std::shared_ptr<Button> m_keyboardButton;
		std::shared_ptr<keyIcon> m_keyboardIcon;

		std::shared_ptr<Button> m_mouseButton;
		std::shared_ptr<keyIcon> m_MouseIcon;

		std::shared_ptr<Button> m_gamepadButton;
		std::shared_ptr<keyIcon> m_gamepadIcon;

		std::shared_ptr<Text> m_text;
		Controls::ControlFunction m_function;

		ControlEntry(std::wstring title, Controls::ControlFunction function, int entryNr)
		{
			std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 24.0f);
			std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
			buttonTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
			titleTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
			titleTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);

			float2 screenSize((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
			float2 keyboardPosition = float2((screenSize.x * 0.5f) - 100.0f, (screenSize.y * 0.5f) + (80.0f * entryNr));
			//m_keyboardButton = std::make_shared<Button>(GridPosition(GRID_X::X8, GRID_Y(5 + entryNr * 2), 140.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, Controls::getKeyboardString(function), 10.0f);
			//m_mouseButton = std::make_shared<Button>(GridPosition(GRID_X::X14, GRID_Y(5 + entryNr * 2), 140.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, Controls::getMouseString(function), 10.0f);
			//m_gamepadButton = std::make_shared<Button>(GridPosition(GRID_X::X20, GRID_Y(5 + entryNr * 2), 140.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, Controls::getGamePadString(function), 10.0f);

			m_keyboardButton = std::make_shared<Button>(GridPosition(keyboardPosition, float2(140.0f, 45.0f), HorAlign::Center, VerAlign::Bottom), buttonTextFormat, L"", 10.0f);
			m_keyboardIcon = std::make_shared<keyIcon>(keyboardPosition, keyIcon::ButtonSize::LARGE, function, keyIcon::ControllerType::KEYBOARD);

			float2 mousePosition = float2(keyboardPosition.x + 100.0f, keyboardPosition.y);
			m_mouseButton = std::make_shared<Button>(GridPosition(mousePosition, float2(140.0f, 45.0f), HorAlign::Center, VerAlign::Bottom), buttonTextFormat, L"", 10.0f);
			m_MouseIcon = std::make_shared<keyIcon>(mousePosition, keyIcon::ButtonSize::LARGE, function, keyIcon::ControllerType::MOUSE);

			float2 GamepadPosition = float2(keyboardPosition.x + 200.0f, keyboardPosition.y);
			m_gamepadButton = std::make_shared<Button>(GridPosition(GamepadPosition, float2(140.0f, 45.0f), HorAlign::Center, VerAlign::Bottom), buttonTextFormat, L"", 10.0f);
			m_gamepadIcon = std::make_shared<keyIcon>(GamepadPosition, keyIcon::ButtonSize::LARGE, function, keyIcon::ControllerType::XBOX);

			float2 TextPosition = float2(keyboardPosition.x - 100.0f, keyboardPosition.y);
			m_text = std::make_shared<Text>(GridPosition(TextPosition, float2(140.0f, 45.0f), HorAlign::Center, VerAlign::Bottom), titleTextFormat, title);
			m_function = function;
		}
	};

	std::unique_ptr<Text> m_title;
	std::unique_ptr<Text> m_keyboardTitle;
	std::unique_ptr<Text> m_mouseTitle;
	std::unique_ptr<Text> m_gamePadTitle;
	std::unique_ptr<Text> m_inputPrompt;

	std::unique_ptr<Button> m_backButton;
	std::unique_ptr<Button> m_resetButton;

	std::vector<ControlEntry> m_remapButtons;

	bool m_remapKeyboard = false;
	bool m_remapMouse = false;
	bool m_remapGamePad = false;
	Controls::ControlFunction m_remapFunction;

	bool remapKeyboard();
	bool remapMouse();
	bool remapGamePad();
	void resetCurrentBindings();

public:
	RemapUIState();

	void init() override;
	void destruct() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

