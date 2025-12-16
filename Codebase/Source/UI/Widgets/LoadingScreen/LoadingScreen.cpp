#include "pch.h"
#include "LoadingScreen.h"
#include "Localization.h"

void LoadingScreen::refreshUI()
{
	float scale = getGlobalScale();
	float2 position = m_UIPosition.getPosition();
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);
	m_background->setUIPosition(UIPosition(float2(0.0f, 0.0f), screenSize, HorAlign::Left, VerAlign::Top));
	m_tipsText->setUIPosition(UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.5f + (m_textOffset * scale)), m_textBoxSize * scale, HorAlign::Center, VerAlign::Center));
	m_tipsText->setTranslation(m_tipsOffset * m_tipsFadeOffset * scale, 0);
	m_tipsText->setFontSize(m_fontSize * scale);

	m_loadingBar->setUIPosition(UIPosition(float2(0.0f, 0.0f), m_loadingBarSize * scale, HorAlign::Center, VerAlign::Center));
	m_loaded->setUIPosition(UIPosition(float2(0.0f, 0.0f), float2(m_loadingBarSize.x * m_loadingPercentage, m_loadingBarSize.y) * scale, HorAlign::Center, VerAlign::Center));
	m_loadingBar->setTranslation(screenSize * 0.5f);

	m_svg_pickaxe->setUIPosition(UIPosition(float2(0.f, 0.f), m_iconSize * scale, HorAlign::Center, VerAlign::Center));
	m_svg_mineral->setUIPosition(UIPosition(float2(0.f, 0.f), m_iconSize * scale, HorAlign::Center, VerAlign::Center));

	float2 iconPosition = screenSize - (m_iconOffset * scale);
	float2 pickaxePosition = iconPosition + (m_pickaxeOffset * scale);
	float2 mineralPosition = iconPosition + (m_mineralOffset * scale);

	m_svg_pickaxe->setTranslation(pickaxePosition);
	m_svg_mineral->setTranslation(mineralPosition);

}

LoadingScreen::LoadingScreen() noexcept
{
	m_root = std::make_shared<UIGroup>();
	UINode::addChild(m_root);

	m_background = std::make_shared<UIRectangle>();
	m_background->setSolidFillColor(Color(0x000000, 1.0f));
	m_root->addChild(m_background);

	m_loadingBar = std::make_shared<UIRectangle>();
	m_loadingBar->setSolidFillColor(Color(0x000000, 1.0f));
	m_loadingBar->setSolidOutline(Color(0xFFFFFF, 1.0f), 10.0f);
	m_background->addChild(m_loadingBar);

	m_loaded = std::make_shared<UIRectangle>();
	m_loaded->setSolidFillColor(Color(0x91DB69, 1.0f));
	m_loadingBar->addChild(m_loaded);

	// Loading screen
	m_textFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General(), m_fontSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_tipsText = std::make_unique<Text>(UIPosition(), m_textFormat, Localization::getWString(L"ui.common.loading"));
	m_background->addChild(m_tipsText);


	m_svg_pickaxe = std::make_unique<SVGLoader>(UIPosition(), L"pickaxe.svg");
	m_svg_mineral = std::make_unique<SVGLoader>(UIPosition(), L"minerals.svg");
	m_background->addChild(m_svg_pickaxe);
	m_background->addChild(m_svg_mineral);
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_insectivores"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_digging"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_pets"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_miners"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_underground"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.power_ups"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.deposit_stations"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_competitive"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.global_warming"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_stress"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_mystery"));
	m_tipsText->setText(m_tipsLibrary[rand() % m_tipsLibrary.size()]);
	refreshUI();
}

void LoadingScreen::update(float dt) {
	// update loading screen
	if (isVisible())
	{
		m_loadingScreenAnimationTimer += dt;

		switch (m_tipsState) {
		case LoadingScreen::Tips_FadeIn: {
			m_tipsTimer += dt;
			m_tipsAnim = Map(m_tipsTimer, 0, m_tipsFadeTime, 0, 0.5f);
			m_tipsOpacity = 1 - abs((float)pow(m_tipsAnim * 2 - 1, 3));
			m_tipsOffset = (float)pow(m_tipsAnim * 2 - 1, 3);
			if (m_tipsTimer > m_tipsFadeTime) {
				m_tipsTimer = 0;
				m_tipsState = Tips_Visible;
			}
			break;
		}
		case LoadingScreen::Tips_Visible: {
			m_tipsOpacity = 1.f;
			m_tipsOffset = 0.f;
			bool activated = Controls::controlPressed(Controls::ControlFunction::PRIMARY) ||
				Controls::controlPressed(Controls::ControlFunction::MOVEMENT) ||
				Controls::controlPressed(Controls::ControlFunction::INTERACT) ||
				Controls::controlPressed(Controls::ControlFunction::JUMP);
			if (activated) {
				m_tipsTimer = 0;
				m_tipsState = Tips_FadeOut;
			}
			break;
		}
		case LoadingScreen::Tips_FadeOut: {
			m_tipsTimer += dt;
			m_tipsAnim = Map(m_tipsTimer, 0, m_tipsFadeTime, 0.5f, 1.f);
			m_tipsOpacity = 1 - abs((float)pow(m_tipsAnim * 2 - 1, 3));
			m_tipsOffset = (float)pow(m_tipsAnim * 2 - 1, 3);
			if (m_tipsTimer > m_tipsFadeTime) {
				m_tipsTimer = 0;
				m_tipsState = Tips_Hidden;
			}
			break;
		}
		case LoadingScreen::Tips_Hidden: {
			m_tipsTimer += dt;
			m_tipsOpacity = 0.f;
			m_tipsOffset = 0.f;
			if (m_tipsTimer > m_tipsHiddenTime) {
				m_tipsTimer = 0;
				m_tipsState = Tips_FadeIn;
				m_tipsText->setText(m_tipsLibrary[rand() % m_tipsLibrary.size()]); // pick new tip
			}
			break;
		}
		default:
			break;
		}

		m_tipsText->setOpacity(m_tipsOpacity);
		float anim = Map(fmod(m_loadingScreenAnimationTimer, m_animationLoop), 0, m_animationLoop, 0, 1);

		// icon animation
		float pickAnim = anim * DirectX::XM_PI * 1.f * m_pickaxeAnimationSpeed;
		float pickRot = -(1 - (float)pow(1 - abs(cos(pickAnim)), 6)) * 30 - 30;
		m_svg_pickaxe->setRotation(pickRot);

		float mineralAnim = Map(anim, 0.5f, 0.7f, 0, 1);
		mineralAnim = Clamp<float>(mineralAnim, 0, 1);
		float mineralRot = sin(mineralAnim * DirectX::XM_PI * 2 * 1) * 10;
		float mineralScale = Map(-sin(mineralAnim * DirectX::XM_PI * 4), -1, 1, 0.9f, 1.1f);
		m_svg_mineral->setRotation(mineralRot);
		m_svg_mineral->setScale(mineralScale);
	}
}

void LoadingScreen::setLoadingPercentage(float percentage)
{

}
