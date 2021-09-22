#include "pch.h"
#include "Image.h"

// Helper function so that we can fetch the correct filepath.
std::wstring Image::getImageFilePath(std::wstring imageFile)
{
	std::wstring FilePath;

	//Get current directory
	TCHAR NPath[MAX_PATH];
	GetCurrentDirectory(MAX_PATH, NPath);
	FilePath.append(NPath);

	//Get image file
	//C:\Users\steph\source\repos\DV2526LargeGameProject-Grupp2\MineralMadness\Source\UI\Images
	FilePath.append(L"\\Source\\UI\\Images\\");
	FilePath.append(imageFile);

	return FilePath;
}

// To construct anything related to bitmaps we need a bitmap factory.
// The function it uses "CoCreateInstance" is a generic function capable of creating several different types of windows objects.
// In this case it is confiqured to create a single local instance of a bitMapFactory.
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

// To get a direct2D mipmap you first have to get a WICmipmap,
// this function encodes the file into a WICmipmap which we will store and convert later.
bool Image::encodeBitMapFile(PCWSTR filePath)
{
	HRESULT check = m_bitMapFactory->CreateDecoderFromFilename(filePath, NULL, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &m_bitMapDecoder);
	if (FAILED(check))
	{
		ErrorLogger::logError("(Image::encodeBitMapfile) Failed to encode the file using the bitmapFactory!\n", check);
		return false;
	}
	return true;
}

// Depending on the image format there is sometimes multiple frames,
// Therefore no matter the format, we always have to fetch a frame to use as an image.
// Currently it is hardcoded to only fetch the first frame.
bool Image::fetchImageFrame()
{
	HRESULT check = m_bitMapDecoder->GetFrame(0, &m_bitMapSource);
	if (FAILED(check))
	{
		ErrorLogger::logError("(Image::FetchImageFrame) Failed getting the frame from the bitmap source!\n", check);
		return false;
	}
	return true;
}

// this function creates the format converter object.
// it can convert from one bitformat into another.
// We will use it to convert the image format into 32bppPBGRA as that was direct2D bitmaps use.
bool Image::createFormatConverter()
{
	HRESULT check = m_bitMapFactory->CreateFormatConverter(&m_bitMapConvert);
	if (FAILED(check))
	{
		ErrorLogger::logError("(Image::createFormatConverter) Failed using the bitmapFactory to create the format converter!\n", check);
		return false;
	}
	return true;
}

// This function converts the WICbitmap into 32bppPBGRA pixel format. 
// it then uses that bitmap together with to converter to convert it to a Direct2D bitmap.
// so that we can use and render it using direct2D.
bool Image::createDirect2DBitMap(ID2D1Bitmap** bitmap)
{
	HRESULT check = m_bitMapConvert->Initialize(m_bitMapSource.Get(), GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, NULL, 0.f, WICBitmapPaletteTypeMedianCut);
	if (FAILED(check))
	{
		ErrorLogger::logError("(Image::createDirect2DBitMap) Failed using the converter to create the WICbitmap!\n", check);
		return false;
	}
	check = Graphics::getInstance()->get2DRenderTarget()->CreateBitmapFromWicBitmap(m_bitMapConvert.Get(), NULL, bitmap);
	if (FAILED(check))
	{
		ErrorLogger::logError("(Image::createDirect2DBitMap) Failed using the converter to create the direct2D bitmap!\n", check);
		return false;
	}
	return true;
}

Image::Image() noexcept
{
	std::wstring filePath = getImageFilePath(L"Doge.png");
	this->m_position = D2D1::RectF(700.0f, 300.0f, 1000.0f, 600.0f);

	if (this->createBitMapFactory())
	{
		if (this->encodeBitMapFile(filePath.c_str()))
		{
			if (this->fetchImageFrame() && this->createFormatConverter()) {
				ID2D1Bitmap* tempBitmap;
				this->createDirect2DBitMap(&tempBitmap);
				m_bitmap = tempBitmap;
			}
		}
	}
}

Image::Image(D2D1_RECT_F position, std::wstring imageFile) noexcept
{
	std::wstring filePath = getImageFilePath(imageFile);
	this->m_position = position;
	
	if (this->createBitMapFactory()) 
	{
		if (this->encodeBitMapFile(filePath.c_str())) 
		{
			if (this->fetchImageFrame() && this->createFormatConverter()) {
				auto temp = this->m_bitmap.Get();
				this->createDirect2DBitMap(&temp);
			}
		}
	}
}

// For now we currently do not have scalable UI,
// This will be fixed at a later stage and will happen in this function.
void Image::update()
{

}

void Image::render()
{
	this->beginFrame();
	//ID2D1Bitmap* m_pHealthBitmap;
	//m_pRenderTarget2D->DrawBitmap(m_pHealthBitmap, m_pHealthIcon);
	Graphics::getInstance()->get2DRenderTarget()->DrawBitmap(m_bitmap.Get(), m_position);
	this->endFrame();
}
