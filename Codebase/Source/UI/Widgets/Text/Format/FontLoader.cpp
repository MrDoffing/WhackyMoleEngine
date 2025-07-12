#include "pch.h"
#include "FontLoader.h"
#include "ErrorLogger.h"

FontLoader FontLoader::m_this;

bool FontLoader::createTextFactory()
{
	HRESULT check = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory5), &m_textFactory);
	if (FAILED(check))
	{
		ErrorLogger::logError("(FontLoader::createTextFactory) Failed creating the textFactory! Are we using a older windows version?\n", check);
	}
	return SUCCEEDED(check);
}

bool FontLoader::createFontBuilder()
{
	HRESULT check = m_textFactory->CreateFontSetBuilder(&m_fontBuilder);
	if (FAILED(check))
	{
		ErrorLogger::logError("(FontLoader::createFontBuilder) Failed creating the fontBuilder! Are we using a older windows version?\n", check);
	}
	return SUCCEEDED(check);
}

std::wstring FontLoader::getFontFilePath(std::wstring file)
{
	std::wstring FilePath;

	//Get current directory
	TCHAR NPath[MAX_PATH];
	GetCurrentDirectory(MAX_PATH, NPath);
	FilePath.append(NPath);

	//Get provided font file
	FilePath.append(PATH_FONTS);
	FilePath.append(file);

	return FilePath;
}

void FontLoader::loadInFontFiles()
{
	// For each file we are planning on loading in
	for (size_t i = 0; i < m_numberOfFiles; i++)
	{
		IDWriteFontFile* pFontFile;
		std::wstring filepath = getFontFilePath(m_fontFiles[i].fontFile);
		HRESULT check = m_textFactory->CreateFontFileReference(filepath.c_str(), nullptr, &pFontFile);
		if (FAILED(check))
		{
			ErrorLogger::logError("(FontLoader::loadInFontFiles) Failed creating a refrence to the font file!\n", check);
		}
		else
		{
			// Add the created font file to the font file builder
			HRESULT build = m_fontBuilder->AddFontFile(pFontFile);
			if (FAILED(build))
			{
				ErrorLogger::logError("(FontLoader::loadInFontFiles) Failed storing the font file. Are we using an older windows version?\n", check);
			}
		}
	}
}

bool FontLoader::createCustomFontSet()
{
	HRESULT check = m_fontBuilder->CreateFontSet(&m_fontSet);
	if (FAILED(check))
	{
		ErrorLogger::logError("(FontLoader::createCustomFontSet) Failed creating the custom fontset. Are we missing fonts?\n", check);
	}
	return SUCCEEDED(check);
}

bool FontLoader::createFontFaces()
{
	Microsoft::WRL::ComPtr<IDWriteFontFaceReference> m_fontFaceReference = NULL;
	Microsoft::WRL::ComPtr<IDWriteFontFace3> m_fontFace = NULL;
	HRESULT check = S_OK;

	for (size_t i = 0; i < m_numberOfFiles; i++)
	{
		check = getInstance()->m_fontSet->GetFontFaceReference(i, &m_fontFaceReference);
		if (FAILED(check)) {
			ErrorLogger::logError("(FontLoader::getFontFace) Failed creating a font face refrence!\n", check);
		}
		else
		{
			check = m_fontFaceReference->CreateFontFace(&m_fontFace);
			if (FAILED(check)) {
				ErrorLogger::logError("(FontLoader::getFontFace) Failed creating a font face!\n", check);
			}
			else
			{
				m_fonts.push_back(m_fontFace);
			}
		}
	}
	return SUCCEEDED(check);
}

void FontLoader::createCustomFontCollection()
{
	HRESULT check = m_textFactory->CreateFontCollectionFromFontSet(m_fontSet.Get(), &m_fontCollection);
	if (FAILED(check))
	{
		ErrorLogger::logError("(FontLoader::createCustomFontCollection) Failed creating the font collection!\n", check);
	}
}


FontLoader::FontLoader()
{
}

FontLoader::~FontLoader()
{
}

void FontLoader::initilize()
{
	// We need to make sure we have a factory or builder first
	// before we load in the fonts.
	if (createTextFactory())
	{
		if (createFontBuilder())
		{
			loadInFontFiles();
			// Once all files have been read in we want to create a custom fontset
			// Which we then will use to create a font collection,
			// which we then will use to access the fonts
			if (createCustomFontSet())
			{
				createFontFaces();				//used for fancy text
				createCustomFontCollection();	//used for regular text
			}
		}
	}
}

FontLoader* FontLoader::getInstance()
{
	return &m_this;
}

IDWriteFactory5* FontLoader::getTextFactory()
{
	return getInstance()->m_textFactory.Get();
}

IDWriteFontCollection1* FontLoader::getFontCollection()
{
	return getInstance()->m_fontCollection.Get();
}

IDWriteFontFace3* FontLoader::getFontFace(std::wstring fontName)
{
	Microsoft::WRL::ComPtr<IDWriteFontFaceReference> m_fontFaceReference = NULL;
	Microsoft::WRL::ComPtr<IDWriteFontFace3> m_fontFace = NULL;

	//Find the font we want
	UINT32 font = 0;
	for (size_t i = 0; i < m_numberOfFiles; i++)
	{
		if (getInstance()->m_fontFiles[i].fontName == fontName) {
			m_fontFace = getInstance()->m_fonts.at(i);
		}
	}

	return m_fontFace.Get();
}
