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
{
	//We technically only need to set the negihbouring buttons to false, not all of them
	if (m_selectedButton == 0)
	{
		m_playButton->setHover(true);
		m_sandboxButton->setHover(false);
		m_howToPlayButton->setHover(false);
		m_settingsButton->setHover(false);
		m_creditsButton->setHover(false);
		m_exitButton->setHover(false);
	}
	else if (m_selectedButton == 1)
	{
		m_playButton->setHover(false);
		m_sandboxButton->setHover(true);
		m_howToPlayButton->setHover(false);
		m_settingsButton->setHover(false);
		m_creditsButton->setHover(false);
		m_exitButton->setHover(false);
	}
	else if (m_selectedButton == 2)
	{
		m_playButton->setHover(false);
		m_sandboxButton->setHover(false);
		m_howToPlayButton->setHover(true);
		m_settingsButton->setHover(false);
		m_creditsButton->setHover(false);
		m_exitButton->setHover(false);
	}
	else if (m_selectedButton == 3)
	{
		m_playButton->setHover(false);
		m_sandboxButton->setHover(false);
		m_howToPlayButton->setHover(false);
		m_settingsButton->setHover(true);
		m_creditsButton->setHover(false);
		m_exitButton->setHover(false);
	}
	else if (m_selectedButton == 4)
	{
		m_playButton->setHover(false);
		m_sandboxButton->setHover(false);
		m_howToPlayButton->setHover(false);
		m_settingsButton->setHover(false);
		m_creditsButton->setHover(true);
		m_exitButton->setHover(false);
	}
	else if (m_selectedButton == 5)
	{
		m_playButton->setHover(false);
		m_sandboxButton->setHover(false);
		m_howToPlayButton->setHover(false);
		m_settingsButton->setHover(false);
		m_creditsButton->setHover(false);
		m_exitButton->setHover(true);
	}
}

void StartUIState::updateTitleAnimation(float dt)
{
	// Update animation of the objects
	m_titleAnimationTimer += dt;
	float animationLoop = 2.f;
	float animationSpeed = 1.0f;
	float animation = Map(fmod(m_titleAnimationTimer, animationLoop), 0, animationLoop, 0, 1);

	// Set title animation
	float titleAnimation = animation * DirectX::XM_PI * 2.0f * animationSpeed;
	m_mineralMadness->setRotation(sin(titleAnimation) * 0.5f);

	// Set fuse animation
	int fuseAnimation = int(animation * 90.0f) % 360;
	m_fuse->setRotation((float)fuseAnimation);

	// Set sparkle animations
	float sparkleAnimation = animation * DirectX::XM_PI * 2.0f * animationSpeed;
	m_sparkleBomb->setRotation(-sin(sparkleAnimation) * 30.0f);
	m_sparkleM->setRotation(sin(sparkleAnimation) * 30.0f);
	m_sparkleE->setRotation(-sin(sparkleAnimation) * 30.0f);
}

void StartUIState::updateMessageboardAnimation(float dt)
{
	float animationLoop = 2.f;
	m_messageAnimationTimer += dt;
	m_messageAnimationSpeed -= dt * m_messageClickAnimationSpeed;

	if (Controls::controlReleased(Controls::CONFIRM) && m_message->checkMouseIntersection())
	{
		m_messageAnimationSpeed += 10.0f;
		m_messageClickAnimationSpeed += 0.75f;
		m_messageboardHit.play();
	}

	if (m_messageAnimationSpeed <= 2.0f || (IO::mouseReleased(IO::MouseButton::RIGHT) && m_message->checkMouseIntersection()))
	{
		m_messageAnimationSpeed = 2.0f;
		m_messageClickAnimationSpeed = 2.0f;
	}

	float animation = Map(fmod(m_messageAnimationTimer, animationLoop), 0, animationLoop, 0, 1);
	float signAnimation = animation * DirectX::XM_PI * 4.0f;// *m_messageClickAnimationSpeed;
	m_plank->setRotation(sin(signAnimation) * m_messageAnimationSpeed);
}

StartUIState::StartUIState() : StateItem("StartUIState")
{
	// Create the most common formats we will use
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);
	m_root = std::make_shared<UIGroup>();
	m_root->setIsRootParent(true);


	float scale = 0.8f;
	float logoPadding = 50.0f;
	float2 logoSize = float2(836.0f, 300.0f) * scale;
	//float2 logoPos = float2(screenSize.x * 0.5f, (logoSize.y * 0.5f) + logoPadding);

	//float2 logoPos(screenSize / 2 + float2(0, -screenSize.y / 3.5));

	m_mineralMadness = std::make_shared<SVGLoader>(GridPosition(float2(0, 0), logoSize, HorAlign::Center, VerAlign::Center), L"MineralMadness.svg");
	m_root->addChild(m_mineralMadness);
	//m_mineralMadness->setIsRootParent();

	m_fuse = std::make_shared<SVGLoader>(GridPosition(float2(0, 0), float2(44.0f, 44.0f), HorAlign::Center, VerAlign::Center), L"Fuse.svg");
	m_fuse->setTranslation(logoSize * 0.5f * float2(0.85f, -0.70f));
	m_sparkleBomb = std::make_shared<SVGLoader>(GridPosition(float2(0, 0), float2(51.0f, 51.0f) * scale * 0.5f, HorAlign::Center, VerAlign::Center), L"Sparkle.svg");
	m_sparkleBomb->setTranslation(logoSize * 0.5f * float2(0.50f, -0.70f));
	m_sparkleM = std::make_shared<SVGLoader>(GridPosition(float2(0, 0), float2(51.0f, 51.0f) * scale * 0.75f, HorAlign::Center, VerAlign::Center), L"Sparkle.svg");
	m_sparkleM->setTranslation(logoSize * 0.5f * float2(0.25f, 0.92f));
	m_sparkleE = std::make_shared<SVGLoader>(GridPosition(float2(0, 0), float2(51.0f, 51.0f) * scale * 0.65f, HorAlign::Center, VerAlign::Center), L"Sparkle.svg");
	m_sparkleE->setTranslation(logoSize * 0.5f * float2(-0.925f, -0.84f));

	m_mineralMadness->addChild(m_fuse);
	m_mineralMadness->addChild(m_sparkleBomb);
	m_mineralMadness->addChild(m_sparkleM);
	m_mineralMadness->addChild(m_sparkleE);

	float2 logoPos = float2(0.0f - logoPadding * 0.5f, -(logoSize.y * 0.5f) - logoPadding);
	m_mineralMadness->setTranslation(logoPos);

	//TEST
	UITest = std::make_unique<Image>(GridPosition(0.0f, 0.f, (float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y), L"MineralMadnessUIScoreboard.png");
	//TEST

	std::shared_ptr<TextFormat> buttonTextFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General, 50.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	float2 buttonSize = float2(445.0f, 60.0f);
	float2 buttonStartPos = float2(screenSize.x * 0.5f, (screenSize.y * 0.5f) - 175.0f);
	float buttonPadding = 30.0f;
	// cache layout metrics for shifting when matchmaking
	m_quickplayButtonSize = buttonSize;
	m_quickplayButtonPadding = buttonPadding;
	float buttonShadow = 10.0f;
	float buttonRoundness = 15.0f;
	m_leftStickinUse = false;
	m_root->setTranslation(buttonStartPos);

	//Messageboard
	float messageboardSize = 0.75f;
	float2 plankSize = float2(503.0f, 160.4f) * messageboardSize;
	float2 poleSize = float2(69.6f, 333.4f) * messageboardSize;
	float2 screwSize = float2(20.2f, 20.2f) * messageboardSize;
	float messagePadding = 30.0f * messageboardSize;
	float2 messageSize = float2(plankSize.x - messagePadding, plankSize.y - messagePadding) * messageboardSize;
	m_plank = std::make_shared<SVGLoader>(GridPosition(float2(0, 0), plankSize, HorAlign::Center, VerAlign::Center), L"Sign_Plank.svg");
	m_pole = std::make_shared<SVGLoader>(GridPosition(float2(0, 0), poleSize, HorAlign::Center, VerAlign::Center), L"Sign_Pole.svg");
	m_screw = std::make_shared<SVGLoader>(GridPosition(float2(0, 0), screwSize, HorAlign::Center, VerAlign::Center), L"Sign_Screw.svg");
	m_message = std::make_shared<Text>(
		GridPosition(float2(0, 0), messageSize, HorAlign::Center, VerAlign::Center),
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 50.0f * messageboardSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getInstance().getWString(L"ui.start.messageBoard")
	);
	m_message->setText(Localization::getInstance().getWString(L"ui.main_menu.more_fun_with_friends"));
	m_message->setColor(UIPalette::Button::Standard::Text);
	m_messageboardHit.setSound("messageboardHit");

	m_pole->setIsRootParent();
	m_pole->addChild(m_plank);
	m_pole->addChild(m_screw);
	m_plank->addChild(m_message);
	m_plank->setTranslation(float2(0, -poleSize.y * 0.15f));
	m_screw->setTranslation(float2(0, -(poleSize.y * 0.15f)));// -(plankSize.y * 0.37f)));
	m_pole->setTranslation(float2(screenSize.x * 0.88f, screenSize.y - (poleSize.y * 0.5f)));

	//Discord logo - positioned at editor state button location
	float discordScale = 0.75f;
	float2 discordSize = float2(126.6f * discordScale, 96.0f * discordScale);
	m_discord = std::make_shared<SVGLoader>(GridPosition(float2(50, 0), discordSize, HorAlign::Left, VerAlign::Bottom), L"Discord-Symbol-White.svg");
	m_discord->setIsRootParent();

	float2 discordPos = float2(20.f + 40.f - (discordSize.x * 0.5f), screenSize.y - 20.f - (discordSize.y * 0.5f)); // Center within the 80x80 button
	m_discord->setTranslation(discordPos);

	//Discord button (no text) - positioned at editor state button location
	m_discordButton = std::make_unique<Button>(GridPosition(float2(50, 0), discordSize * 1.5f, HorAlign::Left, VerAlign::Bottom), buttonTextFormat, L"", 10.0f);
	m_discordButton->setTranslation(discordPos.x - (discordSize.x * 0.16f), discordPos.y + (discordSize.y * 0.16f));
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
	m_arcadeButton->setText(buttonTextFormat, Localization::getWString(L"ui.start.play_modes"));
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

	m_groupMatchmakingWidget = std::make_shared<GroupMatchmakingWidget>(GridPosition());
	m_groupMatchmakingWidget->setTranslation(screenSize.x - 150.0f, screenSize.y - 50.f);
	m_groupMatchmakingWidget->setIsRootParent();



#if DEV_MODE
	//m_testingStateButton = std::make_unique<Button>(GridPosition(float2::Zero, float2(300.0f, 45.0f), HorAlign::Center, VerAlign::Bottom), buttonTextFormat, L"Testing state", 10.0f);
	//m_testingStateButton->setTranslation(screenSize.x * 0.5f, screenSize.y - 20.f);
	//m_testingStateButton->setIsRootParent(true);
	//m_editorStateButton = std::make_unique<Button>(GridPosition(float2::Zero, float2(300, 45), HorAlign::Left, VerAlign::Bottom), buttonTextFormat, L"Editor state", 10.0f);
	//m_editorStateButton->setTranslation(20.f, screenSize.y - 20.f);
	//m_editorStateButton->setIsRootParent(true);
#endif

	std::shared_ptr<TextFormat> dropDownTitleFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 24.0f);
	dropDownTitleFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
	std::shared_ptr<TextFormat> dropDownBodyFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 18.0f);
	dropDownBodyFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);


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

	//updates animation and hover
	updateTitleAnimation(dt);
	updateMessageboardAnimation(dt);

	//if (Controls::controlPressed(Controls::PAUSE))

	if (!m_feedbackPopup->isVisible())
	{
		if (!m_groupMatchmakingWidget->checkMouseIntersection())
		{
			m_playButton->updateInteraction(dt);
			m_arcadeButton->updateInteraction(dt);
			m_sandboxButton->updateInteraction(dt);
			m_howToPlayButton->updateInteraction(dt);
			m_settingsButton->updateInteraction(dt);
			m_creditsButton->updateInteraction(dt);
			m_exitButton->updateInteraction(dt);
		}

		m_groupMatchmakingWidget->update(dt);

		if (Controls::usingGamePad())
		{
			if (m_selectedButton == -1)
			{
				m_selectedButton = 0;
				updateHover();
			}
			if (GP::getInstance()->leftStickY() == 0.0f)
			{
				m_leftStickinUse = false;
			}
			if (Controls::controlPressed(Controls::DOWN) || (GP::getInstance()->leftStickY() < -0.5f && m_leftStickinUse == false))
			{
				m_leftStickinUse = true;
				m_selectedButton = min(m_selectedButton + 1, 5);
				updateHover();
			}
			if (Controls::controlPressed(Controls::UP) || (GP::getInstance()->leftStickY() > 0.5f && m_leftStickinUse == false))
			{
				m_leftStickinUse = true;
				m_selectedButton = max(m_selectedButton - 1, 0);
				updateHover();
			}
			if (GP::getInstance()->leftStickY() == 0.0f)
			{

			}
		}
		else
		{

		}

		//check if pressed
		if (m_playButton->isHovered() && Controls::controlReleased(Controls::CONFIRM))
		{
			m_playButton->setPressed(true);
		}
		if (m_arcadeButton->isHovered() && Controls::controlReleased(Controls::CONFIRM))
		{
			m_arcadeButton->setPressed(true);
		}

		if (m_sandboxButton->isHovered() && Controls::controlReleased(Controls::CONFIRM))
		{
			m_sandboxButton->setPressed(true);
		}

		if (m_howToPlayButton->isHovered() && Controls::controlReleased(Controls::CONFIRM))
		{
			m_howToPlayButton->setPressed(true);
		}

		if (m_settingsButton->isHovered() && Controls::controlReleased(Controls::CONFIRM))
		{
			m_settingsButton->setPressed(true);
		}

		if (m_creditsButton->isHovered() && Controls::controlReleased(Controls::CONFIRM))
		{
			m_creditsButton->setPressed(true);
		}

		if (m_exitButton->isHovered() && Controls::controlReleased(Controls::CONFIRM))
		{
			m_exitButton->setPressed(true);
		}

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

		if (m_sandboxButton->isPressed())
		{
			m_sandboxButton->setPressed(false);
			m_loadSandbox = true;
		}

		if (m_howToPlayButton->isPressed())
		{
			m_howToPlayButton->setPressed(false);
			push<ControlsUIState>();
		}

		if (m_settingsButton->isPressed() && m_settingsButton->checkPlayingAnimation() == false)
		{
			m_settingsButton->setPressed(false);
			push<SettingsUIState>();
		}

		if (m_creditsButton->isPressed())
		{
			m_creditsButton->setPressed(false);
			push<CreditsUIState>();
		}

		if (m_exitButton->isPressed())
		{
			m_exitButton->setPressed(false);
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

		if (m_loadSandbox)
		{
			m_loadSandbox = false;
			Network::getInstance()->getLobbyManager().createLobby_Sandbox();
		}

		/*if (m_feedbackButton->checkMouseClick())
		{
		ShellExecute(NULL, TEXT("open"), TEXT("https://forms.gle/1uMeBqQqf6uZNJTM7"), NULL, NULL, 0);
		}*/

#if DEV_MODE
		//if (m_testingStateButton->checkMouseClick())
		//{
		//	push<TestingState>();
		//}
		//if (m_editorStateButton->checkMouseClick())
		//{
		//	StartEditorEvent event;
		//	event.dispatch();
		//}
#endif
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
			text += Localization::getWString(L"ui.quickplay.time") + L" " + toReadableTimeW(duration);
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

	/*if (m_tutorialPopup->isYesButtonPressed())
	{
		Network::getInstance()->getLobbyManager().createLobby_Tutorial();
	}
	else if (m_tutorialPopup->isNoButtonPressed())
	{
		m_tutorialPopup->setVisibility(false);
		Settings::setShowTutorialPrompt(false);
		Settings::saveAllSettingsJson();
	}*/
	//if (Settings::getShowTutorialPrompt())
	//	Network::getInstance()->getLobbyManager().createLobby_Tutorial();

	m_feedbackPopup->updateButtons(dt);
}

void StartUIState::draw()
{

}

void StartUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();

	//m_mineralMadness->render();

	//Buttons
	m_root->render();

	m_pole->render();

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
