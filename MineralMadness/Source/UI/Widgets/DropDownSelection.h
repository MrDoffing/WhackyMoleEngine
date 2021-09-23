#pragma once
#include "UIComponent.h"
#include "Button.h"
#include "Text.h"

class DropDownSelection : public UIComponent
{
private:
	std::vector<std::unique_ptr<Button>> m_dropDownOptions;
	std::unique_ptr<Button> m_selectedDropDownOption;
	bool m_renderDropDown;

	std::unique_ptr<Text> m_text;
	D2D1_RECT_F m_position;
public:
	DropDownSelection() noexcept;
	virtual ~DropDownSelection() = default;

	void addDropDownOption();

	void update() override;
	void render() override;
};

