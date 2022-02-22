#pragma once
#include "errorLogger.h"

#define PATH_FONTS L"\\Assets\\UI\\Fonts\\"

//Hey I will do this at some point
//https://docs.microsoft.com/en-us/windows/win32/directwrite/custom-font-sets-win10#creating-a-font-set-using-arbitrary-fonts-in-the-local-file-system

class FontLoader
{
private:
	struct fontInformation
	{
		std::wstring fontFile;
		std::wstring fontName;
	};

	// When we want to add a new font to the program, 
	// thier file name has to be added here.
	static const unsigned int m_numberOfFiles = 7;
	const fontInformation m_fontFiles[m_numberOfFiles]
	{
		L"gogono-cocoa-mochi.regular.ttf",
		L"blok.heavy.ttf",
		L"luckiest-guy.regular.ttf",
		L"sofija.regular.ttf",
		L"blogger-sans.regular.ttf",
		L"lekton.bold.ttf",
		L"lekton.regular.ttf",
	};

	const std::wstring m_fontNames[6]
	{
		L"Gogono Cocoa Mochi",
		L"Blok",
		L"Luckiest Guy",
		L"Sofija",
		L"Blogger Sans",
		L"Lekton",
	};

	// The instance
	static FontLoader m_this;

	// The basic build components for loading in font files
	Microsoft::WRL::ComPtr<IDWriteFactory5> m_textFactory;
	Microsoft::WRL::ComPtr<IDWriteFontSetBuilder1> m_fontBuilder;

	// We also need somewhere to store each font file which is loaded in
	// Make into an array/list of some sort
	//std::vector<Microsoft::WRL::ComPtr<IDWriteFontFile>> m_fontFiles;
	Microsoft::WRL::ComPtr<IDWriteFontSet> m_fontSet;

	bool createTextFactory();
	bool createFontBuilder();
	std::wstring getFontFilePath(std::wstring file);
	void loadInFontFiles();
	void createCustomFontSet();
public:
	FontLoader();
	~FontLoader();

	static FontLoader* getInstance();
	static IDWriteFactory5* getTextFactory();
};