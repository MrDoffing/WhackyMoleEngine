#pragma once
#include "UIComponent.h"

#define PATH_FONTS L"\\Assets\\UI\\Fonts\\"

// This is the text UI component.
// This class is used for creating all type of text objects.
// It is part of other widgets, but can also be used on it's own.
// For a text object to render it needs to be provided with a format.
class Text : public UIComponent 
{
private:
	std::wstring m_text;
	D2D1_RECT_F m_position;
	UINT32 m_color;
	float m_opacity;
	Microsoft::WRL::ComPtr<IDWriteTextFormat> m_format;
public:
	Text(D2D1_RECT_F textPosition, IDWriteTextFormat* textFormat, std::wstring text = L"Text holder") noexcept;
	virtual ~Text() = default;

	void changeText(std::wstring text);
	void changePosition(D2D1_RECT_F position);
	void changeColor(UINT32 hexColor, float opacity);
	void changeFormat(IDWriteTextFormat* format);

	std::wstring getText() const;
	D2D1_RECT_F getPosition() const;

	void update() override;
	void render() override;
};



// This is the text UI format. For the purpose of being able to reuse formats we seperated it into its own module.
// It will handle font loading, binding, and general text styling.
// To use it togehter with the text objects call the function GetFormat();
class TextFormat 
{
private:
	Microsoft::WRL::ComPtr<IDWriteFactory> m_textFactory;
	Microsoft::WRL::ComPtr<IDWriteFontCollection> m_fontCollection;
	Microsoft::WRL::ComPtr<IDWriteTextFormat> m_textFormat;

	float m_size;
	std::wstring m_fontName;
	std::wstring m_fontFile;
	DWRITE_FONT_STYLE m_fontStyle;
	DWRITE_FONT_WEIGHT m_fontWeight;
	DWRITE_FONT_STRETCH m_fontStrech;
	DWRITE_TEXT_ALIGNMENT m_textAlignment;

	void fetchSystemfonts();
	void createFormat();

	bool fetchFont(std::wstring fontFile);
	void removeFont(std::wstring fontFile);
	std::wstring GetFontFilePath(std::wstring fontFile);
public:
	TextFormat(std::wstring fontName = L"Comic Sans MS", std::wstring fontFile = L"", float size = 18.0f) noexcept;
	virtual ~TextFormat();

	void changeTextAlignment(DWRITE_TEXT_ALIGNMENT alignment);
	void changeFontStyle(DWRITE_FONT_STYLE style);
	void changeFontWeight(DWRITE_FONT_WEIGHT weight);
	void changeFontStrech(DWRITE_FONT_STRETCH strech);
	void changeFontSize(float size);

	IDWriteTextFormat* GetFormat();
};

