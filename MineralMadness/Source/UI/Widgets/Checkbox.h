#pragma once

#include "UIComponent.h"
#include "Text.h"

// This is the checkbox class, it renders and manages the interaction with the checkbox.
// It is fully customisable.
class Checkbox : public UIComponent
{
private:
	// Base objects
	std::unique_ptr<Text> m_text;
	D2D1_RECT_F m_checkBoxPosition;
	float m_textDistanceToCheckBox;
	UINT32 m_checkBoxColor;
	float m_checkBoxOpacity;

	// Checked box
	bool m_checked;
	UINT32 m_filledBoxColor;
	float m_filledBoxOpacity;
public:
	Checkbox(D2D1_RECT_F checkBoxPosition, IDWriteTextFormat* format, std::wstring text = L"Text holder", float textDistanceTocheckBox = 200.0f) noexcept;
	virtual ~Checkbox() = default;

	bool checkMouseHover();
	bool checkMouseClick();

	void changeBaseColor(UINT32 checkBoxHexColor, float checkBoxOpacity, UINT32 textHexColor, float textOpacity);
	void changeFilledColor(UINT32 checkBoxHexColor, float checkBoxOpacity);

	D2D1_RECT_F getPosition() const;

	void update() override;
	void render() override;
};

