#include "pch.h"
#include "ControlsUIState.h"
#include "Controls.h"
#include "Network.h"

ControlsUIState::ControlsUIState() : StateItem("ControlsUIState")
{
	std::wstring instructions = L"Use your Pickaxe and Bombs to destroy and collect minerals.\n\n"
		L"To navigate the caves easier, your contractor has provided you with a grappling hook and a terrain scanner, as they strongly believe in efficiency.\n\n"
		L"To keep your minerals safe, store them in one of the various carts placed out on the map. The other moles have short arms and will not be able to reach inside it.\n\n"
		L"If you encounter another mole, try to take them out with your bombs to make them drop their minerals. You can also use your pickaxe up close.\n\n"
		L"Keep a lookout for powerups. They can be found scattered across the level and contains some very useful upgrades.\n\n"
		L"First mole to deposit enough minerals or the one with highest mineral count when the time runs out wins!\n";

	// At the moment there is no easy way to translate enum to string, so currently we do not fetch the data from controller.
	// Even if manually matched the current controlers to string, we would still have the problem later if we where to do keybinds, as there is alot of keys which would have to be manually matched.
	// So for the MVP, we just have a string here.

	m_actionsString = L"Move:\n"
		L"Jump:\n"
		L"Grapple:\n"
		L"Use tool:\n"
		L"Swap tool:\n"
		L"Show tools:\n"
		L"Scan:\n"
		L"Pause:\n"
		L"Scoreboard:\n";

	m_keyboardControls = L"[W][A][S][D]\n"
		L"[Space]\n"
		L"[MMB] / [E]\n"
		L"[LMB]\n"
		L"[F] / [Scroll]\n"
		L"[F1]\n"
		L"[Q]\n"
		L"[Esc]\n"
		L"[Tab]\n";

	m_xboxController = L"[Left Stick]\n"
		L"[A]\n"
		L"[LB]\n"
		L"[RT]\n"
		L"[Y]\n"
		L"[D-Down]\n"
		L"[RS]\n"
		L"[START]\n"
		L"[D-Up]\n";

	m_playstationController = L"[Left Stick]\n"
		L"[X]\n"
		L"[L1]\n"
		L"[L2]\n"
		L"[R2]\n"
		L"[R3]\n"
		L"[SQUARE]\n"
		L"[OPTIONS]\n"
		L"[TRIANGLE]\n";

	m_nintendoController = L"[Left Stick]\n"
		L"[B]\n"
		L"[L]\n"
		L"[ZL]\n"
		L"[ZR]\n"
		L"[RS]\n"
		L"[Y]\n"
		L"[PLUS]\n"
		L"[X]\n";

	// UI
	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	m_howToPlayTitle = std::make_unique<Text>(GridPosition(GRID_X::X1, GRID_Y::YMIN, 300.0f, 30.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"How to play");
	m_controlsTitle = std::make_unique<Text>(GridPosition(GRID_X::X19, GRID_Y::YMIN, 300.0f, 30.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"Controls");
	m_iconsTitle = std::make_unique<Text>(GridPosition(GRID_X::X19, GRID_Y::Y16, 300.0f, 30.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"Scanner Icons");

	std::shared_ptr<TextFormat> dropDowTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 16.0f);
	dropDowTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_presetSelector = std::make_unique<DropDownSelection>(GridPosition(GRID_X::X19, GRID_Y::Y12, 200.0f, 30.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, dropDowTextFormat, L"", L"Keyboard", 175.0f);
	m_presetSelector->addDropDownOption(L"Xbox Controller", dropDowTextFormat);
	m_presetSelector->addDropDownOption(L"Playstation Controller", dropDowTextFormat);
	m_presetSelector->addDropDownOption(L"Nintendo Controller", dropDowTextFormat);

	m_presetSelector->changeOptionColor(Color(0x0eaf9b, 1), Color(0x0b8a8f, 1), Color(0x0b8a8f, 1));
	m_presetSelector->changeSelectedColor(Color(0x0eaf9b, 1), Color(0x0b8a8f, 1), Color(0x0b8a8f, 1));

	std::shared_ptr<TextFormat> mainTextFormatLeading = std::make_shared<TextFormat>(UIFonts::GameUI::General, 18.0f);
	std::shared_ptr<TextFormat> controllerTextFormatLeading = std::make_shared<TextFormat>(UIFonts::GameUI::General, 18.0f);
	std::shared_ptr<TextFormat> controllerTextFormatTrailing = std::make_shared<TextFormat>(UIFonts::GameUI::General, 18.0f);

	mainTextFormatLeading->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	mainTextFormatLeading->setFontWeight(DWRITE_FONT_WEIGHT_MEDIUM);
	controllerTextFormatTrailing->setTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
	controllerTextFormatTrailing->setFontWeight(DWRITE_FONT_WEIGHT_MEDIUM);
	controllerTextFormatLeading->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	controllerTextFormatLeading->setFontWeight(DWRITE_FONT_WEIGHT_MEDIUM);

	m_howToPlay = std::make_unique<Text>(GridPosition(GRID_X::X1, GRID_Y::Y12, 450.0f, 500.0f, GRID_POSITION_TYPE::CENTER), mainTextFormatLeading, instructions);
	m_controls = std::make_unique<Text>(GridPosition(GRID_X::XMAX, GRID_Y::Y12, 100.0f, 500.0f, GRID_POSITION_TYPE::CENTER), controllerTextFormatLeading, m_keyboardControls);
	m_actions = std::make_unique<Text>(GridPosition(GRID_X::X15, GRID_Y::Y12, 160.0f, 500.0f, GRID_POSITION_TYPE::CENTER), controllerTextFormatTrailing, m_actionsString);

	m_deposit = std::make_unique<Text>(GridPosition(GRID_X::X19, GRID_Y::Y18, 140.0f, 50.0f, GRID_POSITION_TYPE::CENTER), controllerTextFormatLeading, L"Deposit Station");
	m_hotspot = std::make_unique<Text>(GridPosition(GRID_X::X19, GRID_Y::YMAX, 140.0f, 50.0f, GRID_POSITION_TYPE::CENTER), controllerTextFormatLeading, L"Mineral Hotspot");
	m_deposit->setTranslation(20, 20);
	m_hotspot->setTranslation(20, 20);
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	m_backButton = std::make_unique<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 45.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonTextFormat, L"BACK", 10.0f);
	m_tutorialButton = std::make_unique<Button>(GridPosition(GRID_X::X8, GRID_Y::Y1, 250.0f, 45.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonTextFormat, L"PLAY TUTORIAL", 10.0f);

	m_backgroundBoxInfo = std::make_unique<PlainSquare>(GridPosition(GRID_X::X1, GRID_Y::Y11, 500.0f, 600.0f, GRID_POSITION_TYPE::CENTER));
	m_backgroundBoxInfo->setColor(0x374e4a);
	m_backgroundBoxInfo->setOutlineRender(true, false, false);
	m_backgroundBoxInfo->setOutlineColor(Color(0x7f708a, 1.0f));
	m_backgroundBoxInfo->setOutlineSize(4.0f);
	m_backgroundBoxInfo->setOpacity(0.85f);

	m_backgroundBoxControls = std::make_unique<PlainSquare>(GridPosition(GRID_X::X19, GRID_Y::Y6, 300.0f, 360.0f, GRID_POSITION_TYPE::CENTER));
	m_backgroundBoxControls->setColor(0x374e4a);
	m_backgroundBoxControls->setOutlineRender(true, false, false);
	m_backgroundBoxControls->setOutlineColor(Color(0x7f708a, 1.0f));
	m_backgroundBoxControls->setOutlineSize(4.0f);
	m_backgroundBoxControls->setOpacity(0.85f);

	m_backgroundBoxIcons = std::make_unique<PlainSquare>(GridPosition(GRID_X::X19, GRID_Y::Y19, 300.0f, 220.0f, GRID_POSITION_TYPE::CENTER));
	m_backgroundBoxIcons->setTranslation(0, -1);
	m_backgroundBoxIcons->setColor(0x374e4a);
	m_backgroundBoxIcons->setOutlineRender(true, false, false);
	m_backgroundBoxIcons->setOutlineColor(Color(0x7f708a, 1.0f));
	m_backgroundBoxIcons->setOutlineSize(4.0f);
	m_backgroundBoxIcons->setOpacity(0.85f);
	

	m_info1 = std::make_shared<Image>(GridPosition(GRID_X::X16, GRID_Y::Y18, 50.0f, 50.0f, GRID_POSITION_TYPE::CENTER), L"depositIcon.png");
	m_info1->setTranslation(-15, 10);
	m_info2 = std::make_shared<Image>(GridPosition(GRID_X::X16, GRID_Y::YMAX, 50.0f, 50.0f, GRID_POSITION_TYPE::CENTER), L"Mineral.png");
	m_info2->setTranslation(-15, 10);
}

void ControlsUIState::init()
{
}

void ControlsUIState::destruct()
{
}

void ControlsUIState::update(double dt)
{
	if (GP::getInstance()->gamePadPressed(GamePadButton::B))
		m_backButton->setGamepadDown(true);
	CommonMenuFoundation::update(dt);
	if (m_backButton->checkMouseClick()
		|| GP::getInstance()->gamePadReleased(GamePadButton::B))
	{
		m_backButton->setGamepadDown(false);
		pop_one(false);
	}

	m_tutorialButton->setVisibility(!Network::getInstance()->getLobbyManager().isConnectedToLobby());
	if (m_tutorialButton->checkMouseClick())
		Network::getInstance()->getLobbyManager().createLobby_Tutorial();

	if (m_presetSelector->checkMouseClick())
	{
		if (m_presetSelector->getSelectedTextOption() == L"Keyboard")
		{
			m_controls->setText(m_keyboardControls);
		}
		else if (m_presetSelector->getSelectedTextOption() == L"Xbox Controller")
		{
			m_controls->setText(m_xboxController);
		}
		else if (m_presetSelector->getSelectedTextOption() == L"Playstation Controller")
		{
			m_controls->setText(m_playstationController);
		}
		else if (m_presetSelector->getSelectedTextOption() == L"Nintendo Controller")
		{
			m_controls->setText(m_nintendoController);
		}
	}
}

void ControlsUIState::draw()
{
}

void ControlsUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();

	m_backgroundBoxInfo->render();
	m_backgroundBoxControls->render();
	m_backgroundBoxIcons->render();

	m_howToPlayTitle->render();
	m_controlsTitle->render();
	m_iconsTitle->render();
	m_howToPlay->render();
	m_backButton->render();
	m_tutorialButton->render();
	m_controls->render();
	m_actions->render();
	m_deposit->render();
	m_hotspot->render();
	m_info1->render();
	m_info2->render();

	m_presetSelector->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void ControlsUIState::play()
{
	//Change deafult to Xbox controller if using gamepad
	if (Controls::usingGamePad())
	{
		m_presetSelector->setSelectedOption(L"Xbox Controller");
		m_controls->setText(m_xboxController);
	}
}

void ControlsUIState::pause()
{
}

void ControlsUIState::restart()
{
}
