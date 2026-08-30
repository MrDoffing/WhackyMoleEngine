#pragma once
#include "UIComponent.h"
#include "TextFormat.h"
#include "DynamicBrush.h"


float2 measureText(const std::wstring& text, const std::wstring& fontName, float fontSize, float maxWidth = FLT_MAX);
std::wstring clipTextWidth(const std::wstring& text, const std::wstring& fontName, float fontSize, float maxPixelWidth);
std::wstring clipTextHeight(const std::wstring& text, const std::wstring& fontName, float fontSize, float maxPixelHeight);
std::wstring truncateTextWidth(const std::wstring& text, const std::wstring& fontName, float fontSize, float maxPixelWidth);

enum LineBreakFormat {
	Wrapping,
	Clipping,
	Truncating
};

// This is the text UI component.
// This class is used for creating all type of text objects.
// It is part of other widgets, but can also be used on it's own.
// For a text object to render it needs to be provided with a format.
class Text : public UIComponent 
{
private:
	DynamicBrush m_textBrush;
	std::wstring m_text;
	std::wstring m_displayText;
	float2 m_textMetrics;
	D2D1_RECT_F m_position;
	std::shared_ptr<TextFormat> m_textFormat;
	Microsoft::WRL::ComPtr<IDWriteTextFormat> m_format;
	Microsoft::WRL::ComPtr<IDWriteTextLayout> m_layout;
	LineBreakFormat m_lineBreakFormat = Wrapping;
	bool m_renderTextBox;

	void draw(const D2D1::Matrix3x2F& transform) override;
	void renderTextBox();
	void adjustLineBreakFormat();
	bool createTextLayout();
public:
	Text(UIPosition position = UIPosition(), const std::shared_ptr<TextFormat>& textFormat = std::make_shared<TextFormat>(), std::wstring text = L"Text holder") noexcept;
	virtual ~Text() = default;

	DynamicBrush& getFillBrush();

	void setText(std::wstring text);
	void setText(std::string text);
	void setColor(UINT32 hexColor, float opacity);
	void setColor(Color color);
	void setOpacity(float alpha);
	void setFormat(std::shared_ptr<TextFormat> textFormat);
	void setFontSize(float size);
	void setLineBreakFormat(LineBreakFormat format);

	float getFontSize();
	float2 getTextMetrics();

	void scaleRectToFitText();

	IDWriteTextLayout* getTextLayout();
	std::wstring getText() const;
	void refreshUI() override;
};
