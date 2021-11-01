#pragma once
#include "UIComponent.h"

#define PATH_IMAGES L"\\Assets\\UI\\Images\\"

// This is the image UI class, it both loads and render images stored within the UI/Images folder.
// The image object is flexiable in that the position and size doesn't have to be the same as the image file.
class Image : public UIComponent {
private:
	Microsoft::WRL::ComPtr<IWICImagingFactory> m_bitMapFactory;
	Microsoft::WRL::ComPtr<IWICBitmapDecoder> m_bitMapDecoder;
	Microsoft::WRL::ComPtr<IWICBitmapFrameDecode> m_bitMapSource;
	Microsoft::WRL::ComPtr<IWICFormatConverter> m_bitMapConvert;
	Microsoft::WRL::ComPtr<ID2D1Bitmap> m_bitmap;
	
	float m_opacity;
	float m_currentSize;
	float m_originalSize;
	float m_rotation;
	D2D1_POINT_2F m_centerPosition;
	D2D1_RECT_F m_position;

	std::wstring getImageFilePath(std::wstring imageFile);
	bool createBitMapFactory();
	bool encodeBitMapFile(PCWSTR filePath);
	bool fetchImageFrame();
	bool createFormatConverter();
	bool createDirect2DBitMap(ID2D1Bitmap** bitmap);
	void scale() override;
	void update() override;
public:
	Image(GridPosition position = GridPosition(0.0f, 0.0f, 0.0f, 0.0f), std::wstring imageFile = L"Doge.png") noexcept;
	virtual ~Image() = default;

	void setGridPosition(GridPosition position);
	void setPosition(float left, float right, float top, float bottom);
	void setPosition(float x, float y);
	void setRotation(float rotation);
	void setScale(float percentage);
	void setOpacity(float alpha);

	void changeGridPositionType(GRID_POSITION_TYPE positionType);
	void render() override;
};

