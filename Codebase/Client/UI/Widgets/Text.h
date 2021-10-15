#pragma once
#include "UIComponent.h"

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
	float m_currentSize;
	std::wstring m_fontName;
	DWRITE_FONT_STYLE m_fontStyle;
	DWRITE_FONT_WEIGHT m_fontWeight;
	DWRITE_FONT_STRETCH m_fontStrech;
	DWRITE_TEXT_ALIGNMENT m_textAlignment;

	void fetchSystemfonts();
	void createFormat();
public:
	TextFormat(std::wstring fontName = L"Blogger Sans", float size = 18.0f) noexcept;
	virtual ~TextFormat() = default;

	void changeTextAlignment(DWRITE_TEXT_ALIGNMENT alignment);
	void changeFontStyle(DWRITE_FONT_STYLE style);
	void changeFontWeight(DWRITE_FONT_WEIGHT weight);
	void changeFontStrech(DWRITE_FONT_STRETCH strech);
	void changeFontSize(float size);
	void scaleFont(float percentage);


	IDWriteTextFormat* GetFormat();
};

// This is the text UI component.
// This class is used for creating all type of text objects.
// It is part of other widgets, but can also be used on it's own.
// For a text object to render it needs to be provided with a format.
class Text : public UIComponent 
{
private:
	std::wstring m_text;
	D2D1_RECT_F m_position;
	Color m_color;
	std::shared_ptr<TextFormat> m_textFormat;
	Microsoft::WRL::ComPtr<IDWriteTextFormat> m_format;
public:
	Text(GridPosition position = GridPosition(0.f, 0.f, 0.f, 0.f), std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(), std::wstring text = L"Text holder") noexcept;
	//Text(GridPosition position = GridPosition(0.f, 0.f, 0.f, 0.f), IDWriteTextFormat* textFormat = nullptr, std::wstring text = L"Text holder") noexcept;
	virtual ~Text() = default;

	void changeText(std::wstring text);
	void changePosition(float left, float right, float top, float bottom);
	void changeColor(UINT32 hexColor, float opacity);
	void changeFormat(std::shared_ptr<TextFormat> textFormat);
	void changeGridPositionType(GRID_POSITION_TYPE positionType);

	std::wstring getText() const;
	D2D1_RECT_F getPosition() const;

	void scale() override;
	void update() override;
	void render() override;
	void renderTextBox();
};

