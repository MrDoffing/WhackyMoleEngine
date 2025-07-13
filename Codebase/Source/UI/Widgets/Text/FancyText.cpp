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
		//stupid text to glyph conversion is stupid.
		float pointSize = (m_textFormat->getFontSize() / 72.0f) * 96.0f;

		//I need to turn each character into an ASCII so that it then can be found in the font glyph table or whatever
		UINT* pCodePoints = new UINT[m_text.length()];
		UINT16* glyphIndices = new UINT16[m_text.length()];
		ZeroMemory(pCodePoints, sizeof(UINT) * m_text.length());
		ZeroMemory(glyphIndices, sizeof(UINT16) * m_text.length());
		for (int i = 0; i < m_text.length(); ++i)
		{
			pCodePoints[i] = m_text.at(i);
		}
		FontLoader::getInstance()->getFontFace(m_textFormat->getFontName())->GetGlyphIndicesW(pCodePoints, m_text.length(), glyphIndices);

        // and place them within the geometry sink.
        check = FontLoader::getInstance()->getFontFace(m_textFormat->getFontName())->GetGlyphRunOutline(
			pointSize,
			glyphIndices,
			nullptr,
			nullptr,
			m_text.length(),
			false,
			false,
			m_geometrySink.Get()
        );

		//dirty clean-up
		if (pCodePoints)
		{
			delete[] pCodePoints;
			pCodePoints = NULL;
		}

		if (glyphIndices)
		{
			delete[] glyphIndices;
			glyphIndices = NULL;
		}


        if (FAILED(check)) {
            ErrorLogger::logError("(FancyText::createGeometrySink) Failed creating the geometry sink based on the text font!\n", check);
        }
        else
        {
            check = m_geometrySink.Get()->Close();
            if (FAILED(check)) {
                ErrorLogger::logError("(FancyText::createGeometrySink) Failed closing the geometry sink!\n", check);
            }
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

bool FancyText::createTextGeometry()
{
	bool created = false;
	if (createPathGeometry()) {
		if (createGeometrySink()) {
			created = true;
		}
	}

	return created;
}

DynamicBrush& FancyText::getFillBrush()
{
	return m_textBrush;
}

DynamicBrush& FancyText::getOutlineBrush()
{
	return m_outlineBrush;
}

void FancyText::draw(const D2D1::Matrix3x2F& transform)
{
	if(m_pathGeometry != nullptr){
		// Outline
		if (m_outlineWidth > 0.f && !m_outlineBrush.isNull()){
			Graphics2D::DrawGeometry(m_pathGeometry.Get(), m_outlineBrush.getBrush(), m_outlineWidth);
		}

		// Fill shape
		if (!m_textBrush.isNull()){
			Graphics2D::FillGeometry(m_pathGeometry.Get(), m_textBrush.getBrush());
		}
	}
}

void FancyText::setDefeatStyle()
{
}

void FancyText::setVictoryStyle()
{
}

FancyText::FancyText(GridPosition position, std::shared_ptr<TextFormat> textFormat, std::wstring text, textStyle style) noexcept
{
	m_drawOutline = true;
	m_outlineWidth = 5.0f;
	m_textFormat = textFormat;
	m_text = text;

	m_textBrush.setSolidColor(Color(0xffffff, 0.75f));
	m_outlineBrush.setSolidColor(Color(0x8FD3FF, 1.0f));

	this->m_format = this->m_textFormat->GetFormat();
	this->m_gridPosition = position;

	createTextGeometry();
}

void FancyText::setOutlineColor(Color color)
{
	m_outlineBrush.setSolidColor(color);
}

void FancyText::setTextFillColor(Color color)
{
	m_textBrush.setSolidColor(color);
}

void FancyText::setOutlineWidth(float size)
{
	m_outlineWidth = size;
}
