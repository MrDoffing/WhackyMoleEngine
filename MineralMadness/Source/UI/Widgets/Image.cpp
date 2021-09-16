#include "pch.h"
#include "Image.h"

std::wstring Image::GetImageFilePath(std::wstring imageFile)
{
	std::wstring FilePath;

	//Get current directory
	TCHAR NPath[MAX_PATH];
	GetCurrentDirectory(MAX_PATH, NPath);
	FilePath.append(NPath);

	//Get icon file
	FilePath.append(L"\\UI\\Image\\");
	FilePath.append(imageFile);

	return FilePath;
}

void Image::LoadImageFromFile(PCWSTR filePath, ID2D1Bitmap** bitmap)
{
	//Variables needed for creating bitmaps
	IWICImagingFactory* m_pBitMapFactory = NULL;
	IWICBitmapDecoder* m_pBitMapDecoder = NULL;
	IWICBitmapFrameDecode* m_pBitMapSource = NULL;
	IWICFormatConverter* m_pBitMapConvert = NULL;

	//Encode picture from filepath into WICmipmap
	CoCreateInstance(CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&m_pBitMapFactory));
	m_pBitMapFactory->CreateDecoderFromFilename(filePath, NULL, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &m_pBitMapDecoder);

	//Get first frame of picture (has to be done in case it is a gif).
	m_pBitMapDecoder->GetFrame(0, &m_pBitMapSource);

	//Convert the image format to 32bppPBGRA as that what direct2D bitmaps has to be in
	m_pBitMapFactory->CreateFormatConverter(&m_pBitMapConvert);
	m_pBitMapConvert->Initialize(m_pBitMapSource, GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, NULL, 0.f, WICBitmapPaletteTypeMedianCut);

	//Create a Direct2D bitmap from the WIC bitmap.
	m_renderTarget->CreateBitmapFromWicBitmap(m_pBitMapConvert, NULL, bitmap);

	//Clean up
	m_pBitMapFactory->Release();
	m_pBitMapDecoder->Release();
	m_pBitMapSource->Release();
	m_pBitMapConvert->Release();
}

Image::Image(D2D1_RECT_F position, std::wstring imageFile) noexcept
{
	this->m_position = position;

}
