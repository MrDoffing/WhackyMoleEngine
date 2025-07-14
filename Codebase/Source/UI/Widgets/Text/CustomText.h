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

enum textStyle
{
	Victory,
	Defeat,
	Custom
};

class CustomText : public UIComponent {
private:
	DynamicBrush m_textBrush;
	DynamicBrush m_outlineBrush;

	std::wstring m_text;
	float m_outlineWidth;

	//All types of text need a format and a layout to render.
	std::shared_ptr<TextFormat> m_textFormat;
	Microsoft::WRL::ComPtr<IDWriteTextLayout> m_layout;

	//To create fancy text we need to turn the text into a pathshape.
	Microsoft::WRL::ComPtr<ID2D1PathGeometry> m_pathGeometry;
	Microsoft::WRL::ComPtr<ID2D1GeometrySink> m_geometrySink;
	Microsoft::WRL::ComPtr<ID2D1TransformedGeometry> m_transformedGeometry;
	DWRITE_GLYPH_RUN m_glyphRun;

	bool createTextLayout();
	bool createPathGeometry();
	bool createGeometrySink();
	void convertWstringToGlyph();
	bool createTransformedGeometry();
	void draw(const D2D1::Matrix3x2F& transform) override;
	void setDefeatStyle();
	void setVictoryStyle();
public:
	CustomText(GridPosition position = GridPosition(), std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(), std::wstring text = L"Text holder", textStyle style = textStyle::Custom) noexcept;
	virtual ~CustomText() = default;

	DynamicBrush& getFillBrush();
	DynamicBrush& getOutlineBrush();

	void setOutlineColor(Color color);
	void setTextFillColor(Color color);
	void setOutlineWidth(float size);
	void setText(std::wstring text);
	void init();
};



class CustomTextTest
{
public:
    CustomTextTest();
    ~CustomTextTest();

    HRESULT Initialize(HWND hwndParent);

    HWND GetHwnd() { return hwnd_; }

private:
    HRESULT CreateDeviceIndependentResources(
    );

    void DiscardDeviceIndependentResources(
    );

    HRESULT CreateDeviceResources(
    );

    void DiscardDeviceResources(
    );

    HRESULT DrawD2DContent(
    );

    HRESULT LoadResourceBitmap(
        ID2D1RenderTarget* pRT,
        IWICImagingFactory* pIWICFactory,
        PCWSTR resourceName,
        PCWSTR resourceType,
        __deref_out ID2D1Bitmap** ppBitmap
    );

    HRESULT DrawText(
    );

    void OnResize(
        UINT width,
        UINT height
    );

    static LRESULT CALLBACK WndProc(
        HWND hWnd,
        UINT message,
        WPARAM wParam,
        LPARAM lParam
    );

private:
    HWND hwnd_;

    // how much to scale a design that assumes 96-DPI pixels.
    float dpiScaleX_;
    float dpiScaleY_;

    // Direct2D
    ID2D1Factory* pD2DFactory_;
    ID2D1HwndRenderTarget* pRT_;
    ID2D1SolidColorBrush* pBlackBrush_;
    ID2D1BitmapBrush* pBitmapBrush_;

    // DirectWrite
    IDWriteFactory* pDWriteFactory_;
    IDWriteTextFormat* pTextFormat_;
    IDWriteTextLayout* pTextLayout_;
    IDWriteTextRenderer* pTextRenderer_;

    // WIC
    IWICImagingFactory* pWICFactory_;

    const wchar_t* wszText_;
    UINT32 cTextLength_;
};



class CustomTextRenderer : public IDWriteTextRenderer
{
public:
    CustomTextRenderer(
        ID2D1Factory* pD2DFactory,
        ID2D1HwndRenderTarget* pRT,
        ID2D1SolidColorBrush* pOutlineBrush,
        ID2D1BitmapBrush* pFillBrush
    );

    ~CustomTextRenderer();

    IFACEMETHOD(IsPixelSnappingDisabled)(
        __maybenull void* clientDrawingContext,
        __out BOOL* isDisabled
        );

    IFACEMETHOD(GetCurrentTransform)(
        __maybenull void* clientDrawingContext,
        __out DWRITE_MATRIX* transform
        );

    IFACEMETHOD(GetPixelsPerDip)(
        __maybenull void* clientDrawingContext,
        __out FLOAT* pixelsPerDip
        );

    IFACEMETHOD(DrawGlyphRun)(
        __maybenull void* clientDrawingContext,
        FLOAT baselineOriginX,
        FLOAT baselineOriginY,
        DWRITE_MEASURING_MODE measuringMode,
        __in DWRITE_GLYPH_RUN const* glyphRun,
        __in DWRITE_GLYPH_RUN_DESCRIPTION const* glyphRunDescription,
        IUnknown* clientDrawingEffect
        );

public:
    IFACEMETHOD(QueryInterface) (
        IID const& riid,
        void** ppvObject
        );

private:
    unsigned long cRefCount_;
    ID2D1Factory* pD2DFactory_;
    ID2D1HwndRenderTarget* pRT_;
    ID2D1SolidColorBrush* pOutlineBrush_;
    ID2D1BitmapBrush* pFillBrush_;
};

