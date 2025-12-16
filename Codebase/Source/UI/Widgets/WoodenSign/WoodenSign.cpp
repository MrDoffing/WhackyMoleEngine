#include "pch.h"
#include "WoodenSign.h"
#include "Localization.h"
#include "UIEvents.h"

void WoodenSign::refreshUI()
{
	float scale = getGlobalScale();
	float2 position = m_UIPosition.getPosition();
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	m_plank->setUIPosition(UIPosition(float2(0, 0), m_plankSize * scale, HorAlign::Center, VerAlign::Center));
	m_pole->setUIPosition(UIPosition(float2(0, 0), m_poleSize * scale, HorAlign::Center, VerAlign::Center));
	m_screw->setUIPosition(UIPosition(float2(0, 0), m_screwSize * scale, HorAlign::Center, VerAlign::Center));
	m_message->setUIPosition(UIPosition(float2(0, 0), m_messageSize * scale, HorAlign::Center, VerAlign::Center));
	m_message->setFontSize(m_fontSize * scale);
	m_message->setText(Localization::getInstance().getWString(L"ui.main_menu.more_fun_with_friends"));

	m_plank->setTranslation(float2(0, -m_poleSize.y * scale * 0.15f));
	m_screw->setTranslation(float2(0, -(m_poleSize.y * scale * 0.15f)));
	m_root->setTranslation(float2(screenSize.x - (((m_plankSize.x * 0.5f) * scale) + (m_signPadding * scale)), screenSize.y - (m_poleSize.y * scale * 0.5f)));
}

WoodenSign::WoodenSign() noexcept
{
	m_root = std::make_shared<UIGroup>();
	UINode::addChild(m_root);
	m_localScale = 0.75f;

	m_plank = std::make_shared<SVGLoader>(UIPosition(), L"Sign_Plank.svg");
	m_pole = std::make_shared<SVGLoader>(UIPosition(), L"Sign_Pole.svg");
	m_screw = std::make_shared<SVGLoader>(UIPosition(), L"Sign_Screw.svg");

	m_message = std::make_shared<Text>(
		UIPosition(),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General(), 
			m_fontSize, 
			DWRITE_TEXT_ALIGNMENT_CENTER, 
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getInstance().getWString(L"ui.main_menu.more_fun_with_friends")
	);
	m_message->setColor(UIPalette::Button::Standard::Text);
	m_messageboardHit.setSound("messageboardHit");

	m_root->addChild(m_pole);
	m_pole->addChild(m_plank);
	m_pole->addChild(m_screw);
	m_plank->addChild(m_message);

	refreshUI();
	EventListener::attach<LocalizationChangedEvent>();
}

void WoodenSign::update(float dt) {
	float animationLoop = 2.f;
	m_messageAnimationTimer += dt;
	m_messageAnimationSpeed -= dt * m_messageClickAnimationSpeed;

	if (Controls::controlReleased(Controls::CONFIRM) && m_message->checkMouseIntersection()) {
		m_messageAnimationSpeed += 10.0f;
		m_messageClickAnimationSpeed += 0.75f;
		m_messageboardHit.play();
	}

	if (m_messageAnimationSpeed <= 2.0f || (IO::mouseReleased(IO::MouseButton::RIGHT) && m_message->checkMouseIntersection())) {
		m_messageAnimationSpeed = 2.0f;
		m_messageClickAnimationSpeed = 2.0f;
	}

	float animation = Map(fmod(m_messageAnimationTimer, animationLoop), 0, animationLoop, 0, 1);
	float signAnimation = animation * DirectX::XM_PI * 4.0f;// *m_messageClickAnimationSpeed;
	m_plank->setRotation(sin(signAnimation) * m_messageAnimationSpeed);
}

void WoodenSign::onEvent(const Event* e)
{
	UIComponent::onEvent(e);

	EventID id = e->getID();
	if (LocalizationChangedEvent::getEventID() == id)
	{
		refreshUI();
	}
}
