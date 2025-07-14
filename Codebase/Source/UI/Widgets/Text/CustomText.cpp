#include "pch.h"
#include "CustomText.h"
#include "FontLoader.h"


bool CustomText::createTextLayout()
{
	HRESULT check = FontLoader::getInstance()->getTextFactory()->CreateTextLayout(
		this->m_text.c_str(),
		(UINT32)m_text.length(),
		this->m_textFormat->GetFormat(),
		this->m_gridPosition.getAbsolutePosition().m_width,
		this->m_gridPosition.getAbsolutePosition().m_height,
		&m_layout
	);

	if (FAILED(check))	{
		ErrorLogger::logError("(CustomText::createTextLayout) Failed creating the text layout!", check);
	}
	return false;
}

bool CustomText::createPathGeometry()
{
	HRESULT check = Graphics2DFactory::CreatePathGeometry(&m_pathGeometry);
	if (FAILED(check)){
		ErrorLogger::logError("(CustomText::createPathGeometry) Failed using the 2Dfactory to create a pathGeometry!\n", check);
	}

    return SUCCEEDED(check);
}

bool CustomText::createGeometrySink()
{
    HRESULT check = m_pathGeometry->Open(&m_geometrySink);
    if (FAILED(check)) {
        ErrorLogger::logError("(CustomText::createGeometrySink) Failed opening the geometry sink!\n", check);
    }
    else
    {
		check = FontLoader::getInstance()->getFontFace(m_textFormat->getFontName())->GetGlyphRunOutline(
			m_glyphRun.fontEmSize,
			m_glyphRun.glyphIndices,
			m_glyphRun.glyphAdvances,
			m_glyphRun.glyphOffsets,
			m_glyphRun.glyphCount,
			m_glyphRun.isSideways,
			m_glyphRun.bidiLevel % 2,
			m_geometrySink.Get()
		);

		if (FAILED(check)) {
			ErrorLogger::logError("(CustomText::createGeometrySink) Failed creating the geometry sink based on the text font!\n", check);
		}
		else
		{
			check = m_geometrySink.Get()->Close();
			if (FAILED(check)) {
				ErrorLogger::logError("(CustomText::createGeometrySink) Failed closing the geometry sink!\n", check);
			}
		}
    }
    return SUCCEEDED(check);
}

void CustomText::convertWstringToGlyph()
{
	uint32 glyphCount = m_text.length();
	std::vector<uint32> str32(glyphCount);
	for (uint32 i = 0; i < glyphCount; i++) {
		str32[i] = m_text[i];
	}

	m_glyphRun.fontFace = FontLoader::getInstance()->getFontFace(m_textFormat->getFontName());

	std::vector<uint16> m_glyphIndices = std::vector<uint16>(glyphCount);
	m_glyphRun.fontFace->GetGlyphIndices(str32.data(), glyphCount, m_glyphIndices.data());
	std::vector<DWRITE_GLYPH_OFFSET> m_glyphOffsets = std::vector<DWRITE_GLYPH_OFFSET>(glyphCount);
	float EMSize = m_textFormat->getFontSize() * (96.0f / 72);

	m_glyphRun.fontEmSize = EMSize;
	m_glyphRun.glyphCount = glyphCount;
	m_glyphRun.glyphIndices = m_glyphIndices.data();
	m_glyphRun.glyphAdvances = nullptr;
	m_glyphRun.glyphOffsets = m_glyphOffsets.data();
	m_glyphRun.isSideways = false;
	m_glyphRun.bidiLevel = 0;
}

bool CustomText::createTransformedGeometry()
{
	// Transform the geometry based on the baseline
	D2D1::Matrix3x2F const translation = D2D1::Matrix3x2F(
		1.0f, 0.0f,
		0.0f, 1.0f,
		0.0f, 0.0f
	);

	HRESULT check = Graphics2DFactory::CreateTransformedGeometry(m_pathGeometry.Get(), &translation, &m_transformedGeometry);
	if (FAILED(check)) {
		ErrorLogger::logError("(CustomText::createTransformedGeometry) Failed creating a transformed geometry!\n", check);
	}

	return SUCCEEDED(check);
}

DynamicBrush& CustomText::getFillBrush()
{
	return m_textBrush;
}

DynamicBrush& CustomText::getOutlineBrush()
{
	return m_outlineBrush;
}

void CustomText::draw(const D2D1::Matrix3x2F& transform)
{
	//setAbsolutePosition(500.0f,500.0f);
	if(m_pathGeometry != nullptr){
		// Outline
		if (m_outlineWidth > 0.f && !m_outlineBrush.isNull()){
			Graphics2D::DrawGeometry(m_transformedGeometry.Get(), m_outlineBrush.getBrush(), m_outlineWidth);
		}

		// Fill shape
		if (!m_textBrush.isNull()){
			Graphics2D::FillGeometry(m_transformedGeometry.Get(), m_textBrush.getBrush());
		}
	}
}

void CustomText::setDefeatStyle()
{
}

void CustomText::setVictoryStyle()
{
}

CustomText::CustomText(GridPosition position, std::shared_ptr<TextFormat> textFormat, std::wstring text, textStyle style) noexcept
{
	UIComponent::setGridPosition(position);
	m_outlineWidth = 50.0f;
	m_textFormat = textFormat;
	m_text = text;

	m_textBrush.setSolidColor(Color(0xffffff, 0.75f));
	m_outlineBrush.setSolidColor(Color(0x8FD3FF, 1.0f));

	this->init();
}

void CustomText::setOutlineColor(Color color)
{
	m_outlineBrush.setSolidColor(color);
}

void CustomText::setTextFillColor(Color color)
{
	m_textBrush.setSolidColor(color);
}

void CustomText::setOutlineWidth(float size)
{
	m_outlineWidth = size;
}

void CustomText::init()
{
	createTextLayout();
	createPathGeometry();
	convertWstringToGlyph();
	createGeometrySink();
	createTransformedGeometry();
	/*
	if (createTextLayout()) {
		if (createPathGeometry()) {
			convertWstringToGlyph();
			if (createGeometrySink()) {
				createTransformedGeometry();
			}
		}
	}
	*/
}


// - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -


CustomTextTest::CustomTextTest()
{
}

CustomTextTest::~CustomTextTest()
{
}


HRESULT CustomTextTest::Initialize(HWND hwndParent)
{
	//creates window
	//creates devices
	//draw 2d content

	HRESULT hr = S_OK;
	return hr;
}


HRESULT CustomTextTest::CreateDeviceIndependentResources()
{
	HRESULT hr = S_OK;

	// Create WIC factory
	// Create Direct2D factory.

	// Create a shared DirectWrite factory.
	// The string to display.
	wszText_ = L"Hello World using   DirectWrite!";
	cTextLength_ = (UINT32)wcslen(wszText_);

	// Create a text format using Gabriola with a font size of 72.
	// This sets the default font, weight, stretch, style, and locale.

	if (SUCCEEDED(hr))
	{
		hr = pDWriteFactory_->CreateTextFormat(
			L"Gabriola",
			NULL,
			DWRITE_FONT_WEIGHT_REGULAR,
			DWRITE_FONT_STYLE_NORMAL,
			DWRITE_FONT_STRETCH_NORMAL,
			72.0f,
			L"en-us",
			&pTextFormat_
		);
	}


	// Center align (horizontally) the text.
	if (SUCCEEDED(hr))
	{
		hr = pTextFormat_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	// Center align (vertically) the text.
	if (SUCCEEDED(hr))
	{
		hr = pTextFormat_->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	}

	// Create a text layout using the text format
	if (SUCCEEDED(hr))
	{
		hr = pDWriteFactory_->CreateTextLayout(
			wszText_,
			cTextLength_,
			pTextFormat_,
			640.0f,
			480.0f,
			&pTextLayout_
		);
	}

	// Format the "DirectWrite" substring to be of font size 100.
	if (SUCCEEDED(hr))
	{
		DWRITE_TEXT_RANGE textRange = { 20,        // Start index where "DirectWrite" appears.
			6 };      // Length of the substring "Direct" in "DirectWrite".
		hr = pTextLayout_->SetFontSize(100.0f, textRange);
	}

	// Format the word "DWrite" to be underlined.
	if (SUCCEEDED(hr))
	{

		DWRITE_TEXT_RANGE textRange = { 20,      // Start index where "DirectWrite" appears.
			11 };    // Length of the substring "DirectWrite".
		hr = pTextLayout_->SetUnderline(TRUE, textRange);
	}

	if (SUCCEEDED(hr))
	{
		// Format the word "DWrite" to be bold.
		DWRITE_TEXT_RANGE textRange = { 20,
			11 };
		hr = pTextLayout_->SetFontWeight(DWRITE_FONT_WEIGHT_BOLD, textRange);
	}

	// Declare a typography pointer.
	IDWriteTypography* pTypography = NULL;

	// Create a typography interface object.
	if (SUCCEEDED(hr))
	{
		hr = pDWriteFactory_->CreateTypography(&pTypography);
	}

	// Set the stylistic set.
	DWRITE_FONT_FEATURE fontFeature = { DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_7,
									   1 };
	if (SUCCEEDED(hr))
	{
		hr = pTypography->AddFontFeature(fontFeature);
	}

	if (SUCCEEDED(hr))
	{
		// Set the typography for the entire string.
		DWRITE_TEXT_RANGE textRange = { 0,
									   cTextLength_ };
		hr = pTextLayout_->SetTypography(pTypography, textRange);
	}

	//SafeRelease(&pTypography);

	return hr;
}


HRESULT CustomTextTest::CreateDeviceResources()
{
	HRESULT hr = S_OK;

	RECT rc;
	GetClientRect(
		hwnd_,
		&rc
	);

	D2D1_SIZE_U size = D2D1::SizeU(
		rc.right - rc.left,
		rc.bottom - rc.top
	);

	if (!pRT_)
	{
		// Create a Direct2D render target.
		hr = pD2DFactory_->CreateHwndRenderTarget(
			D2D1::RenderTargetProperties(),
			D2D1::HwndRenderTargetProperties(
				hwnd_,
				size
			),
			&pRT_
		);

		// Create a black brush.
		if (SUCCEEDED(hr))
		{
			hr = pRT_->CreateSolidColorBrush(
				D2D1::ColorF(
					D2D1::ColorF::Black
				),
				&pBlackBrush_);
		}

		ID2D1Bitmap* pBitmap = NULL;

		// Create the bitmap to be used by the bitmap brush
		if (SUCCEEDED(hr))
		{
			hr = LoadResourceBitmap(
				pRT_,
				pWICFactory_,
				L"Tulip",
				L"Image",
				&pBitmap
			);
		}

		// Create the bitmap brush
		D2D1_BITMAP_BRUSH_PROPERTIES properties = { D2D1_EXTEND_MODE_WRAP, D2D1_EXTEND_MODE_WRAP, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR };
		if (SUCCEEDED(hr))
		{
			hr = pRT_->CreateBitmapBrush(
				pBitmap,
				properties,
				&pBitmapBrush_);
		}

		if (SUCCEEDED(hr))
		{
			// Create the text renderer
		}

		//SafeRelease(&pBitmap);
	}

	return hr;
}

void CustomTextTest::DiscardDeviceResources()
{
	//SafeRelease(&pRT_);
	//SafeRelease(&pBlackBrush_);
	//SafeRelease(&pBitmapBrush_);
	//SafeRelease(&pTextRenderer_);
}

HRESULT CustomTextTest::DrawText()
{
	HRESULT hr = S_OK;

	RECT rc;

	GetClientRect(
		hwnd_,
		&rc);

	D2D1_POINT_2F origin = D2D1::Point2F(
		static_cast<FLOAT>(rc.top / dpiScaleY_),
		static_cast<FLOAT>(rc.left / dpiScaleX_)
	);



	// Draw the text layout using DirectWrite and the CustomTextRenderer class.
	hr = pTextLayout_->Draw(
		NULL,
		pTextRenderer_,  // Custom text renderer.
		origin.x,
		origin.y
	);


	return hr;
}


HRESULT CustomTextTest::DrawD2DContent()
{
	HRESULT hr;

	hr = CreateDeviceResources();

	if (!(pRT_->CheckWindowState() & D2D1_WINDOW_STATE_OCCLUDED))
	{
		pRT_->BeginDraw();

		pRT_->SetTransform(D2D1::IdentityMatrix());

		pRT_->Clear(D2D1::ColorF(D2D1::ColorF::White));

		// Call the DrawText method of this class.
		if (SUCCEEDED(hr))
		{
			hr = DrawText();
		}

		hr = pRT_->EndDraw();
	}

	if (FAILED(hr))
	{
		DiscardDeviceResources();
	}

	return hr;
}

void CustomTextTest::OnResize(UINT width, UINT height)
{
	if (pTextLayout_)
	{
		pTextLayout_->SetMaxWidth(static_cast<FLOAT>(width / dpiScaleX_));
		pTextLayout_->SetMaxHeight(static_cast<FLOAT>(height / dpiScaleY_));
	}

	if (pRT_)
	{
		D2D1_SIZE_U size;
		size.width = width;
		size.height = height;
		pRT_->Resize(size);
	}
}


HRESULT CustomTextTest::LoadResourceBitmap(
	ID2D1RenderTarget* pRT,
	IWICImagingFactory* pIWICFactory,
	PCWSTR resourceName,
	PCWSTR resourceType,
	__deref_out ID2D1Bitmap** ppBitmap
)
{
	HRESULT hr = S_OK;

	IWICBitmapDecoder* pDecoder = NULL;
	IWICBitmapFrameDecode* pSource = NULL;
	IWICStream* pStream = NULL;
	IWICFormatConverter* pConverter = NULL;

	HRSRC imageResHandle = NULL;
	HGLOBAL imageResDataHandle = NULL;
	void* pImageFile = NULL;
	DWORD imageFileSize = 0;

	// Locate the resource handle in our dll
	// Load the resource

	if (SUCCEEDED(hr))
	{
		hr = imageResDataHandle ? S_OK : E_FAIL;
	}

	// Lock it to get a system memory pointer
	pImageFile = LockResource(
		imageResDataHandle
	);

	if (SUCCEEDED(hr))
	{
		hr = pImageFile ? S_OK : E_FAIL;
	}

	// Calculate the size

	if (SUCCEEDED(hr))
	{
		hr = imageFileSize ? S_OK : E_FAIL;
	}

	// Create a WIC stream to map onto the memory
	if (SUCCEEDED(hr))
	{
		hr = pIWICFactory->CreateStream(&pStream);
	}

	// Initialize the stream with the memory pointer and size
	if (SUCCEEDED(hr))
	{
		hr = pStream->InitializeFromMemory(
			reinterpret_cast<BYTE*>(pImageFile),
			imageFileSize
		);
	}

	// Create a decoder for the stream
	if (SUCCEEDED(hr))
	{
		hr = pIWICFactory->CreateDecoderFromStream(
			pStream,
			NULL,
			WICDecodeMetadataCacheOnLoad,
			&pDecoder
		);
	}

	// Create the initial frame
	if (SUCCEEDED(hr))
	{
		hr = pDecoder->GetFrame(
			0,
			&pSource
		);
	}

	// Format convert to 32bppPBGRA -- which Direct2D expects
	if (SUCCEEDED(hr))
	{
		hr = pIWICFactory->CreateFormatConverter(&pConverter);
	}

	if (SUCCEEDED(hr))
	{
		hr = pConverter->Initialize(
			pSource,
			GUID_WICPixelFormat32bppPBGRA,
			WICBitmapDitherTypeNone,
			NULL,
			0.f,
			WICBitmapPaletteTypeMedianCut
		);
	}

	// Create a Direct2D bitmap from the WIC bitmap.
	if (SUCCEEDED(hr))
	{
		hr = pRT->CreateBitmapFromWicBitmap(
			pConverter,
			NULL,
			ppBitmap
		);
	}

	//SafeRelease(&pDecoder);
	//SafeRelease(&pSource);
	//SafeRelease(&pStream);
	//SafeRelease(&pConverter);

	return hr;
}

LRESULT CALLBACK CustomTextTest::WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	if (message == WM_CREATE)
	{
		LPCREATESTRUCT pcs = (LPCREATESTRUCT)lParam;
		CustomText* pCustomText = (CustomText*)pcs->lpCreateParams;

		::SetWindowLongPtrW(
			hwnd,
			GWLP_USERDATA,
			PtrToUlong(pCustomText));

		return 1;
	}

	CustomTextTest* pCustomText = reinterpret_cast<CustomTextTest*>(
		::GetWindowLongPtr(hwnd, GWLP_USERDATA));

	if (pCustomText)
	{
		switch (message)
		{
		case WM_SIZE:
		{
			UINT width = LOWORD(lParam);
			UINT height = HIWORD(lParam);
			pCustomText->OnResize(width, height);
		}
		return 0;

		case WM_PAINT:
		case WM_DISPLAYCHANGE:
		{
			PAINTSTRUCT ps;
			BeginPaint(hwnd, &ps);
			pCustomText->DrawD2DContent(
			);
			EndPaint(
				hwnd,
				&ps
			);
		}
		return 0;

		case WM_DESTROY:
		{
			PostQuitMessage(0);
		}
		return 1;
		}
	}
	return DefWindowProc(
		hwnd,
		message,
		wParam,
		lParam
	);
}

// - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

CustomTextRenderer::CustomTextRenderer(
	ID2D1Factory* pD2DFactory,
	ID2D1HwndRenderTarget* pRT,
	ID2D1SolidColorBrush* pOutlineBrush,
	ID2D1BitmapBrush* pFillBrush
)
	:
	cRefCount_(0),
	pD2DFactory_(pD2DFactory),
	pRT_(pRT),
	pOutlineBrush_(pOutlineBrush),
	pFillBrush_(pFillBrush)
{
	pD2DFactory_->AddRef();
	pRT_->AddRef();
	pOutlineBrush_->AddRef();
	pFillBrush_->AddRef();
}

CustomTextRenderer::~CustomTextRenderer()
{
	//SafeRelease(&pD2DFactory_);
	//SafeRelease(&pRT_);
	//SafeRelease(&pOutlineBrush_);
	//SafeRelease(&pFillBrush_);
}


IFACEMETHODIMP CustomTextRenderer::DrawGlyphRun(
	__maybenull void* clientDrawingContext,
	FLOAT baselineOriginX,
	FLOAT baselineOriginY,
	DWRITE_MEASURING_MODE measuringMode,
	__in DWRITE_GLYPH_RUN const* glyphRun,
	__in DWRITE_GLYPH_RUN_DESCRIPTION const* glyphRunDescription,
	IUnknown* clientDrawingEffect
)
{
	HRESULT hr = S_OK;

	// Create the path geometry.
	ID2D1PathGeometry* pPathGeometry = NULL;
	hr = pD2DFactory_->CreatePathGeometry(
		&pPathGeometry
	);

	// Write to the path geometry using the geometry sink.
	ID2D1GeometrySink* pSink = NULL;
	if (SUCCEEDED(hr))
	{
		hr = pPathGeometry->Open(
			&pSink
		);
	}

	// Get the glyph run outline geometries back from DirectWrite and place them within the
	// geometry sink.
	if (SUCCEEDED(hr))
	{
		hr = glyphRun->fontFace->GetGlyphRunOutline(
			glyphRun->fontEmSize,
			glyphRun->glyphIndices,
			glyphRun->glyphAdvances,
			glyphRun->glyphOffsets,
			glyphRun->glyphCount,
			glyphRun->isSideways,
			glyphRun->bidiLevel % 2,
			pSink
		);
	}

	// Close the geometry sink
	if (SUCCEEDED(hr))
	{
		hr = pSink->Close();
	}

	// Initialize a matrix to translate the origin of the glyph run.
	D2D1::Matrix3x2F const matrix = D2D1::Matrix3x2F(
		1.0f, 0.0f,
		0.0f, 1.0f,
		baselineOriginX, baselineOriginY
	);

	// Create the transformed geometry
	ID2D1TransformedGeometry* pTransformedGeometry = NULL;
	if (SUCCEEDED(hr))
	{
		hr = pD2DFactory_->CreateTransformedGeometry(
			pPathGeometry,
			&matrix,
			&pTransformedGeometry
		);
	}

	// Draw the outline of the glyph run
	pRT_->DrawGeometry(
		pTransformedGeometry,
		pOutlineBrush_
	);

	// Fill in the glyph run
	pRT_->FillGeometry(
		pTransformedGeometry,
		pFillBrush_
	);

	//SafeRelease(&pPathGeometry);
	//SafeRelease(&pSink);
	//SafeRelease(&pTransformedGeometry);

	return hr;
}

IFACEMETHODIMP CustomTextRenderer::IsPixelSnappingDisabled(
	__maybenull void* clientDrawingContext,
	__out BOOL* isDisabled
)
{
	*isDisabled = FALSE;
	return S_OK;
}

IFACEMETHODIMP CustomTextRenderer::GetCurrentTransform(
	__maybenull void* clientDrawingContext,
	__out DWRITE_MATRIX* transform
)
{
	//forward the render target's transform
	pRT_->GetTransform(reinterpret_cast<D2D1_MATRIX_3X2_F*>(transform));
	return S_OK;
}

IFACEMETHODIMP CustomTextRenderer::GetPixelsPerDip(
	__maybenull void* clientDrawingContext,
	__out FLOAT* pixelsPerDip
)
{
	*pixelsPerDip = 1.0f;
	return S_OK;
}

IFACEMETHODIMP CustomTextRenderer::QueryInterface(
	IID const& riid,
	void** ppvObject
)
{
	if (__uuidof(IDWriteTextRenderer) == riid)
	{
		*ppvObject = this;
	}
	else if (__uuidof(IDWritePixelSnapping) == riid)
	{
		*ppvObject = this;
	}
	else if (__uuidof(IUnknown) == riid)
	{
		*ppvObject = this;
	}
	else
	{
		*ppvObject = NULL;
		return E_FAIL;
	}

	this->AddRef();

	return S_OK;
}