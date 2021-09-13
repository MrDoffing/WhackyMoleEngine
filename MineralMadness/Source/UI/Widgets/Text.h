#pragma once
#include "UIComponent.h"
#include <string>

// This is the text UI component.
// This class is used for creating all type of text objects.
// It is part of other widgets, but can also be used on it's own.
class Text : public UIComponent {
private:
	Microsoft::WRL::ComPtr<IDWriteFontCollection> m_textFont;
	Microsoft::WRL::ComPtr<IDWriteTextFormat> m_textFormat;
	UINT32 m_textColor;
	float m_textOpacity;
	D2D1_RECT_F m_textBox;
	std::wstring m_text;

	float left;
	float top;
	float right;
	float bottom;
public:
	Text() noexcept;
	virtual ~Text() = default;

	void setText(std::wstring text);
	D2D1_RECT_F getTextBox() const;
	void update();
	void render();
};

