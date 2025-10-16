#pragma once
#include "UIComponent.h"
#include "UIRectangle.h"
#include "Text.h"

/*
* Fancy text, or as windows puts it "glyphs" are shapes rendered to look like text but are actually curves.
* They lose all text properties once they have been converted from the standard text, 
* so they can not be easily changed once they are created without destroying and constructing the element over and over again.
* 
* But different from the regular text class is that we can add outlines and custom render properties as it was a shape (since it actually is in this instance).
* Mostly suited for text that never changes during runtime, such as the VICTORY and DEFEAT text.
*/

//https://learn.microsoft.com/en-us/windows/win32/directwrite/how-to-add-custom-drawing-efffects-to-a-text-layout
//https://www.codeproject.com/Articles/376597/Outline-Text-With-DirectWrite
//https://www.codeproject.com/Articles/5279848/Direct2D-Tutorial-Part-4-Gradient-Brush
//https://github.com/microsoft/Windows-classic-samples/blob/main/Samples/Win7Samples/multimedia/DirectWrite/HelloWorld/CustomTextRenderer.cpp
//https://www.charlespetzold.com/blog/2014/01/Character-Formatting-Extensions-with-DirectWrite.html
//https://learn.microsoft.com/en-us/windows/win32/direct2d/id2d1geometry-getbounds

class CustomText : public UIComponent {
private:
	DynamicBrush m_textBrush;
	DynamicBrush m_outlineBrush;
	DynamicBrush m_backgroundBrush;
	DynamicBrush m_shadowBrush;

	float2 m_origin;

	//The text isn't bound by a box, only the font size and start pos
	float m_width;
	float m_hight;

	std::wstring m_text;
	float m_outlineWidth;
	float m_shadowHeight;
	float m_strikeThroughOffset;
	float m_strikeThroughWidth;
	float m_underlineWidth;

	bool m_renderOutline;
	bool m_renderUnderline;
	bool m_renderStrikeThrough;
	bool m_renderShadow;

	//All types of text need a format and a layout to render.
	std::shared_ptr<TextFormat> m_textFormat;
	Microsoft::WRL::ComPtr<IDWriteTextLayout> m_layout;

	//To create fancy text we need to turn the text into a pathshape.
	Microsoft::WRL::ComPtr<ID2D1PathGeometry> m_pathGeometry;
	Microsoft::WRL::ComPtr<ID2D1GeometrySink> m_geometrySink;
	Microsoft::WRL::ComPtr<ID2D1TransformedGeometry> m_transformedGeometry;
	Microsoft::WRL::ComPtr<ID2D1TransformedGeometry> m_transformedShadowGeometry;
	Microsoft::WRL::ComPtr<IDWriteTextRenderer> m_TextRender;

	std::shared_ptr<DWRITE_UNDERLINE> m_underline;
	std::shared_ptr<DWRITE_STRIKETHROUGH> m_strikeThrough;

	D2D1_RECT_F m_background;
	float m_backgroundHight = 50.0f;

	bool createTextLayout();
	bool createPathGeometry();
	bool createGeometrySink();
	bool createTransformedGeometry(float2 pos, ID2D1TransformedGeometry** transformedGeometry);
	float ConvertPointSizeToDIP(float points);
	void draw(const D2D1::Matrix3x2F& transform) override;
	void setDefeatStyle();
	void setVictoryStyle();

	void refreshUI() override;
public:
	enum textStyle
	{
		Victory,
		Defeat,
		Custom
	};

	CustomText(UIPosition position = UIPosition(), std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(), std::wstring text = L"Text holder", textStyle style = textStyle::Custom) noexcept;
	virtual ~CustomText() = default;

	DynamicBrush& getFillBrush();
	DynamicBrush& getOutlineBrush();
	DynamicBrush& getBackgroundBrush();
	DynamicBrush& getShadowBrush();

	float2 getTextMesurement();

	void setTextFormat(std::shared_ptr<TextFormat> format);
	void setTextFillColor(Color color);
	void setOutlineColor(Color color);
	void setOutlineWidth(float size);
	void setOutline(Color color, float size);
	void setText(std::wstring text);
	void setUnderline(float width);
	void setstrikeThrough(float width = 2.5f, float offset = 0.0f);
	void setShadowHeight(float hight);
	void renderUnderline(bool render);
	void renderStrikeThrough(bool render);
	void renderOutline(bool render);
	void renderShadow(bool render);
	void init();
};

