#include "pch.h"
#include "FancyText.h"
#include "FontLoader.h"

bool FancyText::createTextLayout()
{
	HRESULT check = FontLoader::getInstance()->getTextFactory()->CreateTextLayout(
		this->m_text.c_str(),
		(UINT32)m_text.length(),
		this->m_format.Get(),
		this->m_gridPosition.getAbsolutePosition().m_width,
		this->m_gridPosition.getAbsolutePosition().m_height,
		&m_layout
	);

	if (FAILED(check))	{
		ErrorLogger::logError("(FancyText::createTextLayout) Failed creating the text layout!", check);
	}
	return false;
}

bool FancyText::createPathGeometry()
{
	HRESULT check = Graphics2DFactory::CreatePathGeometry(&m_pathGeometry);
	if (FAILED(check)){
		ErrorLogger::logError("(FancyText::createPathGeometry) Failed using the 2Dfactory to create a pathGeometry!\n", check);
	}

    return SUCCEEDED(check);
    /*
	else
	{
		HRESULT check = m_pathGeometry->Open(&m_geometrySink);
		if (FAILED(check)) {
			ErrorLogger::logError("(FancyText::createPathGeometry) Failed opening the geometry sink!\n", check);
		}
		else
		{
			float pointSize = (m_textFormat->getFontSize() / 72.0f) * 96.0f;
			UINT16* pGlyphIndices = new UINT16[m_text.length()];

			HRESULT check = FontLoader::getInstance()->getFontFace(m_textFormat->getFontName())->GetGlyphRunOutline(
				pointSize,
				pGlyphIndices,
				NULL,
				NULL,
				m_text.length(),
				FALSE,
				FALSE,
				&m_geometrySink);

			if (FAILED(check)) {
				ErrorLogger::logError("(FancyText::createPathGeometry) Failed opening the geometry sink!\n", check);
			}
			else
			{
				HRESULT check = m_geometrySink->Close();
				if (FAILED(check)) {
					ErrorLogger::logError("(FancyText::createPathGeometry) Failed closing the sink!\n", check);
				}
			}
		}
	}
    */
}

bool FancyText::createGeometrySink()
{
    HRESULT check = m_pathGeometry->Open(&m_geometrySink);
    if (FAILED(check)) {
        ErrorLogger::logError("(FancyText::createGeometrySink) Failed opening the geometry sink!\n", check);
    }
    else
    {
        // Get the glyph run outline geometries back from DirectWrite 
        // and place them within the geometry sink.
        check = FontLoader::getInstance()->getFontFace(m_textFormat->getFontName())->GetGlyphRunOutline(

        );

        if (FAILED(check)) {
            ErrorLogger::logError("(FancyText::createGeometrySink) Failed opening the geometry sink!\n", check);
        }
        else
        {
            check = m_geometrySink.Get()->Close();
            if (FAILED(check)) {
                ErrorLogger::logError("(FancyText::createGeometrySink) Failed closing the geometry sink!\n", check);
            }
        }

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
                m_geometrySink.Get());
        }
    }
    return SUCCEEDED(check);
}

bool FancyText::createTransformedGeometry()
{
	/*
	ID2D1TransformedGeometry* pTransformedGeometry = NULL;
	if (SUCCEEDED(hr))
	{
    hr = pD2DFactory_->CreateTransformedGeometry(
        pPathGeometry,
        &matrix,
        &pTransformedGeometry
        );
	}
	*/
	return false;
}

void FancyText::draw(const D2D1::Matrix3x2F& transform)
{
	if (m_drawOutline) {
		Graphics2D::DrawGeometry(m_pathGeometry.Get(), m_brush.Get(), m_outlineWidth);
	}

	Graphics2D::FillGeometry(m_pathGeometry.Get(), m_brush.Get());
}

FancyText::FancyText(GridPosition position = GridPosition(), std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(), std::wstring text = L"Text holder", textStyle style = textStyle::Custom) noexcept
{
	m_drawOutline = true;
	m_outlineWidth = 5.0f;

    if (createPathGeometry()) {
        if (createGeometrySink()) {
            //we have gemoetry!
        }
    }

        // Get the glyph run outline geometries back from DirectWrite 
        // and place them within the geometry sink.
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
                sink.Get());
        }
    }
}
