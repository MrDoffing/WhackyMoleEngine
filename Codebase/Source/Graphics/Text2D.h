#pragma once

class Text2D : public IDWriteTextRenderer
{
public:

    static HRESULT CreateTextLayout(
        WCHAR const* string,
        UINT32            stringLength,
        IDWriteTextFormat* textFormat,
        FLOAT             maxWidth,
        FLOAT             maxHeight,
        IDWriteTextLayout** textLayout
    );

    static HRESULT CreateTextFormat(
        WCHAR const* fontFamilyName,
        IDWriteFontCollection* fontCollection,
        DWRITE_FONT_WEIGHT    fontWeight,
        DWRITE_FONT_STYLE     fontStyle,
        DWRITE_FONT_STRETCH   fontStretch,
        FLOAT                 fontSize,
        WCHAR const* localeName,
        IDWriteTextFormat** textFormat
    );

        
    static HRESULT CreateFontFileReference(
        WCHAR const* filePath,
        FILETIME const* lastWriteTime,
        IDWriteFontFile** fontFile
    );

    static HRESULT CreateFontSetBuilder(
        IDWriteFontSetBuilder1** fontSetBuilder
    );

    static HRESULT CreateFontCollectionFromFontSet(
        IDWriteFontSet* fontSet,
        IDWriteFontCollection1** fontCollection
    );


    IFACEMETHOD(DrawGlyphRun)(
        __maybenull void* clientDrawingContext,
        FLOAT baselineOriginX,
        FLOAT baselineOriginY,
        DWRITE_MEASURING_MODE measuringMode,
        __in DWRITE_GLYPH_RUN const* glyphRun,
        __in DWRITE_GLYPH_RUN_DESCRIPTION const* glyphRunDescription,
        IUnknown* clientDrawingEffect
        );

    IFACEMETHOD(DrawUnderline)(
        __maybenull void* clientDrawingContext,
        FLOAT baselineOriginX,
        FLOAT baselineOriginY,
        __in DWRITE_UNDERLINE const* underline,
        IUnknown* clientDrawingEffect
        );

    IFACEMETHOD(DrawStrikethrough)(
        __maybenull void* clientDrawingContext,
        FLOAT baselineOriginX,
        FLOAT baselineOriginY,
        __in DWRITE_STRIKETHROUGH const* strikethrough,
        IUnknown* clientDrawingEffect
        );

    float convertPointSizeToDIP(float points);
};

