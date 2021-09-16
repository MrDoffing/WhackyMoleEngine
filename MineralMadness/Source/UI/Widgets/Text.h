#pragma once
#include "UIComponent.h"

// This is the text UI component.
// This class is used for creating all type of text objects.
// It is part of other widgets, but can also be used on it's own.
// For now fonts are stored in the text object, but this will be moved later
class Text : public UIComponent 
{
private:
	std::shared_ptr<IDWriteTextFormat> m_textFormat;
	UINT32 m_textColor;
	float m_textOpacity;
	D2D1_RECT_F m_textBox;
	std::wstring m_text;
public:
	Text(D2D1_RECT_F textPosition, std::shared_ptr<IDWriteTextFormat> textFormat, std::wstring text = L"Text holder") noexcept;
	virtual ~Text() = default;

	void changeText(std::wstring text);
	void changeTextBox(D2D1_RECT_F position);
	void changeTextColor(UINT32 hexColor, float opacity);

	D2D1_RECT_F getTextBox() const;

	void update() override;
	void render() override;
};

//This is the text UI format. For the purpose of being able to reuse formats we seperated it into its own module.
//It will handle font loading, binding, and general text styling.
class TextFormat : public UIComponent {
private:
	std::shared_ptr<IDWriteFactory> m_textFactory;
	Microsoft::WRL::ComPtr<IDWriteFontCollection> m_fontCollection;
	Microsoft::WRL::ComPtr<IDWriteTextFormat> m_textFormat;

	bool fetchFont(std::wstring fontFile);
	void removeFont(std::wstring fontFile);
	std::wstring GetFontFilePath(std::wstring fontFile);
public:
	TextFormat(std::wstring fontName = L"Comic Sans", std::wstring fontFile = L"", float size = 18.0f) noexcept;
	virtual ~TextFormat() = default;

	IDWriteTextFormat* GetTextFormat();
	void ChangeTextAlignment(DWRITE_TEXT_ALIGNMENT alignment);
};

