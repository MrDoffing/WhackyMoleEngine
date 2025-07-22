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



