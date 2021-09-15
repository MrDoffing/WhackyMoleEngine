#pragma once
#include "UIComponent.h"

// This is the text UI component.
// This class is used for creating all type of text objects.
// It is part of other widgets, but can also be used on it's own.
// For now fonts are stored in the text object, but this will be moved later
class Text : public UIComponent {
private:
	Microsoft::WRL::ComPtr<IDWriteFontCollection> m_textFont;
	Microsoft::WRL::ComPtr<IDWriteTextFormat> m_textFormat;
	UINT32 m_textColor;
	float m_textOpacity;
	D2D1_RECT_F m_textBox;
	std::wstring m_text;
public:
	Text() noexcept;
	Text(D2D1_RECT_F textPosition,
		std::wstring text = L"Text holder",
		std::wstring font = L"Comic Sans",
		float size = 18.0f,
		DWRITE_TEXT_ALIGNMENT alignment = DWRITE_TEXT_ALIGNMENT_CENTER
	) noexcept;
	virtual ~Text() = default;

	void changeText(std::wstring text);
	void changeTextBox(D2D1_RECT_F position);
	void changeTextColor(UINT32 hexColor, float opacity);

	D2D1_RECT_F getTextBox() const;

	void update();
	void render();
};

