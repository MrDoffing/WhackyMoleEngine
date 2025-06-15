#pragma once
#include "UIComponent.h"
#include "TextFormat.h"
#include "DynamicBrush.h"

// This is the text UI component.
// This class is used for creating all type of text objects.
// It is part of other widgets, but can also be used on it's own.
// For a text object to render it needs to be provided with a format.
class Text : public UIComponent 
{
private:
	DynamicBrush m_textBrush;
	std::wstring m_text;
	D2D1_RECT_F m_position;
	std::shared_ptr<TextFormat> m_textFormat;
	Microsoft::WRL::ComPtr<IDWriteTextFormat> m_format;
	Microsoft::WRL::ComPtr<IDWriteTextLayout> m_layout;
	bool m_renderTextBox;

	void scale() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
	void renderTextBox();
	bool createTextLayout();
public:
	Text(GridPosition position = GridPosition(), std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(), std::wstring text = L"Text holder") noexcept;
	virtual ~Text() = default;

	DynamicBrush& getFillBrush();

	void setText(std::wstring text);
	void setText(std::string text);
	void setColor(UINT32 hexColor, float opacity);
	void setColor(Color color);
	void setOpacity(float alpha);
	void setFormat(std::shared_ptr<TextFormat> textFormat);
	void setFontSize(float size);

	IDWriteTextLayout* getTextLayout();
	std::wstring getText() const;
	D2D1_RECT_F getPosition() const;
	float2 getPixelSize();
	void update() override;
};

// This function is used to clip the text to a maximum pixel width.
// The text will be cut off at the specified pixel width and the removed text will be returned.
std::wstring clipText(std::shared_ptr<Text>& text, float maxPixelWidth);