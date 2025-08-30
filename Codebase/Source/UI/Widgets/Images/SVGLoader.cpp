#include "pch.h"
#include "SVGLoader.h"

HRESULT SVGLoader::createBitMapFactory()
{
	HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(m_bitMapFactory.ReleaseAndGetAddressOf()));
	if (FAILED(hr))
	{
		ErrorLogger::logError("(SVGLoader::createBitMapFactory) Failed creating the bitMapFactory!", hr);
	}
	return hr;
}

HRESULT SVGLoader::createStream(std::wstring filePath)
{
	HRESULT hr = m_bitMapFactory->CreateStream(m_stream.ReleaseAndGetAddressOf());
	if (FAILED(hr))
	{
		ErrorLogger::logError("(SVGLoader::createStream) Failed creating a Stream!", hr);
	}
	else
	{
		hr = m_stream->InitializeFromFilename(filePath.c_str(), GENERIC_READ);
		if (FAILED(hr))
		{
			ErrorLogger::logError("(SVGLoader::createStream) failed Initialize from filename!", hr);
		}
	}
	return hr;
}

HRESULT SVGLoader::createSVGdocument()
{
	float width = this->m_UIPosition.getWidth();
	float height = this->m_UIPosition.getHeight();
	// If width and height was not specified, set default viewport value (pixelsize of svg)
	if (width <= 0 || height <= 0)
	{
		width = 512.0f;
		height = 512.0f;
	}
	// Once we have the file stored in a stream we can the parse it into an SVG object
	HRESULT check = Graphics2D::CreateSvgDocument(
		m_stream.Get(),
		D2D1::SizeF(width, height),
		m_svgDocument.ReleaseAndGetAddressOf()
	);
	D2D1_SIZE_F viewport = m_svgDocument->GetViewportSize();

	if (FAILED(check))
	{
		ErrorLogger::logError("(SVGLoader::createSVGdocument) Failed creating an svg document!", check);
	}
	return check;
}

// Helper function so that we can fetch the correct filepath.
std::wstring SVGLoader::getSVGFilePath(std::wstring svgFile)
{
	std::wstring FilePath;

	//Get current directory
	TCHAR NPath[MAX_PATH];
	GetCurrentDirectory(MAX_PATH, NPath);
	FilePath.append(NPath);

	//Get image file
	FilePath.append(PATH_IMAGES);
	FilePath.append(svgFile);

	return FilePath;
}

void SVGLoader::refreshUI()
{
}

void SVGLoader::draw(const D2D1::Matrix3x2F& transform)
{
	if (m_opacity == 0)
		return;
	if (m_svgDocument)
	{
		float2 currentSize = float2(m_svgDocument->GetViewportSize().height, m_svgDocument->GetViewportSize().width);
		float2 newSize = float2(m_UIPosition.getHeight(), m_UIPosition.getWidth());
		if (newSize != currentSize) {
			//Size has changed, refreash the svg.
			load(m_file);
		}

		// Svg doesn't use Rect when rendering.
		// Manually offset transform to compensate.
		Graphics2D::SetTransform(D2D1::Matrix3x2F::Translation(this->m_UIPosition.getLeftEdge(), this->m_UIPosition.getTopEdge()) * transform);
		Graphics2D::DrawSvgDocument(this->m_svgDocument.Get());
	}
}

void SVGLoader::setOpacity(float alpha)
{
	if (m_opacity == alpha)
		return;
	if (this->m_SvgRoot.Get() == nullptr)
		return;

	m_opacity = alpha;
	this->m_SvgRoot->SetAttributeValue(L"fill-opacity", alpha);
	this->m_SvgRoot->SetAttributeValue(L"stroke-opacity", alpha);
	this->m_SvgRoot->SetAttributeValue(L"opacity", alpha);
}

void SVGLoader::load(std::wstring imageFile)
{
	std::wstring filePath = getSVGFilePath(imageFile);
	
	if (m_svgDocument)
	{
		float2 currentSize = float2(m_svgDocument->GetViewportSize().height, m_svgDocument->GetViewportSize().width);
		float2 newSize = float2(m_UIPosition.getHeight(), m_UIPosition.getWidth());
		if (m_file == imageFile && newSize == currentSize)
			return; // already loaded and size has not changed
	}
	//if (m_file == imageFile)
	//	return; // already loaded
	if (imageFile == L"")
		return; // invalid file

	if (SUCCEEDED(createBitMapFactory()))
	{
		if (SUCCEEDED(createStream(filePath)))
		{
			if (SUCCEEDED(createSVGdocument()))
			{
				this->m_svgDocument->GetRoot(this->m_SvgRoot.GetAddressOf());
				this->m_file = imageFile;
			}
		}
	}
}

std::wstring SVGLoader::getFile()
{
	return m_file;
}

SVGLoader::SVGLoader(UIPosition position, std::wstring imageFile) noexcept
{
	setUIPosition(position);
	//this->m_UIPosition = position;
	load(imageFile);
}
