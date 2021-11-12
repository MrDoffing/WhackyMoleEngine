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
	check = Graphics::getInstance()->get2DdeviceContext()->CreateBitmapFromWicBitmap(m_bitMapConvert.Get(), NULL, bitmap);
	if (FAILED(check))
	{
		ErrorLogger::logError("(Image::createDirect2DBitMap) Failed using the converter to create the direct2D bitmap!\n", check);
		return false;
	}
	return true;
}

Image::Image(GridPosition position, std::wstring imageFile) noexcept
{
	std::wstring filePath = getImageFilePath(imageFile);
	this->m_gridPosition = position;
	this->m_opacity = 1.0f;
	this->m_rotation = 0.0f;

	this->m_centerPosition = D2D1::Point2F(
		(static_cast<float>(Graphics::getInstance()->getScreenSize().x) * 0.5f),
		(static_cast<float>(Graphics::getInstance()->getScreenSize().y) * 0.5f)
	);

	this->m_originalSize = 10.0f;
	this->m_currentSize = this->m_originalSize;

	if (this->m_gridPosition.getGridPositionType() == GRID_POSITION_TYPE::NONE)
	{
		this->m_position = D2D1::Rect(
			this->m_centerPosition.x - this->m_currentSize,
			this->m_centerPosition.y - this->m_currentSize,
			this->m_centerPosition.x + this->m_currentSize,
			this->m_centerPosition.y + this->m_currentSize
		);
	}
	else
	{
		this->m_position = this->m_gridPosition.getPosition();
	}

	if (this->createBitMapFactory())
	{
		if (this->encodeBitMapFile(filePath.c_str()))
		{
			if (this->fetchImageFrame() && this->createFormatConverter())
			{
				this->createDirect2DBitMap(&m_bitmap);
			}
		}
	}
}

// Will be part of gridsystem and update accordingly to screen size
void Image::setGridPosition(GridPosition position)
{
	this->m_gridPosition = position;
	this->m_position = this->m_gridPosition.getPosition();
}

// Will not be part of the gridsystem, have to handle screen change manually
void Image::setPosition(float left, float right, float top, float bottom)
{
	this->m_gridPosition.changeCurrentPosition(left, right, top, bottom);
	this->m_position = this->m_gridPosition.getPosition();
}

// Will not be part of the gridsystem, have to handle screen change manually
void Image::setPosition(float x, float y)
{
	this->m_gridPosition.changeGridPositionType(GRID_POSITION_TYPE::NONE);
	this->m_centerPosition.x = x;
	this->m_centerPosition.y = y;
	this->update();
}

void Image::setRotation(float rotation)
{
	this->m_rotation = rotation;
}

void Image::setScale(float percentage)
{
	this->m_currentSize = this->m_originalSize * percentage;
	this->update();
}

void Image::setOpacity(float alpha)
{
	this->m_opacity = alpha;
}

void Image::changeGridPositionType(GRID_POSITION_TYPE positionType)
{
	this->m_gridPosition.changeGridPositionType(positionType);
}

void Image::scale()
{
	this->m_gridPosition.scaleWidget(this->m_currentScale);
	this->update();
}

// Updates the image based on the provided grid information
void Image::update()
{
	if (this->m_gridPosition.getGridPositionType() == GRID_POSITION_TYPE::NONE)
	{
		this->m_position = D2D1::Rect(
			this->m_centerPosition.x - this->m_currentSize,
			this->m_centerPosition.y - this->m_currentSize,
			this->m_centerPosition.x + this->m_currentSize,
			this->m_centerPosition.y + this->m_currentSize
		);
	}
	else
	{
		this->m_position = this->m_gridPosition.getPosition();
	}
}

void Image::render()
{
	// Apply the current set rotation
	Graphics::getInstance()->get2DdeviceContext()->SetTransform(D2D1::Matrix3x2F::Rotation(this->m_rotation, this->m_centerPosition));

	// Draw the image
	Graphics::getInstance()->get2DdeviceContext()->DrawBitmap(this->m_bitmap.Get(), this->m_position, this->m_opacity);

	// Reset the rotation of the rendertarget for other widgets
	Graphics::getInstance()->get2DdeviceContext()->SetTransform(D2D1::Matrix3x2F::Rotation(0.0f, this->m_centerPosition));
}
