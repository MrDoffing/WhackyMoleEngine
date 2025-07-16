#include "pch.h"
#include "Text2D.h"
#include "graphics.h"
#include "Graphics2D.h"
#include "Graphics2DFactory.h"

HRESULT Text2D::CreateTextLayout(WCHAR const* string, UINT32 stringLength, IDWriteTextFormat* textFormat, FLOAT maxWidth, FLOAT maxHeight, IDWriteTextLayout** textLayout)
{
    Graphics::lockDC();
    auto ret = Graphics::getInstance()->getDirectWriteFactory()->CreateTextLayout(string, stringLength, textFormat, maxWidth, maxHeight, textLayout);
    Graphics::unlockDC();
    return ret;
}

HRESULT Text2D::CreateTextFormat(WCHAR const* fontFamilyName, IDWriteFontCollection* fontCollection, DWRITE_FONT_WEIGHT fontWeight, DWRITE_FONT_STYLE fontStyle, DWRITE_FONT_STRETCH fontStretch, FLOAT fontSize, WCHAR const* localeName, IDWriteTextFormat** textFormat)
{
    Graphics::lockDC();
    auto ret = Graphics::getInstance()->getDirectWriteFactory()->CreateTextFormat(fontFamilyName, fontCollection, fontWeight, fontStyle, fontStretch, fontSize, localeName, textFormat);
    Graphics::unlockDC();
    return ret;
}

HRESULT Text2D::CreateFontFileReference(WCHAR const* filePath, FILETIME const* lastWriteTime, IDWriteFontFile** fontFile)
{
    Graphics::lockDC();
    auto ret = Graphics::getInstance()->getDirectWriteFactory()->CreateFontFileReference(filePath, lastWriteTime, fontFile);
    Graphics::unlockDC();
    return ret;
}

HRESULT Text2D::CreateFontSetBuilder(IDWriteFontSetBuilder1** fontSetBuilder)
{
    Graphics::lockDC();
    auto ret = Graphics::getInstance()->getDirectWriteFactory()->CreateFontSetBuilder(fontSetBuilder);
    Graphics::unlockDC();
    return ret;
}

HRESULT Text2D::CreateFontCollectionFromFontSet(IDWriteFontSet* fontSet, IDWriteFontCollection1** fontCollection)
{
    Graphics::lockDC();
    auto ret = Graphics::getInstance()->getDirectWriteFactory()->CreateFontCollectionFromFontSet(fontSet, fontCollection);
    Graphics::unlockDC();
    return ret;
}

IFACEMETHODIMP Text2D::DrawGlyphRun(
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
    hr = Graphics::getInstance()->get2Dfactory()->CreatePathGeometry(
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
        hr = Graphics::getInstance()->get2Dfactory()->CreateTransformedGeometry(
            pPathGeometry,
            &matrix,
            &pTransformedGeometry
        );
    }

    // Draw the outline of the glyph run
    //Graphics2D::DrawGeometry(pTransformedGeometry, pOutlineBrush_);

    // Fill in the glyph run
    //Graphics2D::DrawGeometry(pTransformedGeometry,pFillBrush_);

    //SafeRelease(&pPathGeometry);
    //SafeRelease(&pSink);
    //SafeRelease(&pTransformedGeometry);

    return hr;
}

IFACEMETHODIMP Text2D::DrawUnderline(
    __maybenull void* clientDrawingContext,
    FLOAT baselineOriginX,
    FLOAT baselineOriginY,
    __in DWRITE_UNDERLINE const* underline,
    IUnknown* clientDrawingEffect
)
{
    HRESULT hr;

    D2D1_RECT_F rect = D2D1::RectF(
        0,
        underline->offset,
        underline->width,
        underline->offset + underline->thickness
    );

    ID2D1RectangleGeometry* pRectangleGeometry = NULL;
    hr = Graphics::getInstance()->get2Dfactory()->CreateRectangleGeometry(
        &rect,
        &pRectangleGeometry
    );

    // Initialize a matrix to translate the origin of the underline
    D2D1::Matrix3x2F const matrix = D2D1::Matrix3x2F(
        1.0f, 0.0f,
        0.0f, 1.0f,
        baselineOriginX, baselineOriginY
    );

    ID2D1TransformedGeometry* pTransformedGeometry = NULL;
    if (SUCCEEDED(hr))
    {
        hr = Graphics::getInstance()->get2Dfactory()->CreateTransformedGeometry(
            pRectangleGeometry,
            &matrix,
            &pTransformedGeometry
        );
    }

    // Draw the outline of the rectangle
   // Draw the outline of the glyph run
    //Graphics2D::DrawGeometry(pTransformedGeometry, pOutlineBrush_);

    // Fill in the glyph run
    //Graphics2D::DrawGeometry(pTransformedGeometry,pFillBrush_);

    //SafeRelease(&pRectangleGeometry);
    //SafeRelease(&pTransformedGeometry);

    return S_OK;
}


IFACEMETHODIMP Text2D::DrawStrikethrough(
    __maybenull void* clientDrawingContext,
    FLOAT baselineOriginX,
    FLOAT baselineOriginY,
    __in DWRITE_STRIKETHROUGH const* strikethrough,
    IUnknown* clientDrawingEffect
)
{
    HRESULT hr;

    D2D1_RECT_F rect = D2D1::RectF(
        0,
        strikethrough->offset,
        strikethrough->width,
        strikethrough->offset + strikethrough->thickness
    );

    ID2D1RectangleGeometry* pRectangleGeometry = NULL;
    hr = Graphics::getInstance()->get2Dfactory()->CreateRectangleGeometry(
        &rect,
        &pRectangleGeometry
    );

    // Initialize a matrix to translate the origin of the strikethrough
    D2D1::Matrix3x2F const matrix = D2D1::Matrix3x2F(
        1.0f, 0.0f,
        0.0f, 1.0f,
        baselineOriginX, baselineOriginY
    );

    ID2D1TransformedGeometry* pTransformedGeometry = NULL;
    if (SUCCEEDED(hr))
    {
        hr = Graphics::getInstance()->get2Dfactory()->CreateTransformedGeometry(
            pRectangleGeometry,
            &matrix,
            &pTransformedGeometry
        );
    }

    // Draw the outline of the rectangle
   // Draw the outline of the glyph run
    //Graphics2D::DrawGeometry(pTransformedGeometry, pOutlineBrush_);

    // Fill in the glyph run
    //Graphics2D::DrawGeometry(pTransformedGeometry,pFillBrush_);

    //SafeRelease(&pRectangleGeometry);
    //SafeRelease(&pTransformedGeometry);

    return S_OK;
}

float Text2D::convertPointSizeToDIP(float points)
{
    return (points / 72.0f) * 96.0f;
}


