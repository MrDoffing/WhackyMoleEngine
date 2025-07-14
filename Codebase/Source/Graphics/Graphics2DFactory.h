#pragma once
class Graphics2DFactory
{
public:

	static HRESULT CreatePathGeometry(
		ID2D1PathGeometry** pathGeometry
	);

	static HRESULT CreateTransformedGeometry(
		ID2D1Geometry* sourceGeometry, 
		const D2D1_MATRIX_3X2_F* transform, 
		ID2D1TransformedGeometry** transformedGeometry
	);

	static HRESULT CreateRectangleGeometry(
		const D2D1_RECT_F& rectangle,
		ID2D1RectangleGeometry** rectangleGeometry
	);
	static HRESULT CreateRectangleGeometry(
		const D2D1_RECT_F* rectangle,
		ID2D1RectangleGeometry** rectangleGeometry
	);

	static HRESULT CreateStrokeStyle(
		const D2D1_STROKE_STYLE_PROPERTIES& strokeStyleProperties, 
		FLOAT* dashes, 
		UINT dashesCount, 
		ID2D1StrokeStyle** strokeStyle
	);

};

