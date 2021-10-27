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

	D2D1_RECT_F m_position;

	std::wstring getImageFilePath(std::wstring imageFile);
	bool createBitMapFactory();
	bool encodeBitMapFile(PCWSTR filePath);
	bool fetchImageFrame();
	bool createFormatConverter();
	bool createDirect2DBitMap(ID2D1Bitmap** bitmap);
public:
	Image(GridPosition position = GridPosition(0.0f, 0.0f, 0.0f, 0.0f), std::wstring imageFile = L"Doge.png") noexcept;
	virtual ~Image() = default;

	void changePosition(float left, float right, float top, float bottom);
	void changeGridPositionType(GRID_POSITION_TYPE positionType);

	void scale() override;
	void update() override;
	void render() override;
};

