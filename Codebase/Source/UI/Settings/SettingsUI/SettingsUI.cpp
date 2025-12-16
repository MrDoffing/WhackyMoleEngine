#include "pch.h"
#include "SettingsUI.h"

void SettingsUI::setActiveTab(Category tab)
{

}

void SettingsUI::updateTabLogic(float dt)
{
}

void SettingsUI::updateTabGeneral(float dt)
{
}

void SettingsUI::updateTabGraphics(float dt)
{
}

void SettingsUI::updateTabSound(float dt)
{
}

void SettingsUI::updateTabUI(float dt)
{
}

void SettingsUI::updateTabKeybinds(float dt)
{
}

void SettingsUI::refreshUI()
{
	float scale = getGlobalScale();
	float2 position = m_UIPosition.getPosition();
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	m_background->setUIPosition(UIPosition(float2(0.0f, 0.0f), float2(screenSize.x * 0.75f, screenSize.y - (m_screenPadding * 2.0f * scale)), HorAlign::Left, VerAlign::Center));
	m_background->setTranslation(float2(m_screenPadding * scale, screenSize.y * 0.5f));
}

SettingsUI::SettingsUI() noexcept {
	m_root = std::make_shared<UIGroup>();
	UINode::addChild(m_root);
	m_root->setIsRootParent(true);

	m_background = std::make_shared<UIRectangle>();
	m_background->setSolidFillColor(UIPalette::PopUp::Background);
	//m_root->addChild(m_background);

	refreshUI();
}

void SettingsUI::addDropdown()
{
}

void SettingsUI::addToggle()
{
}

void SettingsUI::addFlipSelector()
{
}

void SettingsUI::addSlider()
{
}

void SettingsUI::addKeybind()
{
}

void SettingsUI::update(float dt) {

}
