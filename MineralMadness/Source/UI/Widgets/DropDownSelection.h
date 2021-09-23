#pragma once
#include "UIComponent.h"
#include "Button.h"
#include "Text.h"

class DropDownSelection : public UIComponent
{
private:
	std::vector<std::unique_ptr<Button>> m_dropDownOptions;
	std::unique_ptr<Button> m_selectedDropDownOption;
	std::unique_ptr<Text> m_text;
	float m_textDistanceToDropDown;
	bool m_renderDropDown;
public:
	DropDownSelection(
		D2D1_RECT_F DropDownPosition, 
		IDWriteTextFormat* descriptiveFormat, 
		IDWriteTextFormat* dropDownFormat, 
		std::wstring description, 
		std::wstring SelectedDropDown
	) noexcept;
	virtual ~DropDownSelection() = default;

	bool checkMouseHover();
	bool checkMouseClick();

	void changeBaseColor(UINT32 dropDownHexColor, float dropDownOpacity, UINT32 TextHexColor, float TextOpacity);
	void changeHoverColor(UINT32 dropDownHexColor, float dropDownOpacity, UINT32 TextHexColor, float TextOpacity);
	void changeClickColor(UINT32 dropDownHexColor, float dropDownOpacity, UINT32 TextHexColor, float TextOpacity);

	void setSelectedOption(std::wstring text);
	void addDropDownOption(std::wstring text, IDWriteTextFormat* format);

	void update() override;
	void render() override;
};

