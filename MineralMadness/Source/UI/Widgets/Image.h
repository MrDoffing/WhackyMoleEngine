#pragma once
#include "UIComponent.h"
class Image : public UIComponent {
private:
	Microsoft::WRL::ComPtr<IWICImagingFactory> m_bitMapFactory;
	Microsoft::WRL::ComPtr<IWICBitmapDecoder> m_bitMapDecoder;
	Microsoft::WRL::ComPtr<IWICBitmapFrameDecode> m_bitMapSource;
	Microsoft::WRL::ComPtr<IWICFormatConverter> m_bitMapConvert;
	Microsoft::WRL::ComPtr<ID2D1Bitmap> m_bitmap;
	Microsoft::WRL::ComPtr<ID2D1Bitmap> m_bitmapTest;

	D2D1_RECT_F m_position;

	std::wstring getImageFilePath(std::wstring imageFile);
	bool createBitMapFactory();
	bool encodeBitMapFile(PCWSTR filePath);
	bool fetchImageFrame();
	bool createFormatConverter();
	bool createDirect2DBitMap(ID2D1Bitmap** bitmap);
public:
	Image() noexcept;
	Image(D2D1_RECT_F position, std::wstring imageFile) noexcept;
	virtual ~Image() = default;

	void update() override;
	void render() override;
};

