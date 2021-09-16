#include "pch.h"
#include "Image.h"

std::wstring Image::getImageFilePath(std::wstring imageFile)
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

bool Image::loadImageFromFile(PCWSTR filePath)
{	
	//shared_ptr<IWICImagingFactory> m_pBitMapFactory;
	//shared_ptr<IWICBitmapDecoder> m_pBitMapDecoder;
	//shared_ptr<IWICBitmapFrameDecode> m_pBitMapSource;
	//shared_ptr<IWICFormatConverter> m_pBitMapConvert;
	//shared_ptr<ID2D1Bitmap> m_bitmap;

	//unique_ptr<IWICImagingFactory> m_pBitMapFactory;
	//unique_ptr<IWICBitmapDecoder> m_bitMapDecoder;
	//unique_ptr<IWICBitmapFrameDecode> m_pBitMapSource;
	//unique_ptr<IWICFormatConverter> m_pBitMapConvert;
	//unique_ptr<ID2D1Bitmap> m_bitmap;

	//Microsoft::WRL::ComPtr<IWICImagingFactory> m_pBitMapFactory;
	//Microsoft::WRL::ComPtr<IWICBitmapDecoder> m_pBitMapDecoder;
	//Microsoft::WRL::ComPtr<IWICBitmapFrameDecode> m_pBitMapSource;
	//Microsoft::WRL::ComPtr<IWICFormatConverter> m_pBitMapConvert;
	//Microsoft::WRL::ComPtr<ID2D1Bitmap> m_bitmap;

	//Variables needed for creating bitmaps
	IWICImagingFactory* m_pBitMapFactory = NULL;
	IWICBitmapDecoder* m_pBitMapDecoder = NULL;
	IWICBitmapFrameDecode* m_pBitMapSource = NULL;
	IWICFormatConverter* m_pBitMapConvert = NULL;
	ID2D1Bitmap** m_bitmap = NULL;

	//Encode picture from filepath into WICmipmap
	HRESULT check = CoCreateInstance(CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&m_pBitMapFactory));
	HRESULT check = m_pBitMapFactory->CreateDecoderFromFilename(filePath, NULL, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &m_pBitMapDecoder);

	//Get first frame of picture (has to be done in case it is a gif).
	HRESULT check = m_pBitMapDecoder->GetFrame(0, &m_pBitMapSource);

	//Convert the image format to 32bppPBGRA as that what direct2D bitmaps has to be in
	HRESULT check = m_pBitMapFactory->CreateFormatConverter(&m_pBitMapConvert);
	HRESULT check = m_pBitMapConvert->Initialize(m_pBitMapSource, GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, NULL, 0.f, WICBitmapPaletteTypeMedianCut);

	//Create a Direct2D bitmap from the WIC bitmap.
	HRESULT check = m_renderTarget->CreateBitmapFromWicBitmap(m_pBitMapConvert, NULL, m_bitmap);
}

bool Image::createBitMapFactory()
{
	HRESULT check = CoCreateInstance(CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&m_bitMapFactory));
	if (FAILED(check))
	{
		ErrorLogger::logError("(Image::createBitMapfactory) Failed creating the bitMapFactory!\n", check);
		return false;
	}
	return true;
}

bool Image::encodeBitMapFile(PCWSTR filePath)
{
	//shared_ptr<IWICBitmapDecoder> m_bitMapDecoder;
	//unique_ptr<IWICBitmapDecoder> m_bitMapDecoder;
	Microsoft::WRL::ComPtr<IWICBitmapDecoder> m_bitMapDecoder;

	//Encode picture from filepath into WICmipmap
	HRESULT check = m_bitMapFactory->CreateDecoderFromFilename(filePath, NULL, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &m_bitMapDecoder);
	if (FAILED(check))
	{
		ErrorLogger::logError("(Image::LoadImageFromFile) Failed creating the bitMapFactory!\n", check);
		return false;
	}
	return true;
}

bool Image::fetchImageFrame()
{
	//shared_ptr<IWICBitmapFrameDecode> m_bitMapSource;
	//unique_ptr<IWICBitmapFrameDecode> m_bitMapSource;
	Microsoft::WRL::ComPtr<IWICBitmapFrameDecode> m_bitMapSource;

	//Get first frame of picture (has to be done in case it is a gif).
	HRESULT check = m_bitMapDecoder->GetFrame(0, &m_bitMapSource);
	if (FAILED(check))
	{
		ErrorLogger::logError("(Image::LoadImageFromFile) Failed creating the bitMapFactory!\n", check);
		return false;
	}
	return true;
}

bool Image::createFormatConverter()
{
	//shared_ptr<IWICFormatConverter> m_bitMapConvert;
	//unique_ptr<IWICFormatConverter> m_bitMapConvert;
	Microsoft::WRL::ComPtr<IWICFormatConverter> m_bitMapConvert;

	//Convert the image format to 32bppPBGRA as that what direct2D bitmaps has to be in
	HRESULT check = m_bitMapFactory->CreateFormatConverter(&m_bitMapConvert);
	if (FAILED(check))
	{
		ErrorLogger::logError("(Image::LoadImageFromFile) Failed creating the bitMapFactory!\n", check);
		return false;
	}
	return true;
}

bool Image::createDirect2DBitMap()
{
	HRESULT check = m_bitMapConvert->Initialize(m_bitMapSource.Get(), GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, NULL, 0.f, WICBitmapPaletteTypeMedianCut);
	if (FAILED(check))
	{
		ErrorLogger::logError("(Image::LoadImageFromFile) Failed creating the bitMapFactory!\n", check);
		return false;
	}

	//Create a Direct2D bitmap from the WIC bitmap.
	//HRESULT check = m_renderTarget->CreateBitmapFromWicBitmap(&m_bitMapConvert, NULL, m_bitmap);
	if (FAILED(check))
	{
		ErrorLogger::logError("(Image::LoadImageFromFile) Failed creating the bitMapFactory!\n", check);
		return false;
	}
	return true;
}

Image::Image(D2D1_RECT_F position, std::wstring imageFile) noexcept
{
	this->m_position = position;

}
