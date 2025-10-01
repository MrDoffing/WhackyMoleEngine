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
	std::wstring m_loadedFile;
	bool m_keepResolutionRatio = true;

	D2D1_RECT_F m_position;
	float m_opacity;

	std::wstring getImageFilePath(std::wstring imageFile);
	bool createBitMapFactory();
	bool encodeBitMapFile(PCWSTR filePath);
	bool fetchImageFrame();
	bool createFormatConverter();
	bool createDirect2DBitMap(ID2D1Bitmap** bitmap);
	void scale() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	Image(GridPosition position = GridPosition(), std::wstring imageFile = L"") noexcept;
	virtual ~Image() = default;

	void load(std::wstring imageFile);

	std::wstring getFileName() const;
	void setOpacity(float alpha);
	void setGridPositionType(GRID_POSITION_TYPE positionType);
	void keepResolutionRatio(bool state);

	void update() override;
};

