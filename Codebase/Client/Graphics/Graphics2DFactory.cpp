#include "pch.h"
#include "Graphics2DFactory.h"
#include "Graphics.h"

HRESULT Graphics2DFactory::CreatePathGeometry(ID2D1PathGeometry** pathGeometry)
{
	lockDC();
	auto ret = Graphics::getInstance()->get2Dfactory()->CreatePathGeometry(pathGeometry);
	unlockDC();
	return ret;
}

HRESULT Graphics2DFactory::CreateRectangleGeometry(const D2D1_RECT_F& rectangle, ID2D1RectangleGeometry** rectangleGeometry)
{
	lockDC();
	auto ret = Graphics::getInstance()->get2Dfactory()->CreateRectangleGeometry(rectangle, rectangleGeometry);
	unlockDC();
	return ret;
}

HRESULT Graphics2DFactory::CreateRectangleGeometry(const D2D1_RECT_F* rectangle, ID2D1RectangleGeometry** rectangleGeometry)
{
	lockDC();
	auto ret = Graphics::getInstance()->get2Dfactory()->CreateRectangleGeometry(rectangle, rectangleGeometry);
	unlockDC();
	return ret;
}

HRESULT Graphics2DFactory::CreateStrokeStyle(const D2D1_STROKE_STYLE_PROPERTIES& strokeStyleProperties, FLOAT* dashes, UINT dashesCount, ID2D1StrokeStyle** strokeStyle)
{
	lockDC();
	auto ret = Graphics::getInstance()->get2Dfactory()->CreateStrokeStyle(strokeStyleProperties, dashes, dashesCount, strokeStyle);
	unlockDC();
	return ret;
}
