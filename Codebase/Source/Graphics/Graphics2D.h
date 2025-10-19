#pragma once

class Graphics2D
{
private:

public:
	static void BeginDraw();
	static void EndDraw();

	static void SetTransform(const D2D1_MATRIX_3X2_F& transform);
	static void SetTransform(const D2D1_MATRIX_3X2_F* transform);

	static void FillRectangle(const D2D1_RECT_F& rect, ID2D1Brush* brush);
	static void FillRectangle(const D2D1_RECT_F* rect, ID2D1Brush* brush);

	static void FillRoundedRectangle(
		const D2D1_ROUNDED_RECT& roundedRect,
		ID2D1Brush* brush
	);
	static void FillRoundedRectangle(
		const D2D1_ROUNDED_RECT* roundedRect,
		ID2D1Brush* brush
	);

	static void DrawRectangle(
		const D2D1_RECT_F& rect,
		ID2D1Brush* brush,
		FLOAT               strokeWidth = 1.f,
		ID2D1StrokeStyle* strokeStyle = nullptr
	);
	static void DrawRectangle(
		const D2D1_RECT_F* rect,
		ID2D1Brush* brush,
		FLOAT               strokeWidth = 1.f,
		ID2D1StrokeStyle* strokeStyle = nullptr
	);

	static void DrawRoundedRectangle(
		const D2D1_ROUNDED_RECT& roundedRect,
		ID2D1Brush* brush,
		FLOAT                     strokeWidth = 1.f,
		ID2D1StrokeStyle* strokeStyle = nullptr
	);
	static void DrawRoundedRectangle(
		const D2D1_ROUNDED_RECT* roundedRect,
		ID2D1Brush* brush,
		FLOAT                     strokeWidth = 1.f,
		ID2D1StrokeStyle* strokeStyle = nullptr
	);

	static void DrawLine(
		D2D1_POINT_2F    point0,
		D2D1_POINT_2F    point1,
		ID2D1Brush* brush,
		FLOAT            strokeWidth = 1.f,
		ID2D1StrokeStyle* strokeStyle = nullptr
	);

	static void DrawEllipse(
		const D2D1_ELLIPSE& ellipse,
		ID2D1Brush* brush,
		FLOAT                strokeWidth = 1.f,
		ID2D1StrokeStyle* strokeStyle = nullptr
	);
	static void DrawEllipse(
		const D2D1_ELLIPSE* ellipse,
		ID2D1Brush* brush,
		FLOAT                strokeWidth = 1.f,
		ID2D1StrokeStyle* strokeStyle = nullptr
	);

	static void FillEllipse(
		const D2D1_ELLIPSE& ellipse,
		ID2D1Brush* brush
	);
	static void FillEllipse(
		const D2D1_ELLIPSE* ellipse,
		ID2D1Brush* brush
	);


	static HRESULT CreateGradientStopCollection(
		const D2D1_GRADIENT_STOP* gradientStops,
		UINT32                      gradientStopsCount,
		D2D1_GAMMA                  colorInterpolationGamma,
		D2D1_EXTEND_MODE            extendMode,
		ID2D1GradientStopCollection** gradientStopCollection
	);

	static HRESULT CreateRadialGradientBrush(
		const D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES& radialGradientBrushProperties,
		ID2D1GradientStopCollection* gradientStopCollection,
		ID2D1RadialGradientBrush** radialGradientBrush
	);
	static HRESULT CreateRadialGradientBrush(
		const D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES& radialGradientBrushProperties,
		const D2D1_BRUSH_PROPERTIES& brushProperties,
		ID2D1GradientStopCollection* gradientStopCollection,
		ID2D1RadialGradientBrush** radialGradientBrush
	);
	static HRESULT CreateRadialGradientBrush(
		const D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES* radialGradientBrushProperties,
		const D2D1_BRUSH_PROPERTIES* brushProperties,
		ID2D1GradientStopCollection* gradientStopCollection,
		ID2D1RadialGradientBrush** radialGradientBrush
	);

	static HRESULT CreateLinearGradientBrush(
		const D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES& linearGradientBrushProperties,
		ID2D1GradientStopCollection* gradientStopCollection,
		ID2D1LinearGradientBrush** linearGradientBrush
	);

	static void DrawGeometry(
		ID2D1Geometry* geometry,
		ID2D1Brush* brush,
		FLOAT strokeWidth = 1.f,
		ID2D1StrokeStyle* strokeStyle = nullptr
	);

	static void FillGeometry(
		ID2D1Geometry* geometry,
		ID2D1Brush* brush,
		ID2D1Brush* opacityBrush = nullptr
	);

	static HRESULT CreateBitmap(
		D2D1_SIZE_U size,
		const void* srcData,
		UINT32 pitch,
		const D2D1_BITMAP_PROPERTIES& bitmapProperties,
		ID2D1Bitmap** bitmap
	);

	static HRESULT CreateBitmapFromWicBitmap(
		IWICBitmapSource* wicBitmapSource,
		const D2D1_BITMAP_PROPERTIES* bitmapProperties,
		ID2D1Bitmap** bitmap
	);

	static void DrawBitmap(
		ID2D1Bitmap* bitmap,
		const D2D1_RECT_F& destinationRectangle,
		FLOAT                          opacity = 1.f,
		D2D1_BITMAP_INTERPOLATION_MODE interpolationMode = D2D1_BITMAP_INTERPOLATION_MODE::D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
		const D2D1_RECT_F* sourceRectangle = nullptr
	);

	static HRESULT CreateSvgDocument(
		IStream* inputXmlStream,
		D2D1_SIZE_F      viewportSize,
		ID2D1SvgDocument** svgDocument
	);

	static void DrawSvgDocument(
		ID2D1SvgDocument* svgDocument
	);

	static void DrawTextW(
		const WCHAR* string,
		UINT32                 stringLength,
		IDWriteTextFormat* textFormat,
		const D2D1_RECT_F& layoutRect,
		ID2D1Brush* defaultFillBrush,
		D2D1_DRAW_TEXT_OPTIONS options = D2D1_DRAW_TEXT_OPTIONS::D2D1_DRAW_TEXT_OPTIONS_NONE,
		DWRITE_MEASURING_MODE  measuringMode = DWRITE_MEASURING_MODE::DWRITE_MEASURING_MODE_NATURAL
	);

	static HRESULT CreateSolidColorBrush(
		const D2D1_COLOR_F& color,
		ID2D1SolidColorBrush** solidColorBrush
	);

	static void PushLayer(
		const D2D1_LAYER_PARAMETERS1& layerParameters,
		ID2D1Layer* layer
	);

	static void PopLayer();

	static void PushAxisAlignedClip(
		const D2D1_RECT_F& clipRect,
		D2D1_ANTIALIAS_MODE antialiasMode
	);

	static void PopAxisAlignedClip();


	static HRESULT CreateStream(IWICStream** ppIWICStream);

	static HRESULT CreateFormatConverter(IWICFormatConverter** ppIFormatConverter);

	static HRESULT CreateDecoderFromFilename(
		LPCWSTR wzFilename,
		const GUID* pguidVendor,
		DWORD dwDesiredAccess,
		WICDecodeOptions metadataOptions,
		IWICBitmapDecoder** ppIDecoder
	);

};

