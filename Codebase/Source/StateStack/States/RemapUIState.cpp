#include "pch.h"
#include "RemapUIState.h"
#include "Network.h"
#include "Settings.h"


void ControlEntry::draw(const D2D1::Matrix3x2F& transform)
{
	m_inputButton->render(transform);
	m_buttonIcon->render(transform);
}

ControlEntry::ControlEntry(float2 pos, GridPosition position, Controls::ControlFunction function, ConsoleType type) noexcept
{
	m_inputButton = std::make_shared<UIButton>(position);
	m_inputButton->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General, 10.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),L". . . . .");
	m_inputButton->setColor(Color(0x3e3546, 1.f), Color(0x2e222f, 1.f), UIPalette::White);
	m_inputButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_inputButton->setEdgeRoundess(5.f);
	m_inputButton->setShadowOffset(5.f);
	m_inputButton->init();
	this->addChild(m_inputButton);

	m_buttonIcon = std::make_shared<keyIcon>(pos, keyIcon::ButtonSize::MEDIUM, function, type);
	m_function = function;
	this->addChild(m_buttonIcon);
}

bool ControlEntry::newKeyBind(double dt)
{
	bool pressed = false;
	if (m_inputButton->checkMouseIntersection() && IO::mousePressed(IO::LEFT)) {
		pressed = true;
	}
	return pressed;
}

Controls::ControlFunction ControlEntry::getFunction()
{
	return m_function;
}

void ControlEntry::updateInput(double dt)
{
	m_inputButton->updateInteraction(dt);
	m_buttonIcon->updateKey();
}

void ControlEntry::updateButtonIcon()
{
	m_buttonIcon->setKey();
}

bool RemapUIState::remapKeyboard()
{
	DirectX::Keyboard::Keys key = IO::get()->checkKeyPress();
	bool remapped = false;

	if (Controls::controlReleased(Controls::PAUSE))
	{
		Controls::reMapControl(m_remapFunction, DirectX::Keyboard::Keys(-1));
		remapped = true;
	}
	else if (key != DirectX::Keyboard::Keys(-1))
	{
		// Prevent mapping to the escape key
		if (key != DirectX::Keyboard::Keys::Escape)
		{
			Controls::reMapControl(m_remapFunction, key);
			remapped = true;
		}
	}

	return remapped;
}

bool RemapUIState::remapMouse()
{
	IO::MouseButton mb = IO::get()->checkMousePress();
	bool remapped = false;

	if (Controls::controlReleased(Controls::PAUSE))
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

	if (Controls::controlReleased(Controls::PAUSE))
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

	for (int i = 0; i < m_keyboardButtons.size(); i++)
	{
		m_keyboardButtons.at(i)->updateButtonIcon();
		m_mouseButtons.at(i)->updateButtonIcon();
		m_xboxButtons.at(i)->updateButtonIcon();
		m_playstationButtons.at(i)->updateButtonIcon();
		m_switchButtons.at(i)->updateButtonIcon();
	}
}

void RemapUIState::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (LobbyCountdownStartedEvent::getEventID() == id)
		m_leaveState = true;
}

RemapUIState::RemapUIState() : StateItem("RemapUIState")
{
	EventListener::attach<LobbyCountdownStartedEvent>();

	//Create text formats
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	std::shared_ptr<TextFormat> functionTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	functionTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
	std::shared_ptr<TextFormat> promptTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 24.0f);
	std::shared_ptr<TextFormat> mainTitleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 60.0f);

	m_title = std::make_unique<Text>(GridPosition(float2(0.0f, 25.0f), float2(1000.0f, 150.0f), HorAlign::Center, VerAlign::Top), mainTitleTextFormat, L"CONTROLS");
	m_keyboardTitle = std::make_unique<Text>(GridPosition(float2(-400.0f, 150.0f), float2(1000.0f, 45.0f), HorAlign::Center, VerAlign::Top), buttonTextFormat, L"MOUSE");
	m_mouseTitle = std::make_unique<Text>(GridPosition(float2(-200.0f, 150.0f), float2(1000.0f, 45.0f), HorAlign::Center, VerAlign::Top), buttonTextFormat, L"KEYBOARD");
	m_playstationTitle = std::make_unique<Text>(GridPosition(float2(0.0f, 150.0f), float2(1000.0f, 45.0f), HorAlign::Center, VerAlign::Top), buttonTextFormat, L"XBOX");
	m_xboxTitle = std::make_unique<Text>(GridPosition(float2(200.0f, 150.0f), float2(1000.0f, 45.0f), HorAlign::Center, VerAlign::Top), buttonTextFormat, L"PLAYSTATION");
	m_switchTitle = std::make_unique<Text>(GridPosition(float2(400.0f, 150.0f), float2(1000.0f, 45.0f), HorAlign::Center, VerAlign::Top), buttonTextFormat, L"SWITCH");

	m_inputPrompt = std::make_unique<Text>(GridPosition(float2(0.0f, 80.0f), float2(1000.0f, 45.0f), HorAlign::Center, VerAlign::Top), promptTextFormat, L"TEST TEST");
	m_inputPrompt->setText(L"Waiting for input . . . Press " + Controls::getBinding(Controls::PAUSE) + L" to clear slot");
	m_inputPrompt->setVisibility(false);

	m_backButton = std::make_unique<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 45.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonTextFormat, L"BACK", 10.0f);
	m_resetButton = std::make_unique<Button>(GridPosition(GRID_X::X8, GRID_Y::Y1, 150.0f, 45.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonTextFormat, L"RESET", 10.0f);

	float2 screenSize((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	m_UIRoot = std::make_shared<UIGroup>();
	m_UIRoot->setTranslation(screenSize.x / 2.f, 0.0f);
	m_UIRoot->setIsRootParent(true);

	m_UIRoot->addChild(m_title);
	m_UIRoot->addChild(m_keyboardTitle);
	m_UIRoot->addChild(m_mouseTitle);
	m_UIRoot->addChild(m_xboxTitle);
	m_UIRoot->addChild(m_playstationTitle);
	m_UIRoot->addChild(m_switchTitle);
	m_UIRoot->addChild(m_inputPrompt);

	float2 pos;

	//To keep the list shorter and more relevant, only add functions here that should be mappable
	std::unordered_map<Controls::ControlFunction, std::wstring> keybinds = {
		{Controls::ControlFunction::JUMP, L"JUMP"},
		{Controls::ControlFunction::MOVEMENT, L"ACTIVATE MOVEMENT TOOL"},
		{Controls::ControlFunction::PRIMARY, L"PRIMARY"},
		{Controls::ControlFunction::PRIMARY_SPECIAL, L"PRIMARY SPECIAL" },
		{Controls::ControlFunction::SCANNER, L"SCANNER"},
		{Controls::ControlFunction::ACTIVATE_POWER_UP, L"ACTIVATE POWER UP"},
		{Controls::ControlFunction::INTERACT, L"INTERACT" },
		{Controls::ControlFunction::SCOREBOARD, L"SCOREBOARD"}
	};
	int row = 0;
	float rowSize = 100.0f;
	for (auto keys : keybinds)
	{
		pos = float2(-500.0f, 250.0f + (rowSize * row));
		std::shared_ptr<Text> textNode = std::make_shared<Text>(GridPosition(pos, float2(500.0f, 70.0f), HorAlign::Right, VerAlign::Center), functionTextFormat, keys.second);
		m_functions.push_back(textNode);
		m_UIRoot->addChild(textNode);

		for (size_t column = 0; column < static_cast<int>(ConsoleType::NR_OF_CONSOLES); column++)
		{
			pos = float2(-400.0f + (200.0f * column), 250.0f + (rowSize * row));
			std::shared_ptr<ControlEntry> node = std::make_shared<ControlEntry>(pos, GridPosition(float2(pos.x, pos.y + 5.0f), float2(75.0f, 20.0f), HorAlign::Center, VerAlign::Top), keys.first, static_cast<ConsoleType>(column));
			m_UIRoot->addChild(node);

			if (column == static_cast<int>(ConsoleType::KEYBOARD))
				m_keyboardButtons.push_back(node);
			else if (column == static_cast<int>(ConsoleType::MOUSE))
				m_mouseButtons.push_back(node);
			else if (column == static_cast<int>(ConsoleType::XBOX))
				m_xboxButtons.push_back(node);
			else if (column == static_cast<int>(ConsoleType::PLAYSTATION))
				m_playstationButtons.push_back(node);
			else if (column == static_cast<int>(ConsoleType::SWITCH))
				m_switchButtons.push_back(node);
		}

		row++;
	}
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

	if (Controls::controlDown(Controls::BACK) && !(m_remapKeyboard || m_remapMouse || m_remapGamePad))
		m_backButton->setGamepadDown(true);


	if (m_remapKeyboard || m_remapMouse || m_remapGamePad)
	{
		m_inputPrompt->setVisibility(true);
	}
	else
	{
		m_inputPrompt->setVisibility(false);
	}


	if (m_backButton->checkMouseClick() || Controls::controlReleased(Controls::BACK) || m_leaveState)
	{
		m_backButton->setGamepadDown(false);
		
		// If we're currently remapping, just stop the remapping instead of popping the state
		if (m_remapKeyboard || m_remapMouse || m_remapGamePad)
		{
			m_remapKeyboard = false;
			m_remapMouse = false;
			m_remapGamePad = false;
		}
		else
		{
			pop_one(false);
		}
	}
	else if (m_resetButton->checkMouseClick())
	{
		resetCurrentBindings();
	}
	else if (m_remapKeyboard && !m_backButton->checkMouseHover())
	{
		if (remapKeyboard())
		{
			m_remapKeyboard = false;
			m_keyboardButtons.at(m_remapIndex)->updateButtonIcon();
		}
	}
	else if (m_remapMouse && !m_backButton->checkMouseHover())
	{
		if (remapMouse())
		{
			m_remapMouse = false;
			m_mouseButtons.at(m_remapIndex)->updateButtonIcon();
		}
	}
	else if (m_remapGamePad && !m_backButton->checkMouseHover())
	{
		if (remapGamePad())
		{
			m_remapGamePad = false;
			m_xboxButtons.at(m_remapIndex)->updateButtonIcon();
			m_playstationButtons.at(m_remapIndex)->updateButtonIcon();
			m_switchButtons.at(m_remapIndex)->updateButtonIcon();
		}
	}
	else
	{
		for (int i = 0; i < m_keyboardButtons.size(); i++)
		{
			m_keyboardButtons.at(i)->updateInput(dt);
			m_mouseButtons.at(i)->updateInput(dt);
			m_xboxButtons.at(i)->updateInput(dt);
			m_playstationButtons.at(i)->updateInput(dt);
			m_switchButtons.at(i)->updateInput(dt);


			if (m_keyboardButtons.at(i)->newKeyBind(dt))
			{
				m_remapKeyboard = true;
				m_remapFunction = m_keyboardButtons.at(i)->getFunction();
				m_remapIndex = i;
			}
			else if (m_mouseButtons.at(i)->newKeyBind(dt))
			{
				m_remapMouse = true;
				m_remapFunction = m_mouseButtons.at(i)->getFunction();
				m_remapIndex = i;
			}
			else if (m_xboxButtons.at(i)->newKeyBind(dt))
			{
				//currently we remap xbox, switch and playstation at the same time
				m_remapGamePad = true;
				m_remapFunction = m_xboxButtons.at(i)->getFunction();
				m_remapIndex = i;
			}
			else if (m_playstationButtons.at(i)->newKeyBind(dt))
			{
				//currently we remap xbox, switch and playstation at the same time
				m_remapGamePad = true;
				m_remapFunction = m_playstationButtons.at(i)->getFunction();
				m_remapIndex = i;
			}
			else if (m_switchButtons.at(i)->newKeyBind(dt))
			{
				//currently we remap xbox, switch and playstation at the same time
				m_remapGamePad = true;
				m_remapFunction = m_switchButtons.at(i)->getFunction();
				m_remapIndex = i;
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

	m_UIRoot->render();

	m_backButton->render();
	m_resetButton->render();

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
