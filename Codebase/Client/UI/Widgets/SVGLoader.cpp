#include "pch.h"
#include "SVGLoader.h"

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
	// Cool, we have the position and the filepath, where do we go from here?
	std::wstring filePath = getSVGFilePath(imageFile);
	this->m_gridPosition = position;

	// How do we load all of this data in?
	// How and where do we store the data?
	// 
	// How do we manipulate the data? (position, scale, rotation)
	// How do we render the data?

	// TODO:
	// - depending on how we do this we might have to make the render target GDI compadabile (which should only be setting a flag)
	//
}

void SVGLoader::render()
{
    // DO we need a spesific device context?
	ID2D1DeviceContext5* d2dContext;
	ID2D1DeviceContext5* d2dContext = m_deviceResources->GetD2DDeviceContext();
    Size logicalSize = m_deviceResources->GetLogicalSize();

    // This all have to do with changing the position and scale of the svg
    D2D1_MATRIX_3X2_F transform = m_deviceResources->GetOrientationTransform2D();
    transform = transform * D2D1::Matrix3x2F::Translation((logicalSize.Width - sc_svgSize) / 2.0f, (logicalSize.Height - sc_svgSize) / 2.0f);
    transform = transform * D2D1::Matrix3x2F::Scale(m_scaleValue, m_scaleValue, D2D1::Point2F(logicalSize.Width / 2.0f, logicalSize.Height / 2.0f));
	Graphics::getInstance()->get2DRenderTarget()->SetTransform(transform);

    if (m_svgDocument)
    {
        // Draw the SVG document.
		//Graphics::getInstance()->get2DRenderTarget()
        d2dContext->DrawSvgDocument(m_svgDocument.Get());
    }
}
