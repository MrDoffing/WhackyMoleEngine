#include "pch.h"
#include "RemapUIState.h"
#include "Network.h"
#include "Settings.h"

bool RemapUIState::remapKeyboard()
{
	DirectX::Keyboard::Keys key = IO::get()->checkKeyPress();
	bool remapped = false;

	if (Controls::controlPressed(Controls::PAUSE))
	{
		Controls::reMapControl(m_remapFunction, DirectX::Keyboard::Keys(-1));
		remapped = true;
	}
	else if (key != DirectX::Keyboard::Keys(-1))
	{
		Controls::reMapControl(m_remapFunction, key);
		remapped = true;
	}

	return remapped;
}

bool RemapUIState::remapMouse()
{
	IO::MouseButton mb = IO::get()->checkMousePress();
	bool remapped = false;

	if (Controls::controlPressed(Controls::PAUSE))
	{
		Controls::reMapControl(m_remapFunction, IO::MouseButton(-1));
		remapped = true;
	}
	else if (mb != IO::MouseButton(-1))
	{
		Controls::reMapControl(m_remapFunction, mb);
		remapped = true;
	}

	return remapped;
}

bool RemapUIState::remapGamePad()
{
	GamePadButton gpb = GP::getInstance()->checkGamePadPress();
	bool remapped = false;

	if (Controls::controlPressed(Controls::PAUSE))
	{
		Controls::reMapControl(m_remapFunction, GamePadButton::EMPTY);
		remapped = true;
	}
	else if (gpb != GamePadButton::EMPTY)
	{
		Controls::reMapControl(m_remapFunction, gpb);
		remapped = true;
	}

	return remapped;
}

void RemapUIState::resetCurrentBindings()
{
	Controls::resetDefaults();
}

RemapUIState::RemapUIState() : StateItem("RemapUIState")
{
	//Create text formats
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	std::shared_ptr<TextFormat> promptTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 24.0f);
	std::shared_ptr<TextFormat> mainTitleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 60.0f);

	m_title = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y1, 1000.0f, 150.0f, GRID_POSITION_TYPE::CENTER), mainTitleTextFormat, L"Controls");
	m_keyboardTitle = std::make_unique<Text>(GridPosition(GRID_X::X8, GRID_Y::Y3, 1000.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"Keyboard");
	m_mouseTitle = std::make_unique<Text>(GridPosition(GRID_X::X14, GRID_Y::Y3, 1000.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"Mouse");
	m_gamePadTitle = std::make_unique<Text>(GridPosition(GRID_X::X20, GRID_Y::Y3, 1000.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"Gamepad");
	m_inputPrompt = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y(23), 1000.0f, 150.0f, GRID_POSITION_TYPE::CENTER), promptTextFormat, L"");

	m_backButton = std::make_unique<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 45.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonTextFormat, L"Back", 10.0f);
	m_resetButton = std::make_unique<Button>(GridPosition(GRID_X::X8, GRID_Y::Y1, 150.0f, 45.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonTextFormat, L"Reset", 10.0f);

	m_remapButtons.push_back(ControlEntry(L"JUMP:", Controls::JUMP, (int)m_remapButtons.size()));
	m_remapButtons.push_back(ControlEntry(L"PRIMARY:", Controls::PRIMARY, (int)m_remapButtons.size()));
	m_remapButtons.push_back(ControlEntry(L"PRIMARY_SPECIAL:", Controls::PRIMARY_SPECIAL, (int)m_remapButtons.size()));
	m_remapButtons.push_back(ControlEntry(L"GRAPPLE:", Controls::MOVEMENT, (int)m_remapButtons.size()));
	m_remapButtons.push_back(ControlEntry(L"SCANNER:", Controls::SCANNER, (int)m_remapButtons.size()));
	m_remapButtons.push_back(ControlEntry(L"ACTIVATE POWER:", Controls::ACTIVATE_POWER_UP, (int)m_remapButtons.size()));
	m_remapButtons.push_back(ControlEntry(L"INTERACT:", Controls::INTERACT, (int)m_remapButtons.size()));
	m_remapButtons.push_back(ControlEntry(L"SCOREBOARD:", Controls::SCOREBOARD, (int)m_remapButtons.size()));
}

void RemapUIState::init()
{
}

void RemapUIState::destruct()
{
}

void RemapUIState::update(double dt)
{
	CommonMenuFoundation::update(dt);
	m_inputPrompt->setText(L"Waiting for input...\nPress " + Controls::getBinding(Controls::PAUSE) + L" to clear slot");

	if (GP::getInstance()->gamePadPressed(GamePadButton::B))
		m_backButton->setGamepadDown(true);
	if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadReleased(GamePadButton::B))
	{
		m_backButton->setGamepadDown(false);
		pop_one(false);
	}
	else if (m_resetButton->checkMouseClick())
	{
		resetCurrentBindings();
	}
	else if (m_remapKeyboard)
	{
		if (!m_backButton->checkMouseHover())
			m_remapKeyboard = !remapKeyboard();
	}
	else if (m_remapMouse)
	{
		if (!m_backButton->checkMouseHover())
			m_remapMouse = !remapMouse();
	}
	else if (m_remapGamePad)
	{
		if (!m_backButton->checkMouseHover())
			m_remapGamePad = !remapGamePad();
	}
	else
	{
		for (int i = 0; i < m_remapButtons.size(); i++)
		{
			//m_remapButtons.at(i).m_keyboardButton->setText(Controls::getKeyboardString(m_remapButtons.at(i).m_function));
			m_remapButtons.at(i).m_keyboardIcon->updateKey();
			//m_remapButtons.at(i).m_mouseButton->setText(Controls::getMouseString(m_remapButtons.at(i).m_function));
			m_remapButtons.at(i).m_MouseIcon->updateKey();
			//m_remapButtons.at(i).m_gamepadButton->setText(Controls::getGamePadString(m_remapButtons.at(i).m_function));
			m_remapButtons.at(i).m_gamepadIcon->updateKey();


			if (m_remapButtons.at(i).m_keyboardButton->checkMouseClick())
			{
				m_remapKeyboard = true;
				m_remapFunction = m_remapButtons.at(i).m_function;
				m_remapButtons.at(i).m_keyboardButton->setText(L"...");
			}
			else if (m_remapButtons.at(i).m_mouseButton->checkMouseClick())
			{
				m_remapMouse = true;
				m_remapFunction = m_remapButtons.at(i).m_function;
				m_remapButtons.at(i).m_mouseButton->setText(L"...");
			}
			else if (m_remapButtons.at(i).m_gamepadButton->checkMouseClick())
			{
				m_remapGamePad = true;
				m_remapFunction = m_remapButtons.at(i).m_function;
				m_remapButtons.at(i).m_gamepadButton->setText(L"...");
			}
		}
	}
}

void RemapUIState::draw()
{
}

void RemapUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();

	m_title->render();
	m_keyboardTitle->render();
	m_mouseTitle->render();
	m_gamePadTitle->render();

	m_backButton->render();
	m_resetButton->render();

	if (m_remapKeyboard || m_remapMouse || m_remapGamePad)
		m_inputPrompt->render();

	for (int i = 0; i < m_remapButtons.size(); i++)
	{
		m_remapButtons.at(i).m_keyboardButton->render();
		m_remapButtons.at(i).m_keyboardIcon->render();
		m_remapButtons.at(i).m_mouseButton->render();
		m_remapButtons.at(i).m_MouseIcon->render();
		m_remapButtons.at(i).m_gamepadButton->render();
		m_remapButtons.at(i).m_gamepadIcon->render();
		m_remapButtons.at(i).m_text->render();
	}

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void RemapUIState::play()
{
}

void RemapUIState::pause()
{
}

void RemapUIState::restart()
{
}
