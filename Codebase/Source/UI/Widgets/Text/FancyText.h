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

enum textStyle
{
	Victory,
	Defeat,
	Custom
};

class FancyText : public UIComponent {
private:
	DynamicBrush m_textBrush;
	DynamicBrush m_outlineBrush;

	std::wstring m_text;
	float m_outlineWidth;
	bool m_drawOutline;

	//All types of text need a format and a layout to render.
	std::shared_ptr<TextFormat> m_textFormat;
	Microsoft::WRL::ComPtr<IDWriteTextFormat> m_format;
	Microsoft::WRL::ComPtr<IDWriteTextLayout> m_layout;

	//To create fancy text we need to turn the text into a pathshape.
	Microsoft::WRL::ComPtr<ID2D1PathGeometry> m_pathGeometry;
	Microsoft::WRL::ComPtr<ID2D1GeometrySink> m_geometrySink;
	Microsoft::WRL::ComPtr<IDWriteFontFace3> m_fontFace;

	bool createTextLayout();
	bool createPathGeometry();
	bool createGeometrySink();
	bool createTransformedGeometry();
	bool createTextGeometry();
	void draw(const D2D1::Matrix3x2F& transform) override;
	void setDefeatStyle();
	void setVictoryStyle();
public:
	FancyText(GridPosition position = GridPosition(), std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(), std::wstring text = L"Text holder", textStyle style = textStyle::Custom) noexcept;
	virtual ~FancyText() = default;

	DynamicBrush& getFillBrush();
	DynamicBrush& getOutlineBrush();

	void setOutlineColor(Color color);
	void setTextFillColor(Color color);
	void setOutlineWidth(float size);
};

