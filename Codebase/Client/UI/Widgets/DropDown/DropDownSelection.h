#pragma once
#include "UIComponent.h"
#include "Text.h"
#include "Button.h"
#include "UIGroup.h"

class DropDownSelection : public UIComponent
{
private:
	std::shared_ptr<UIGroup> m_dropdownGroup;
	std::shared_ptr<Button> m_selectedDropDownOption;
	std::vector<std::shared_ptr<Button>> m_dropDownOptions;
	std::shared_ptr<Text> m_text;
	std::wstring m_selectedTextOption;
	float m_textDistance;
	float m_currentTextDistance;
	float m_optionWidth;
	float m_adjustment;
	bool m_renderDropDown;
	Color m_separatorColor;

	void scale() override;
	void update() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	DropDownSelection(
		GridPosition position,
		std::shared_ptr<TextFormat> descriptiveFormat,
		std::shared_ptr<TextFormat> dropDownFormat,
		std::wstring description, 
		std::wstring SelectedDropDown,
		float textDistanceToDropDown = 200.0f
	) noexcept;
	virtual ~DropDownSelection() = default;

	bool checkMouseHover();
	bool checkMouseClick();

	void changeSelectedColor(Color baseColor, Color hoverColor, Color clickColor);
	void changeOptionColor(Color baseColor, Color hoverColor, Color clickColor);

	void setSelectedOption(std::wstring text);
	void addDropDownOption(std::wstring text, std::shared_ptr<TextFormat> format);

	std::wstring getSelectedTextOption();
	bool renderingDropdown();
};

