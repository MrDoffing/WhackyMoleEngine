#include "pch.h"
#include "SVGLoader.h"

void SVGLoader::loadSVG(std::wstring svgFile)
{
    ID2D1DeviceContext5* d2dContext;

    //Seriously is this the reason it requries windows 10?

    // Retrieve the SVG file from the app package. (what is all this and how does it work?)
    //StorageFolder^ packageFolder = Windows::ApplicationModel::Package::Current->InstalledLocation;
    //create_task(packageFolder->GetFileAsync(PATH_IMAGES)).then([=](StorageFile^ file)
    //{
    //    // Open the SVG file for reading.
    //    return file->OpenAsync(FileAccessMode::Read);

    //}).then([=](IRandomAccessStream^ stream)
    //{
    //    // Wrap the WinRT stream with a COM stream.
    //    Microsoft::WRL::ComPtr<IStream> iStream;
    //    DX::ThrowIfFailed(
    //        CreateStreamOverRandomAccessStream(stream, IID_PPV_ARGS(&iStream))
    //    );

    //    // Parse the file stream into an SVG document.
    //    DX::ThrowIfFailed(
    //        d2dContext->CreateSvgDocument(iStream.Get(), D2D1::SizeF(sc_svgSize, sc_svgSize), &m_svgDocument)
    //    );
    //});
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
	// Cool, we have the position and the filepath, where do we go from here?
	std::wstring filePath = getSVGFilePath(imageFile);
	this->m_gridPosition = position;

	// TODO:
	// - depending on how we do this we might have to make the render target GDI compadabile (which should only be setting a flag)
	//
}

void SVGLoader::render()
{
    // How do we get this and how would it work with our current render target?
    // Is this just our new render target?
	ID2D1DeviceContext5* d2dContext;

    if (m_svgDocument)
    {
        d2dContext->DrawSvgDocument(m_svgDocument.Get());
    }
}
