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
	FilePath.append(PATH_IMAGES);
	FilePath.append(imageFile);

	return FilePath;
}

// To construct anything related to bitmaps we need a bitmap factory.
// The function it uses "CoCreateInstance" is a generic function capable of creating several different types of windows objects.
// In this case it is confiqured to create a single local instance of a bitMapFactory.
bool Image::createBitMapFactory()
{
	HRESULT check = CoCreateInstance(CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(m_bitMapFactory.ReleaseAndGetAddressOf()));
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
	HRESULT check = m_bitMapFactory->CreateDecoderFromFilename(filePath, NULL, GENERIC_READ, WICDecodeMetadataCacheOnLoad, m_bitMapDecoder.ReleaseAndGetAddressOf());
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
	HRESULT check = m_bitMapDecoder->GetFrame(0, m_bitMapSource.ReleaseAndGetAddressOf());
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
	HRESULT check = m_bitMapFactory->CreateFormatConverter(m_bitMapConvert.ReleaseAndGetAddressOf());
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
	check = Graphics2D::CreateBitmapFromWicBitmap(m_bitMapConvert.Get(), NULL, bitmap);
	if (FAILED(check))
	{
		ErrorLogger::logError("(Image::createDirect2DBitMap) Failed using the converter to create the direct2D bitmap!\n", check);
		return false;
	}
	return true;
}

Image::Image(GridPosition position, std::wstring imageFile) noexcept
{
	this->m_gridPosition = position;
	this->m_position = this->m_gridPosition.getPosition();
	this->m_opacity = 1.0f;

	if (imageFile != L"")
		load(imageFile);
}

void Image::load(std::wstring imageFile)
{
	std::wstring filePath = getImageFilePath(imageFile);
	if (m_loadedFile == filePath)
		return; // already loaded
	if (imageFile == L"")
		return; // invalid file
	if (this->createBitMapFactory())
	{
		if (this->encodeBitMapFile(filePath.c_str()))
		{
			if (this->fetchImageFrame() && this->createFormatConverter())
			{
				if (this->createDirect2DBitMap(m_bitmap.ReleaseAndGetAddressOf())) {
					m_loadedFile = filePath;
				}
			}
		}
	}
}

std::wstring Image::getFileName() const
{
	return m_loadedFile;
}

void Image::setOpacity(float alpha)
{
	this->m_opacity = alpha;
}

void Image::setGridPositionType(GRID_POSITION_TYPE positionType)
{
	this->m_gridPosition.setGridPositionType(positionType);
}

void Image::keepResolutionRatio(bool state)
{
	m_keepResolutionRatio = state;
}

void Image::scale()
{
	this->m_gridPosition.scaleWidget(this->m_currentScale);
	this->update();
}

// Updates the image based on the provided grid information
void Image::update()
{
	this->m_position = this->m_gridPosition.getPosition();
}

void Image::draw(const D2D1::Matrix3x2F& transform)
{
	if (m_bitmap) {
		D2D1_RECT_F rect = this->m_position;
		if (m_keepResolutionRatio) {
			D2D1_SIZE_F imageSize = m_bitmap->GetSize();
			AbsolutePosition pos = getAbsolutePositon();
			float rectAspectRatio = pos.m_height / pos.m_width;
			float resAspectRatio = imageSize.height / imageSize.width;
			D2D1_POINT_2F center = pos.m_center;
			D2D1_SIZE_F newSize = (resAspectRatio > rectAspectRatio ?
				D2D1::SizeF(pos.m_width * (rectAspectRatio / resAspectRatio), pos.m_height) :
				D2D1::SizeF(pos.m_width, pos.m_height * (resAspectRatio / rectAspectRatio)));
			rect = D2D1::RectF(center.x - newSize.width / 2, center.y - newSize.height / 2, center.x + newSize.width / 2, center.y + newSize.height / 2);
		}
		Graphics2D::DrawBitmap(this->m_bitmap.Get(), rect, this->m_opacity);
	}
}
