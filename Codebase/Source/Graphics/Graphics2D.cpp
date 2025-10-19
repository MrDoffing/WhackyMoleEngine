#include "pch.h"
#include "Graphics2D.h"
#include "Graphics.h"

void Graphics2D::BeginDraw()
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->BeginDraw();
	Graphics::unlockDC();
}

void Graphics2D::EndDraw()
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->EndDraw();
	Graphics::unlockDC();
}

void Graphics2D::SetTransform(const D2D1_MATRIX_3X2_F& transform)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->SetTransform(transform);
	Graphics::unlockDC();
}

void Graphics2D::SetTransform(const D2D1_MATRIX_3X2_F* transform)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->SetTransform(transform);
	Graphics::unlockDC();
}

void Graphics2D::FillRectangle(const D2D1_RECT_F& rect, ID2D1Brush* brush)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(rect, brush);
	Graphics::unlockDC();
}

void Graphics2D::FillRectangle(const D2D1_RECT_F* rect, ID2D1Brush* brush)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(rect, brush);
	Graphics::unlockDC();
}

void Graphics2D::DrawRectangle(const D2D1_RECT_F& rect, ID2D1Brush* brush, FLOAT strokeWidth, ID2D1StrokeStyle* strokeStyle)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->DrawRectangle(rect, brush, strokeWidth, strokeStyle);
	Graphics::unlockDC();
}

void Graphics2D::DrawRectangle(const D2D1_RECT_F* rect, ID2D1Brush* brush, FLOAT strokeWidth, ID2D1StrokeStyle* strokeStyle)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->DrawRectangle(rect, brush, strokeWidth, strokeStyle);
	Graphics::unlockDC();
}

void Graphics2D::DrawRoundedRectangle(const D2D1_ROUNDED_RECT& roundedRect, ID2D1Brush* brush, FLOAT strokeWidth, ID2D1StrokeStyle* strokeStyle)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->DrawRoundedRectangle(roundedRect, brush, strokeWidth, strokeStyle);
	Graphics::unlockDC();
}

void Graphics2D::DrawRoundedRectangle(const D2D1_ROUNDED_RECT* roundedRect, ID2D1Brush* brush, FLOAT strokeWidth, ID2D1StrokeStyle* strokeStyle)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->DrawRoundedRectangle(roundedRect, brush, strokeWidth, strokeStyle);
	Graphics::unlockDC();
}

void Graphics2D::FillRoundedRectangle(const D2D1_ROUNDED_RECT& roundedRect, ID2D1Brush* brush)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->FillRoundedRectangle(roundedRect, brush);
	Graphics::unlockDC();
}

void Graphics2D::FillRoundedRectangle(const D2D1_ROUNDED_RECT* roundedRect, ID2D1Brush* brush)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->FillRoundedRectangle(roundedRect, brush);
	Graphics::unlockDC();
}

void Graphics2D::DrawLine(D2D1_POINT_2F point0, D2D1_POINT_2F point1, ID2D1Brush* brush, FLOAT strokeWidth, ID2D1StrokeStyle* strokeStyle)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->DrawLine(point0, point1, brush, strokeWidth, strokeStyle);
	Graphics::unlockDC();
}

void Graphics2D::DrawEllipse(const D2D1_ELLIPSE& ellipse, ID2D1Brush* brush, FLOAT strokeWidth, ID2D1StrokeStyle* strokeStyle)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->DrawEllipse(ellipse, brush, strokeWidth, strokeStyle);
	Graphics::unlockDC();
}

void Graphics2D::DrawEllipse(const D2D1_ELLIPSE* ellipse, ID2D1Brush* brush, FLOAT strokeWidth, ID2D1StrokeStyle* strokeStyle)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->DrawEllipse(ellipse, brush, strokeWidth, strokeStyle);
	Graphics::unlockDC();
}

void Graphics2D::FillEllipse(const D2D1_ELLIPSE& ellipse, ID2D1Brush* brush)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->FillEllipse(ellipse, brush);
	Graphics::unlockDC();
}

void Graphics2D::FillEllipse(const D2D1_ELLIPSE* ellipse, ID2D1Brush* brush)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->FillEllipse(ellipse, brush);
	Graphics::unlockDC();
}

HRESULT Graphics2D::CreateGradientStopCollection(const D2D1_GRADIENT_STOP* gradientStops, UINT32 gradientStopsCount, D2D1_GAMMA colorInterpolationGamma, D2D1_EXTEND_MODE extendMode, ID2D1GradientStopCollection** gradientStopCollection)
{
	Graphics::lockDC();
	auto ret = Graphics::getInstance()->get2DdeviceContext()->CreateGradientStopCollection(gradientStops, gradientStopsCount, colorInterpolationGamma, extendMode, gradientStopCollection);
	Graphics::unlockDC();
	return ret;
}

HRESULT Graphics2D::CreateRadialGradientBrush(const D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES& radialGradientBrushProperties, ID2D1GradientStopCollection* gradientStopCollection, ID2D1RadialGradientBrush** radialGradientBrush)
{
	Graphics::lockDC();
	auto ret = Graphics::getInstance()->get2DdeviceContext()->CreateRadialGradientBrush(radialGradientBrushProperties, gradientStopCollection, radialGradientBrush);
	Graphics::unlockDC();
	return ret;
}

HRESULT Graphics2D::CreateRadialGradientBrush(const D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES& radialGradientBrushProperties, const D2D1_BRUSH_PROPERTIES& brushProperties, ID2D1GradientStopCollection* gradientStopCollection, ID2D1RadialGradientBrush** radialGradientBrush)
{
	Graphics::lockDC();
	auto ret = Graphics::getInstance()->get2DdeviceContext()->CreateRadialGradientBrush(radialGradientBrushProperties, brushProperties, gradientStopCollection, radialGradientBrush);
	Graphics::unlockDC();
	return ret;
}

HRESULT Graphics2D::CreateRadialGradientBrush(const D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES* radialGradientBrushProperties, const D2D1_BRUSH_PROPERTIES* brushProperties, ID2D1GradientStopCollection* gradientStopCollection, ID2D1RadialGradientBrush** radialGradientBrush)
{
	Graphics::lockDC();
	auto ret = Graphics::getInstance()->get2DdeviceContext()->CreateRadialGradientBrush(radialGradientBrushProperties, brushProperties, gradientStopCollection, radialGradientBrush);
	Graphics::unlockDC();
	return ret;
}

HRESULT Graphics2D::CreateLinearGradientBrush(const D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES& linearGradientBrushProperties, ID2D1GradientStopCollection* gradientStopCollection, ID2D1LinearGradientBrush** linearGradientBrush)
{
	Graphics::lockDC();
	auto ret = Graphics::getInstance()->get2DdeviceContext()->CreateLinearGradientBrush(linearGradientBrushProperties, gradientStopCollection, linearGradientBrush);
	Graphics::unlockDC();
	return ret;
}

void Graphics2D::DrawGeometry(ID2D1Geometry* geometry, ID2D1Brush* brush, FLOAT strokeWidth, ID2D1StrokeStyle* strokeStyle)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->DrawGeometry(geometry, brush, strokeWidth, strokeStyle);
	Graphics::unlockDC();
}

void Graphics2D::FillGeometry(ID2D1Geometry* geometry, ID2D1Brush* brush, ID2D1Brush* opacityBrush)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->FillGeometry(geometry, brush, opacityBrush);
	Graphics::unlockDC();
}

HRESULT Graphics2D::CreateBitmap(D2D1_SIZE_U size, const void* srcData, UINT32 pitch, const D2D1_BITMAP_PROPERTIES& bitmapProperties, ID2D1Bitmap** bitmap)
{
	Graphics::lockDC();
	auto ret = Graphics::getInstance()->get2DdeviceContext()->CreateBitmap(size, srcData, pitch, bitmapProperties, bitmap);
	Graphics::unlockDC();
	return ret;
}

HRESULT Graphics2D::CreateBitmapFromWicBitmap(IWICBitmapSource* wicBitmapSource, const D2D1_BITMAP_PROPERTIES* bitmapProperties, ID2D1Bitmap** bitmap)
{
	Graphics::lockDC();
	auto ret = Graphics::getInstance()->get2DdeviceContext()->CreateBitmapFromWicBitmap(wicBitmapSource, bitmapProperties, bitmap);
	Graphics::unlockDC();
	return ret;
}

void Graphics2D::DrawBitmap(ID2D1Bitmap* bitmap, const D2D1_RECT_F& destinationRectangle, FLOAT opacity, D2D1_BITMAP_INTERPOLATION_MODE interpolationMode, const D2D1_RECT_F* sourceRectangle)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->DrawBitmap(bitmap, destinationRectangle, opacity, interpolationMode, sourceRectangle);
	Graphics::unlockDC();
}

HRESULT Graphics2D::CreateSvgDocument(IStream* inputXmlStream, D2D1_SIZE_F viewportSize, ID2D1SvgDocument** svgDocument)
{
	Graphics::lockDC();
	auto ret = Graphics::getInstance()->get2DdeviceContext()->CreateSvgDocument(inputXmlStream, viewportSize, svgDocument);
	Graphics::unlockDC();
	return ret;
}

void Graphics2D::DrawSvgDocument(ID2D1SvgDocument* svgDocument)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->DrawSvgDocument(svgDocument);
	Graphics::unlockDC();
}

void Graphics2D::DrawTextW(const WCHAR* string, UINT32 stringLength, IDWriteTextFormat* textFormat, const D2D1_RECT_F& layoutRect, ID2D1Brush* defaultFillBrush, D2D1_DRAW_TEXT_OPTIONS options, DWRITE_MEASURING_MODE measuringMode)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->DrawTextW(string, stringLength, textFormat, layoutRect, defaultFillBrush, options, measuringMode);
	Graphics::unlockDC();
}

HRESULT Graphics2D::CreateSolidColorBrush(const D2D1_COLOR_F& color, ID2D1SolidColorBrush** solidColorBrush)
{
	Graphics::lockDC();
	auto ret = Graphics::getInstance()->get2DdeviceContext()->CreateSolidColorBrush(color, solidColorBrush);
	Graphics::unlockDC();
	return ret;
}

void Graphics2D::PushLayer(const D2D1_LAYER_PARAMETERS1& layerParameters, ID2D1Layer* layer)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->PushLayer(layerParameters, layer);
	Graphics::unlockDC();
}

void Graphics2D::PopLayer()
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->PopLayer();
	Graphics::unlockDC();
}

void Graphics2D::PushAxisAlignedClip(const D2D1_RECT_F& clipRect, D2D1_ANTIALIAS_MODE antialiasMode)
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->PushAxisAlignedClip(clipRect, antialiasMode);
	Graphics::unlockDC();
}

void Graphics2D::PopAxisAlignedClip()
{
	Graphics::lockDC();
	Graphics::getInstance()->get2DdeviceContext()->PopAxisAlignedClip();
	Graphics::unlockDC();
}

HRESULT Graphics2D::CreateStream(IWICStream** ppIWICStream)
{
	Graphics::lockDC();
	auto ret = Graphics::getInstance()->getWICImagingFactory()->CreateStream(ppIWICStream);
	Graphics::unlockDC();
	return ret;
}

HRESULT Graphics2D::CreateFormatConverter(IWICFormatConverter** ppIFormatConverter)
{
	Graphics::lockDC();
	auto ret = Graphics::getInstance()->getWICImagingFactory()->CreateFormatConverter(ppIFormatConverter);
	Graphics::unlockDC();
	return ret;
}

HRESULT Graphics2D::CreateDecoderFromFilename(LPCWSTR wzFilename, const GUID* pguidVendor, DWORD dwDesiredAccess, WICDecodeOptions metadataOptions, IWICBitmapDecoder** ppIDecoder)
{
	Graphics::lockDC();
	auto ret = Graphics::getInstance()->getWICImagingFactory()->CreateDecoderFromFilename(wzFilename, pguidVendor, dwDesiredAccess, metadataOptions, ppIDecoder);
	Graphics::unlockDC();
	return ret;
}
