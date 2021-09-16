#pragma once
#include "UIComponent.h"
class Image : public UIComponent {
private:
	ID2D1Bitmap* m_bitmap;
	D2D1_RECT_F m_position;

	std::wstring GetImageFilePath(std::wstring imageFile);
	void LoadImageFromFile(PCWSTR filePath, ID2D1Bitmap** bitmap);
public:
	Image(D2D1_RECT_F position, std::wstring imageFile) noexcept;
	virtual ~Image() = default;
};

