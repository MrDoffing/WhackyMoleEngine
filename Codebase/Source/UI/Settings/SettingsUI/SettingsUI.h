#pragma once
#include "_UIWidgets.h"

class SettingsUI : public UIComponent {
public:
	enum Category {
		GENERAL,
		GRAPHICS,
		SOUND,
		UI,
		KEYBINDS,
		LENGTH
	};
private:
	const float m_screenPadding = 100.0f;
	const float2 m_backgroundSize = float2();


	std::shared_ptr<UIGroup> m_root;
	std::shared_ptr<UIRectangle> m_background;
	Category m_activeTab = Category::GENERAL;
	std::array<std::shared_ptr<UIButton>, (int)Category::LENGTH> m_tabButtons;
	std::array<std::shared_ptr<UIGroup>, (int)Category::LENGTH> m_tabContent;
	void setActiveTab(Category tab);
	void updateTabLogic(float dt);
	void updateTabGeneral(float dt);
	void updateTabGraphics(float dt);
	void updateTabSound(float dt);
	void updateTabUI(float dt);
	void updateTabKeybinds(float dt);
	void refreshUI() override;
public:
	SettingsUI() noexcept;
	virtual ~SettingsUI() = default;
	void addDropdown();
	void addToggle();
	void addFlipSelector();
	void addSlider();
	void addKeybind();

	void update(float dt);
};

