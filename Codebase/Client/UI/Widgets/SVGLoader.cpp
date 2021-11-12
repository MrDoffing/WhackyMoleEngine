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

void SVGLoader::createSVGdocument()
{
    // Once we have the file stored in a stream we can the parse it into an SVG object
    HRESULT check = Graphics::getInstance()->get2DdeviceContext()->CreateSvgDocument(
        m_stream.Get(),
        D2D1::SizeF(
            this->m_gridPosition.getCurrentPosition().m_width,
            this->m_gridPosition.getCurrentPosition().m_height),
        &m_svgDocument
    );

    if (FAILED(check))
    {
        ErrorLogger::logError("(SVGLoader::loadSVG) Failed creating an svg document!", check);
    }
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
	// How do we scale an SVG?
}

void SVGLoader::update()
{
	// How do we update an SVG?
}

SVGLoader::SVGLoader(GridPosition position, std::wstring imageFile) noexcept
{
	this->m_gridPosition = position;
    this->m_centerPosition = D2D1::Point2F(
        (static_cast<float>(Graphics::getInstance()->getScreenSize().x) * 0.5f),
        (static_cast<float>(Graphics::getInstance()->getScreenSize().y) * 0.5f)
    );

    if (SUCCEEDED(createBitMapFactory()))
    {
        std::wstring filePath = getSVGFilePath(imageFile);
        if (SUCCEEDED(createStream(filePath)))
        {
            createSVGdocument();
        }
    }
}

void SVGLoader::render()
{
    if (this->m_svgDocument) 
    {
        /*Graphics::getInstance()->get2DdeviceContext()->SetTransform(D2D1::Matrix3x2F::Scale(0.5f,));*/
        Graphics::getInstance()->get2DdeviceContext()->DrawSvgDocument(this->m_svgDocument.Get());
    }
}
