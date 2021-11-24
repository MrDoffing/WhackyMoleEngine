#include "pch.h"
#include "SVGLoader.h"

HRESULT SVGLoader::createBitMapFactory()
{
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&m_bitMapFactory));
    if (FAILED(hr))
    {
        ErrorLogger::logError("(SVGLoader::loadSVG) Failed creating the bitMapFactory!", hr);
    }
    return hr;
}

HRESULT SVGLoader::createStream(std::wstring filePath)
{
    HRESULT hr = m_bitMapFactory->CreateStream(&m_stream);
    if (FAILED(hr))
    {
        ErrorLogger::logError("(SVGLoader::loadSVG) Failed creating an svg document!", hr);
    }
    else 
    {
        hr = m_stream->InitializeFromFilename(filePath.c_str(), GENERIC_READ);
        if (FAILED(hr))
        {
            ErrorLogger::logError("(SVGLoader::loadSVG) Failed creating an svg document!", hr);
        }
    }
    return hr;
}

HRESULT SVGLoader::createSVGdocument()
{
    float width = this->m_gridPosition.getAbsolutePosition().m_width;
    float height = this->m_gridPosition.getAbsolutePosition().m_height;
    // If width and height was not specified, set default viewport value (pixelsize of svg)
    if (width <= 0 || height <= 0)
    {
        width = 512.0f;
        height = 512.0f;
    }
    // Once we have the file stored in a stream we can the parse it into an SVG object
    HRESULT check = Graphics::getInstance()->get2DdeviceContext()->CreateSvgDocument(
        m_stream.Get(),
        D2D1::SizeF(width, height),
        &m_svgDocument
    );

    if (FAILED(check))
    {
        ErrorLogger::logError("(SVGLoader::loadSVG) Failed creating an svg document!", check);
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

void SVGLoader::scale()
{
	// Will be done later
}

void SVGLoader::update()
{
    float left = this->m_gridPosition.getAbsolutePosition().m_center.x - this->m_gridPosition.getAbsolutePosition().m_width * 0.5f;
    float top = this->m_gridPosition.getAbsolutePosition().m_center.y - this->m_gridPosition.getAbsolutePosition().m_height * 0.5f;
    this->setTranslation(left, top);
}

void SVGLoader::draw()
{
    if (this->m_svgDocument)
    {
        Graphics::getInstance()->get2DdeviceContext()->DrawSvgDocument(this->m_svgDocument.Get());
    }
}

void SVGLoader::setOpacity(float alpha)
{
    if (this->m_SvgRoot)
    {
        this->m_SvgRoot->SetAttributeValue(L"fill-opacity", alpha);
        this->m_SvgRoot->SetAttributeValue(L"stroke-opacity", alpha);
        this->m_SvgRoot->SetAttributeValue(L"opacity", alpha);
    }
}

std::wstring SVGLoader::getFile()
{
    return m_file;
}

SVGLoader::SVGLoader(GridPosition position, std::wstring imageFile) noexcept
{
    this->m_file = imageFile;
	this->m_gridPosition = position;
    float left = this->m_gridPosition.getAbsolutePosition().m_center.x - this->m_gridPosition.getAbsolutePosition().m_width * 0.5f;
    float top = this->m_gridPosition.getAbsolutePosition().m_center.y - this->m_gridPosition.getAbsolutePosition().m_height * 0.5f;
    this->setTranslation(left, top);

    if (SUCCEEDED(createBitMapFactory()))
    {
        std::wstring filePath = getSVGFilePath(imageFile);
        if (SUCCEEDED(createStream(filePath)))
        {
            if (SUCCEEDED(createSVGdocument()))
            {
                this->m_svgDocument->GetRoot(this->m_SvgRoot.GetAddressOf());
            }
        }
    }
}
