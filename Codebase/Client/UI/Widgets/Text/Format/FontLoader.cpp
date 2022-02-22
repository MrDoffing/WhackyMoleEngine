#include "pch.h"
#include "FontLoader.h"

bool FontLoader::createTextFactory()
{
	bool created = true;
	HRESULT check = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory5), reinterpret_cast<IUnknown**>(m_textFactory.Get()));
	if (FAILED(check))
	{
		created = false;
		ErrorLogger::logError("(FontLoader::createTextFactory) Failed creating the textFactory! Are we using a older windows version?\n", check);
	}
	return created;
}

bool FontLoader::createFontBuilder()
{
	bool created = true;
	HRESULT check = m_textFactory->CreateFontSetBuilder(m_fontBuilder.GetAddressOf());
	if (FAILED(check))
	{
		created = false;
		ErrorLogger::logError("(FontLoader::createFontBuilder) Failed creating the fontBuilder! Are we using a older windows version?\n", check);
	}
	return created;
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
	// For each file listed somewhere
	for (size_t i = 0; i < m_numberOfFiles; i++)
	{
		// Create a font file refrence using the file path
		std::wstring filepath = getFontFilePath(m_fontFiles[i]);
		HRESULT check = m_textFactory->CreateFontFileReference(filepath.c_str(), /* lastWriteTime*/ nullptr, &pFontFile);
	}
	IDWriteFontFile* pFontFile;
	if (SUCCEEDED(hr))
	{
		hr = pDWriteFactory->CreateFontFileReference(pFilePath, /* lastWriteTime*/ nullptr, &pFontFile);
	}

	hr = pFontSetBuilder->AddFontFile(pFontFile);
}

void FontLoader::createCustomFontSet()
{
	IDWriteFontSet* pFontSet;
	hr = pFontSetBuilder->CreateFontSet(&pFontSet);
}

FontLoader::FontLoader()
{
}

FontLoader::~FontLoader()
{
}

FontLoader* FontLoader::getInstance()
{
	return &m_this;
}

IDWriteFactory5* FontLoader::getTextFactory()
{
	return getInstance()->m_textFactory.Get();
}
