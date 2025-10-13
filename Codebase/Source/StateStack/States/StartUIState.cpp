#include "pch.h"
#include "StartUIState.h"
#include "IOHandler.h"
#include "States.h"
#include "QuickplayUIState.h"
#include "Network.h"
#include "Settings.h"
#include "Localization.h"
#include "_UIWidgets.h"
#include "ShapeLib_Mineral.h"

#define NOMINMAX
#include <windows.h>
#pragma comment(lib, "Shell32.lib")
#include <ShellAPI.h>

// Local helper: format seconds as human-readable time (e.g., 1h 2m 3s)
static std::wstring toReadableTimeW(int seconds)
{
	int hours = seconds / 3600;
	int minutes = (seconds % 3600) / 60;
	int secs = seconds % 60;
	std::wstring result;
	if (hours > 0)
		result += std::to_wstring(hours) + L"h ";
	if (minutes > 0)
		result += std::to_wstring(minutes) + L"m ";
	if (secs > 0)
		result += std::to_wstring(secs) + L"s";
	if (result.empty())
		result = L"0s";
	if (!result.empty() && result.back() == L' ')
		result.pop_back();
	return result;
}

void StartUIState::updateHover()
float StartUI::findLargestButtonWidth()
{
	float width = m_playButton->getButtonTextMetrics().x;

	if (width < m_howToPlayButton->getButtonTextMetrics().x)
		width = m_howToPlayButton->getButtonTextMetrics().x;

	if (width < m_sandboxButton->getButtonTextMetrics().x)
		width = m_sandboxButton->getButtonTextMetrics().x;

	if (width < m_settingsButton->getButtonTextMetrics().x)
		width = m_settingsButton->getButtonTextMetrics().x;

	if (width < m_creditsButton->getButtonTextMetrics().x)
		width = m_creditsButton->getButtonTextMetrics().x;

	if (width < m_exitButton->getButtonTextMetrics().x)
		width = m_exitButton->getButtonTextMetrics().x;

	return width;
}

void StartUI::refreshUI()
{
	float scale = getGlobalScale();
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);
	m_root->setTranslation(float2(screenSize.x * 0.5f, (screenSize.y * 0.5f + (m_buttonHeight + m_buttonPadding) * scale)));

	m_buttonTextFormat->setFontSize(m_buttonFontSize * scale);
	
	//Find biggest button and set all buttons to that size
	float2 buttonSize = float2(findLargestButtonWidth() + (m_buttonTextPadding * 2.0f * scale), m_buttonHeight * scale);


	float position = -((m_buttonHeight * scale * NR_OF_BUTTONS + m_buttonPadding * scale * (NR_OF_BUTTONS - 1)) * 0.5f);
	m_playButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_playButton->setTranslation(float2(0.0f, position));
	m_playButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_playButton->setShadowOffset(m_buttonShadow * scale);
	m_playButton->init();

	position = position + (m_buttonHeight + m_buttonPadding) * scale;
	m_sandboxButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_sandboxButton->setTranslation(float2(0.0f, position));
	m_sandboxButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_sandboxButton->setShadowOffset(m_buttonShadow * scale);
	m_sandboxButton->init();

	position = position + (m_buttonHeight + m_buttonPadding) * scale;
	m_howToPlayButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_howToPlayButton->setTranslation(float2(0.0f, position));
	m_howToPlayButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_howToPlayButton->setShadowOffset(m_buttonShadow * scale);
	m_howToPlayButton->init();

	position = position + (m_buttonHeight + m_buttonPadding) * scale;
	m_settingsButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_settingsButton->setTranslation(float2(0.0f, position));
	m_settingsButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_settingsButton->setShadowOffset(m_buttonShadow * scale);
	m_settingsButton->init();

	position = position + (m_buttonHeight + m_buttonPadding) * scale;
	m_creditsButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_creditsButton->setTranslation(float2(0.0f, position));
	m_creditsButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_creditsButton->setShadowOffset(m_buttonShadow * scale);
	m_creditsButton->init();

	position = position + (m_buttonHeight + m_buttonPadding) * 2.0f * scale;
	m_exitButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_exitButton->setTranslation(float2(0.0f, position));
	m_exitButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_exitButton->setShadowOffset(m_buttonShadow * scale);
	m_exitButton->init();
}

StartUI::StartUI() noexcept
{
	m_root = std::make_shared<UIGroup>();
	UINode::addChild(m_root);

	m_buttonTextFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_buttonFontSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_playButton = std::make_shared<UIButton>();
	m_playButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.start.play"));
	m_playButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_playButton->setControllerSelected(true);
	m_root->addChild(m_playButton);

	m_sandboxButton = std::make_shared<UIButton>();
	m_sandboxButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.play_mode.sandbox.title"));
	m_sandboxButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_root->addChild(m_sandboxButton);

	m_howToPlayButton = std::make_shared<UIButton>();
	m_howToPlayButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.start.how_to_play"));
	m_howToPlayButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_root->addChild(m_howToPlayButton);

	m_settingsButton = std::make_shared<UIButton>();
	m_settingsButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.common.settings"));
	m_settingsButton->setColor(UIPalette::Button::Settings::Base, UIPalette::Button::Settings::Shadow, UIPalette::Button::Settings::Text);
	m_root->addChild(m_settingsButton);

	m_creditsButton = std::make_shared<UIButton>();
	m_creditsButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.credits.title"));
	m_creditsButton->setColor(UIPalette::Button::Miscellaneous::Base, UIPalette::Button::Miscellaneous::Shadow, UIPalette::Button::Miscellaneous::Text);
	m_root->addChild(m_creditsButton);

	m_exitButton = std::make_shared<UIButton>();
	m_exitButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.common.exit"));
	m_exitButton->setColor(UIPalette::Button::Back::Base, UIPalette::Button::Back::Shadow, UIPalette::Button::Back::Text);
	m_root->addChild(m_exitButton);


	//set Hirachiry for controller navigation
	m_playButton->setNeighbour(UINode::down, m_sandboxButton);

	m_sandboxButton->setNeighbour(UINode::up, m_playButton);
	m_sandboxButton->setNeighbour(UINode::down, m_howToPlayButton);

	m_howToPlayButton->setNeighbour(UINode::up, m_sandboxButton);
	m_howToPlayButton->setNeighbour(UINode::down, m_settingsButton);

	m_settingsButton->setNeighbour(UINode::up, m_howToPlayButton);
	m_settingsButton->setNeighbour(UINode::down, m_creditsButton);

	m_creditsButton->setNeighbour(UINode::up, m_settingsButton);
	m_creditsButton->setNeighbour(UINode::down, m_exitButton);

	m_exitButton->setNeighbour(UINode::up, m_creditsButton);

	//also calls refreshUI
	refreshUI();
}

void StartUI::update(float dt) {
	m_howToPlayButton->setVisibility(!Network::getInstance()->getLobbyManager().isConnectedToMatchLobby());
	m_playButton->updateInteraction(dt);
	m_sandboxButton->updateInteraction(dt);
	m_howToPlayButton->updateInteraction(dt);
	m_settingsButton->updateInteraction(dt);
	m_creditsButton->updateInteraction(dt);
	m_exitButton->updateInteraction(dt);
}

bool StartUI::playButtonPressed()
{
	bool pressed = false;
	if (m_playButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_playButton->setPressed(true);
	}
	else if (m_playButton->isPressed() && m_playButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_playButton->setPressed(false);
	}
	return pressed;
}

bool StartUI::sandboxButtonPressed()
{
	bool pressed = false;
	if (m_sandboxButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_sandboxButton->setPressed(true);
	}
	else if (m_sandboxButton->isPressed() && m_sandboxButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_sandboxButton->setPressed(false);
	}
	return pressed;
}

bool StartUI::settingsButtonPressed()
{
	bool pressed = false;
	if (m_settingsButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_settingsButton->setPressed(true);
	}
	else if (m_settingsButton->isPressed() && m_settingsButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_settingsButton->setPressed(false);
	}
	return pressed;
}

bool StartUI::howToPlayButtonPressed()
{
	bool pressed = false;
	if (m_howToPlayButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_howToPlayButton->setPressed(true);
	}
	else if (m_howToPlayButton->isPressed() && m_howToPlayButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_howToPlayButton->setPressed(false);
	}
	return pressed;
}

bool StartUI::creditsButtonPressed()
{
	bool pressed = false;
	if (m_creditsButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_creditsButton->setPressed(true);
	}
	else if (m_creditsButton->isPressed() && m_creditsButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_creditsButton->setPressed(false);
	}
	return pressed;
}

bool StartUI::exitButtonPressed()
{
	bool pressed = false;
	if (m_exitButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_exitButton->setPressed(true);
	}
	else if (m_exitButton->isPressed() && m_exitButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_exitButton->setPressed(false);
	}
	return pressed;
}

StartUIState::StartUIState() : StateItem("StartUIState")
{
	// Create the most common formats we will use
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);
	m_root = std::make_shared<UIGroup>();
	m_root->setIsRootParent(true);


	//TEST
	UITest = std::make_unique<Image>(UIPosition(0.0f, 0.f, (float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y), L"MineralMadnessGroup1.png");
	//TEST

	std::shared_ptr<TextFormat> buttonTextFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General, 50.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	float2 buttonStartPos = float2(screenSize.x * 0.5f, (screenSize.y * 0.5f) - 175.0f);
	float buttonPadding = 30.0f;
	// cache layout metrics for shifting when matchmaking
	m_quickplayButtonSize = buttonSize;
	m_quickplayButtonPadding = buttonPadding;
	float buttonShadow = 10.0f;
	float buttonRoundness = 15.0f;
	m_leftStickinUse = false;
	m_root->setTranslation(buttonStartPos);

	//Discord logo - positioned at editor state button location
	float discordScale = 0.75f;
	float2 discordSize = float2(126.6f * discordScale, 96.0f * discordScale);
	m_discord = std::make_shared<SVGLoader>(UIPosition(float2(50, 0), discordSize, HorAlign::Left, VerAlign::Bottom), L"Discord-Symbol-White.svg");
	m_discord->setDynamicScaling(true);
	m_discord->setIsRootParent();

	float2 discordPos = float2(20.f + 40.f - (discordSize.x * 0.5f), screenSize.y - 20.f - (discordSize.y * 0.5f)); // Center within the 80x80 button
	m_discord->setTranslation(discordPos);

	//Discord button (no text) - positioned at editor state button location
	m_discordButton = std::make_unique<Button>(UIPosition(float2(50, 0), discordSize * 1.5f, HorAlign::Left, VerAlign::Bottom), buttonTextFormat, L"", 10.0f);
	m_discordButton->setTranslation(discordPos.x - (discordSize.x * 0.16f), discordPos.y + (discordSize.y * 0.16f));
	m_discordButton->setDynamicScaling(true);
	m_discordButton->setIsRootParent(true);

	m_playButton = std::make_shared<UIButton>(GridPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_playButton->setText(buttonTextFormat, Localization::getWString(L"ui.play_mode.quickplay.title"));
	m_playButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_playButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_playButton->setEdgeRoundess(buttonRoundness);
	m_playButton->setShadowOffset(buttonShadow);
	m_playButton->init();
	m_root->addChild(m_playButton);

	// Arcade button (server browser / custom games)
	m_arcadeButton = std::make_shared<UIButton>(GridPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_arcadeButton->setText(buttonTextFormat, Localization::getWString(L"ui.start.arcade"));
	m_arcadeButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_arcadeButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_arcadeButton->setEdgeRoundess(buttonRoundness);
	m_arcadeButton->setShadowOffset(buttonShadow);
	// initialize animated Y position/state for arcade row
	m_arcadeButtonY = (buttonSize.y + buttonPadding);
	m_arcadeButtonYTarget = m_arcadeButtonY;
	m_arcadeButton->setTranslation(float2(0.0f, m_arcadeButtonY));
	m_arcadeButton->init();
	m_playButton->addChild(m_arcadeButton);

	float2 sandboxButtonPosTest = float2(0.0f, buttonSize.y + buttonPadding);
	m_sandboxButton = std::make_shared<UIButton>(GridPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_sandboxButton->setText(buttonTextFormat, Localization::getWString(L"ui.play_mode.sandbox.title"));
	m_sandboxButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_sandboxButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_sandboxButton->setEdgeRoundess(buttonRoundness);
	m_sandboxButton->setShadowOffset(buttonShadow);
	m_sandboxButton->setTranslation(float2(0.0f, buttonSize.y + buttonPadding));
	m_sandboxButton->init();
	m_arcadeButton->addChild(m_sandboxButton);

	// Searching UI for quickplay
	{
		m_searchingSection = std::make_shared<UIGroup>();
		m_searchingSection->setIsRootParent();
		// Place at the vertical center of the gap between Quickplay and the next row
		m_searchingSection->setTranslation(float2(buttonStartPos.x, buttonStartPos.y + (buttonSize.y + buttonPadding * 2.5f)));
		m_searchingSection->setVisibility(false);

		m_searching_animGroup = std::make_shared<UIGroup>();
		m_searchingSection->addChild(m_searching_animGroup);
		{
			// Spinner visuals: mineral shards arranged in a circle similar to LobbyV2 color picker
			const float radius = 40.f;
			const float partScale = 32.f;
			const float radiusOffset = partScale / 3 + 36.f;
			const size_t shardCount = (size_t)ShapeLib::Mineral::ColorType::LENGTH;
			m_searchSpinnerShards.clear();
			m_searchSpinnerShards.reserve(shardCount);
			for (size_t i = 0; i < shardCount; ++i)
			{
				SearchSpinnerShard shard;
				float angle = (float)i / (float)shardCount * DirectX::XM_2PI;
				angle -= DirectX::XM_PIDIV2;
				angle += (0.5f * DirectX::XM_2PI / (float)shardCount);
				// group
				std::shared_ptr<UIGroup> shardGroup = std::make_shared<UIGroup>();
				m_searching_animGroup->addChild(shardGroup);
				shard.shardGroup = shardGroup;
				shardGroup->setTranslation(float2(cos(angle), sin(angle)) * radiusOffset);
				shardGroup->setRotation(RadianToDegree(angle + DirectX::XM_PIDIV2));
				{ // bounding box for hover animation targetting
					std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
					shardGroup->addChild(node);
					float v = 0.5f * DirectX::XM_2PI / (float)shardCount;
					node->createShape({
						float2(0, radiusOffset),
						float2(-sin(v) * (radiusOffset + partScale), -partScale),
						float2(sin(v) * (radiusOffset + partScale), -partScale),
						});
					node->setSolidFillColor(UIPalette::Transparent);
					shard.boundingBox = node;
				}
				{ // visual parts
					std::shared_ptr<UIGroup> partGroup = std::make_shared<UIGroup>();
					shard.shardGroup->addChild(partGroup);
					shard.partGroup = partGroup;
					{ // highlight
						float2 hSize = float2(100.f);
						D2D1_RECT_F rect = D2D1::RectF(-hSize.x / 2, -hSize.y / 2 + 20.f, hSize.x / 2, hSize.y / 2 + 20.f);
						std::shared_ptr<UIEllipse> node = std::make_shared<UIEllipse>(GridPosition(rect));
						partGroup->addChild(node);
						float3 mixColor;
						mixColor += ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Top).getRGB();
						mixColor += ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Left).getRGB();
						mixColor += ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Right).getRGB();
						mixColor /= 3.f;
						std::vector<D2D1_GRADIENT_STOP> gradientVec;
						for (size_t gi = 0; gi < 8; gi++)
						{
							float x = (float)gi / 7.f;
							float attenuation = exp(-3.f * x) * (1.f - x);
							gradientVec.push_back(D2D1::GradientStop(x, D2D1::ColorF(mixColor.x, mixColor.y, mixColor.z, attenuation)));
						}
						node->getFillBrush().createRadialGradient(float2((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2), float2(0.7f * hSize.x / 2, hSize.y / 2), float2(0, 0), gradientVec);
						shard.highlight = node;
					}
					{ // Top
						std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
						partGroup->addChild(node);
						node->createShape(ShapeLib::Mineral::scaleShape(ShapeLib::Mineral::partFull, partScale));
						node->setSolidFillColor(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Top));
						shard.partTop = node;
					}
					{ // Right
						std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
						partGroup->addChild(node);
						node->createShape(ShapeLib::Mineral::scaleShape(ShapeLib::Mineral::partRight, partScale));
						node->setSolidFillColor(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Right));
						shard.partRight = node;
					}
					{ // Left
						std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
						partGroup->addChild(node);
						node->createShape(ShapeLib::Mineral::scaleShape(ShapeLib::Mineral::partLeft, partScale));
						node->setSolidFillColor(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Left));
						shard.partLeft = node;
					}
				}

				m_searchSpinnerShards.push_back(shard);
			}
		}
		{
			float2 size(600, 30);
			float2 pos(0, 50 + 20);
			std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Center, VerAlign::Top), UITextFormats::CreateFormat(UIFonts::GameUI::General, 22.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_NEAR), L"");
			m_searchingSection->addChild(shape);
			m_searching_text = shape;
		}
	}

	m_howToPlayButton = std::make_shared<UIButton>(GridPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_howToPlayButton->setText(buttonTextFormat, Localization::getWString(L"ui.start.how_to_play"));
	m_howToPlayButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_howToPlayButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_howToPlayButton->setEdgeRoundess(buttonRoundness);
	m_howToPlayButton->setShadowOffset(buttonShadow);
	m_howToPlayButton->setTranslation(float2(0.0f, buttonSize.y + buttonPadding));
	m_howToPlayButton->init();
	m_sandboxButton->addChild(m_howToPlayButton);

	m_settingsButton = std::make_shared<UIButton>(GridPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_settingsButton->setText(buttonTextFormat, Localization::getWString(L"ui.common.settings"));
	m_settingsButton->setColor(UIPalette::Button::Settings::Base, UIPalette::Button::Settings::Shadow, UIPalette::Button::Settings::Text);
	m_settingsButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_settingsButton->setEdgeRoundess(buttonRoundness);
	m_settingsButton->setShadowOffset(buttonShadow);
	m_settingsButton->setTranslation(float2(0.0f, buttonSize.y + buttonPadding));
	m_settingsButton->init();
	m_howToPlayButton->addChild(m_settingsButton);

	m_creditsButton = std::make_shared<UIButton>(GridPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_creditsButton->setText(buttonTextFormat, Localization::getWString(L"ui.credits.title"));
	m_creditsButton->setColor(UIPalette::Button::Miscellaneous::Base, UIPalette::Button::Miscellaneous::Shadow, UIPalette::Button::Miscellaneous::Text);
	m_creditsButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_creditsButton->setEdgeRoundess(buttonRoundness);
	m_creditsButton->setShadowOffset(buttonShadow);
	m_creditsButton->setTranslation(float2(0.0f, buttonSize.y + buttonPadding));
	m_creditsButton->init();
	m_settingsButton->addChild(m_creditsButton);

	m_exitButton = std::make_shared<UIButton>(GridPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_exitButton->setText(buttonTextFormat, Localization::getWString(L"ui.common.exit"));
	m_exitButton->setColor(UIPalette::Button::Back::Base, UIPalette::Button::Back::Shadow, UIPalette::Button::Back::Text);
	m_exitButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_exitButton->setEdgeRoundess(buttonRoundness);
	m_exitButton->setShadowOffset(buttonShadow);
	m_exitButton->setTranslation(float2(0.0f, (buttonSize.y + buttonPadding) * 2.0f));
	m_exitButton->init();
	m_creditsButton->addChild(m_exitButton);



	// Create buttons
	//m_feedbackButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y20, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"FEEDBACK", 10.0f);

	m_feedbackPopup = std::make_unique<ConfirmationPopup>(Localization::getWString(L"ui.start.feedback_prompt"), float2(500.f, 200.f));
	m_feedbackPopup->setVisibility(false);
	m_feedbackPopup->setIsRootParent(true);

	m_mineralMadnessLogo = std::make_unique<MineralMadnessLogo>();
	m_mineralMadnessLogo->toggleMainMenuPosition(true);
	m_mineralMadnessLogo->setIsRootParent();

	m_woodenSign = std::make_unique<WoodenSign>();
	m_woodenSign->setIsRootParent();

	m_startUI = std::make_unique<StartUI>();
	m_startUI->setIsRootParent();

	m_groupMatchmakingWidget = std::make_shared<GroupMatchmakingWidget>();
	m_groupMatchmakingWidget->setIsRootParent();
	m_groupMatchmakingWidget->setBackButtonVisibility(false);


	if (!Network::getInstance()->m_steamConnected)
	{
		NotificationEvent disconnectedNotification;
		disconnectedNotification.title = Localization::getWString(L"ui.start.connection_lost_title");
		disconnectedNotification.message = Localization::getWString(L"ui.start.connection_lost");
		disconnectedNotification.type = NotificationEvent::NotificationType::Error;
		disconnectedNotification.dispatch();
	}
}

StartUIState::~StartUIState()
{

}

void StartUIState::init()
{
	CommonMenuFoundation::loadBackgroundImage(L"Background_Cave.png");
	if (Settings::getShowTutorialPrompt())
		push<TutorialUIState>();
}

void StartUIState::destruct()
{
	// Ensure matchmaking is stopped when leaving this state (e.g., quitting or navigating away)
	stopMatchmakingIfActive();
}
void StartUIState::stopMatchmakingIfActive()
{
	I_Matchmaking& matchmaker = Network::getInstance()->getLobbyManager().getMatchmaker();
	if (matchmaker.getMatchmakingState() != MatchmakingState::Idle)
		matchmaker.stopMatchmaking();
}

void StartUIState::update(float dt)
{
	CommonMenuFoundation::update(dt);

	m_mineralMadnessLogo->update(dt);
	m_woodenSign->update(dt);

	if (!m_feedbackPopup->isVisible())
	{
		if (!m_groupMatchmakingWidget->checkMouseIntersection())
		{
			m_startUI->update(dt);
		}

		m_groupMatchmakingWidget->update(dt);

		if (m_playButton->isPressed() && m_playButton->checkPlayingAnimation() == false)
		{
			m_playButton->setPressed(false);
			if (Network::getInstance()->m_steamConnected)
			{
				// Start Quickplay matchmaking directly
				I_Matchmaking& matchmaker = Network::getInstance()->getLobbyManager().getMatchmaker();
				if (matchmaker.getMatchmakingState() == MatchmakingState::Idle)
				{
					MatchmakingFilterSettings filterSettings; // set only 8-player FFA
					filterSettings.m_gamemodeFilter.reset();
					filterSettings.m_gamemodeFilter.set((size_t)GameModeType::FFA8P, true);
					matchmaker.setFilterSettings(filterSettings);
					matchmaker.startMatchmaking();
					m_searchingSection->setVisibility(true);
					m_searchAnimtimer = 0.f;
					m_playButton->updateText(Localization::getWString(L"ui.quickplay.stop_searching"));
				}
				else
				{
					matchmaker.stopMatchmaking();
					m_searchingSection->setVisibility(false);
					m_playButton->updateText(Localization::getWString(L"ui.play_mode.quickplay.title"));
				}
			}
			else
			{
				NotificationEvent disconnectedNotification;
				disconnectedNotification.title = Localization::getWString(L"ui.start.steam_not_connected_title");
				disconnectedNotification.message = Localization::getWString(L"ui.start.multiplayer_ununavailable");
				disconnectedNotification.type = NotificationEvent::NotificationType::Error;
				disconnectedNotification.dispatch();
			}
		}

		if (m_arcadeButton->isPressed() && m_arcadeButton->checkPlayingAnimation() == false)
		{
			m_arcadeButton->setPressed(false);
			if (Network::getInstance()->m_steamConnected)
			{
				// Go to play mode selection
				StateItem::push<PlayModeUIState>();
				// ensure animation hidden when leaving quickplay flow
				m_searchingSection->setVisibility(false);
				m_playButton->updateText(Localization::getWString(L"ui.play_mode.quickplay.title"));
			}
			else
			{
				NotificationEvent disconnectedNotification;
				disconnectedNotification.title = Localization::getWString(L"ui.start.steam_not_connected_title");
				disconnectedNotification.message = Localization::getWString(L"ui.start.multiplayer_ununavailable");
				disconnectedNotification.type = NotificationEvent::NotificationType::Error;
				disconnectedNotification.dispatch();
			}
		}

		if (Network::getInstance()->getLobbyManager().isReadyToDisplayLobby())
		{
			push<LobbyV2UIState>();
		}

		
		if (m_startUI->playButtonPressed()) {
			if (Network::getInstance()->m_steamConnected) {
				// For lobby
				push<PlayModeUIState>();
			}
			else
			{
				NotificationEvent disconnectedNotification;
				disconnectedNotification.title = Localization::getWString(L"ui.start.steam_not_connected_title");
				disconnectedNotification.message = Localization::getWString(L"ui.start.multiplayer_ununavailable");
				disconnectedNotification.type = NotificationEvent::NotificationType::Error;
				disconnectedNotification.dispatch();
			}
		}

		if (Network::getInstance()->getLobbyManager().isReadyToDisplayLobby())
		{
			push<LobbyV2UIState>();
		}

		if (m_startUI->sandboxButtonPressed()) {
			Network::getInstance()->getLobbyManager().createLobby_Sandbox();
		}

		if (m_startUI->howToPlayButtonPressed()) {
			push<TutorialUIState>();
			//Network::getInstance()->getLobbyManager().createLobby_Tutorial();
		}

		if (m_startUI->settingsButtonPressed()) {
			push<SettingsUIState>();
		}

		if (m_startUI->creditsButtonPressed()) {
			push<CreditsUIState>();
		}

		if (m_startUI->exitButtonPressed()) {
			if (Settings::getShowFeedbackPrompt())
				m_feedbackPopup->setVisibility(true);
			else
			{
				stopMatchmakingIfActive();
				pop_one(false);
			}
		}


		if (Network::getInstance()->getLobbyManager().isReadyToDisplayLobby())
		{
			push<LobbyV2UIState>();
		}

		if (m_discordButton->checkMouseClick())
		{
			ShellExecute(NULL, TEXT("open"), TEXT("https://discord.gg/sZZy9ty7es"), NULL, NULL, 0);
		}
	}

	// Update searching UI when in matchmaking
	{
		I_Matchmaking& matchmaker = Network::getInstance()->getLobbyManager().getMatchmaker();
		const bool inMatchmakingNow = matchmaker.getMatchmakingState() != MatchmakingState::Idle;
		if (inMatchmakingNow != m_inMatchmaking)
		{
			m_inMatchmaking = inMatchmakingNow;
			m_searchingSection->setVisibility(m_inMatchmaking);
			// animate shifting the buttons under quickplay down by one slot when matchmaking
			const float baseRow = (m_quickplayButtonSize.y + m_quickplayButtonPadding);
			if (m_inMatchmaking)
			{
				m_arcadeButtonYTarget = baseRow * 3.2f;
				m_quickplayButtonsShifted = true;
				// reset spinner animation
				m_searchSpinnerHoverT = 0.f;
			}
			else
			{
				m_arcadeButtonYTarget = baseRow;
				m_quickplayButtonsShifted = false;
				// restore default quickplay appearance
				m_playButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
				m_playButton->updateText(Localization::getWString(L"ui.play_mode.quickplay.title"));
			}
		}
		if (m_inMatchmaking)
		{
			std::wstring text = matchmaker.getMatchmakingFeedback();
			text += L"\n";
			int duration = (int)floor(matchmaker.getMatchmakingDuration());
			text += L"Time in Matchmaking: " + toReadableTimeW(duration);
			m_searching_text->setText(text);

			m_searchAnimtimer += dt;
			// keep internal color/hover animation only (no group rotation)

			// Quickplay button behavior while searching
			const bool hovered = m_playButton->isHovered();
			if (hovered)
			{
				// Hovering: revert to original yellow and show Stop searching
				m_playButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
				m_playButton->updateText(Localization::getWString(L"ui.quickplay.stop_searching"));
			}
			else
			{
				// Not hovered
				m_playButton->setColor(Color(0x4CAF50, 1.0f), Color(0x2E7D32, 1.0f), UIPalette::V2::White);
				m_playButton->updateText(Localization::getInstance().getWString(L"ui.quickplay.searching"));
			}
		}
		else if (m_quickplayButtonsShifted)
		{
			// Safety: ensure layout restored if matchmaking stopped this frame without state change catching
			const float baseRow = (m_quickplayButtonSize.y + m_quickplayButtonPadding);
			m_arcadeButtonYTarget = baseRow;
			m_quickplayButtonsShifted = false;
			m_playButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
			m_playButton->updateText(Localization::getWString(L"ui.play_mode.quickplay.title"));
		}

		// Animate arcade button row towards target Y every frame for smooth movement
		{
			float desired = m_arcadeButtonYTarget;
			m_arcadeButtonY = SmoothInterpolate(m_arcadeButtonY, desired, 8.f, dt);
			m_arcadeButton->setTranslation(float2(0.0f, m_arcadeButtonY));
		}

		// Update spinner behaviour to mimic lobby color picker hover around circle
		if (m_searchingSection && m_searchingSection->isVisible())
		{
			const size_t shardCount = m_searchSpinnerShards.size();
			if (shardCount > 0)
			{
				// advance hover t around circle
				m_searchSpinnerHoverT += dt * 1.5f; // rotation speed
				if (m_searchSpinnerHoverT > 1.f) m_searchSpinnerHoverT -= 1.f;
				const float activeIndexF = m_searchSpinnerHoverT * shardCount;

				for (size_t i = 0; i < shardCount; ++i)
				{
					SearchSpinnerShard& shard = m_searchSpinnerShards[i];
					// compute proximity to active hover index for soft selection
					float dist = fabsf((float)i - activeIndexF);
					// wrap-around distance on ring
					dist = (std::min)(dist, (float)shardCount - dist);
					bool isHovered = dist < 0.5f;

					// movement similar to lobby: lift when hovered/active
					const float desiredPos = isHovered ? (-2 * 60.f / 3 - 15.f) * 0.5f : 0.f; // scaled down
					shard.vel += (desiredPos - shard.pos) * dt * 250.f;
					shard.pos += shard.vel * dt;
					shard.vel = SmoothInterpolate(shard.vel, 0.f, 6.f, dt);
					if (shard.pos > 0.f) { shard.pos = 0.f; shard.vel = 0.f; }
					shard.partGroup->setScale(Saturate(Map(shard.pos, (-2 * 60.f / 3 - 15.f) * 0.5f, 0, 1.f, 0.8f)));
					shard.partGroup->setTranslation(shard.partGroup->getTranslation().x, shard.pos);

					// highlight fade
					shard.highlightOpacity = SmoothInterpolate(shard.highlightOpacity, isHovered ? 1.f : 0.f, 4.f, dt);
					shard.highlight->getFillBrush().setOpacity(shard.highlightOpacity);

					// brighten parts slightly when hovered
					float3 topCol = Lerp(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Top).getRGB(), float3::One, shard.highlightOpacity * 0.3f);
					shard.partTop->setSolidFillColor(Color(topCol, 1.f));
					float3 rightCol = Lerp(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Right).getRGB(), float3::One, shard.highlightOpacity * 0.3f);
					shard.partRight->setSolidFillColor(Color(rightCol, 1.f));
					float3 leftCol = Lerp(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Left).getRGB(), float3::One, shard.highlightOpacity * 0.3f);
					shard.partLeft->setSolidFillColor(Color(leftCol, 1.f));
				}
			}
		}
	}

	// On disconnect, show disconnect popup
	//if (/* is disconnected */) {
	//	disconnectedPopup->setText(L"Connection to server was lost.");
	//	disconnectedPopup->setTimeVisiable(3.0f);
	//}

	if (m_feedbackPopup->isYesButtonPressed())
	{
		ShellExecute(NULL, TEXT("open"), TEXT("https://bit.ly/WMSFEEDBACK"), NULL, NULL, 0);
		Settings::setShowFeedbackPrompt(false);
		Settings::saveAllSettingsJson();
		pop_one(false);
	}
	else if (m_feedbackPopup->isNoButtonPressed())
	{
		pop_one(false);
	}

	m_feedbackPopup->updateButtons(dt);
}

void StartUIState::draw()
{

}

void StartUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();

	m_mineralMadnessLogo->render();
	m_woodenSign->render();

	//Buttons
	m_root->render();
	m_startUI->render();

	//TEST
	//UITest->render();

#if DEV_MODE
	//m_testingStateButton->render();
	//m_editorStateButton->render();
#endif
	m_discordButton->render();
	m_discord->render();

	m_groupMatchmakingWidget->render();

	// Render quickplay searching UI if visible
	if (m_searchingSection)
		m_searchingSection->render();

	m_feedbackPopup->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void StartUIState::play()
{
	stopMatchmakingIfActive();
}

void StartUIState::pause()
{}

void StartUIState::restart()
{}
