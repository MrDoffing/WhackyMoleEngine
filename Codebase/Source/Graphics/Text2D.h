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
};

