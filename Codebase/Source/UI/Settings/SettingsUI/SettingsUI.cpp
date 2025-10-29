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

}

SettingsUI::SettingsUI() noexcept {
	m_root = std::make_shared<UIGroup>();
	UINode::addChild(m_root);
	m_root->setIsRootParent(true);

	m_background = std::make_shared<UIRectangle>();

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
