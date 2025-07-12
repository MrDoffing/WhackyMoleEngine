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
	else
	{
		HRESULT check = m_pathGeometry->Open(&m_gemetrySink);
		if (FAILED(check)) {
			ErrorLogger::logError("(FancyText::createPathGeometry) Failed opening the geometry sink!\n", check);
		}
		else
		{
			m_layout.Get()
			HRESULT check = glyphRun->fontFace->GetGlyphRunOutline(
				glyphRun->fontEmSize,
				glyphRun->glyphIndices,
				glyphRun->glyphAdvances,
				glyphRun->glyphOffsets,
				glyphRun->glyphCount,
				glyphRun->isSideways,
				glyphRun->bidiLevel % 2,
				m_gemetrySink
			);
		}
	}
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
}
