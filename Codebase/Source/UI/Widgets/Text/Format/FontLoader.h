#pragma once
#include "UIFonts.h"

#define PATH_FONTS L"\\Assets\\UI\\Fonts\\"

//Hey I will do this at some point
//https://docs.microsoft.com/en-us/windows/win32/directwrite/custom-font-sets-win10#creating-a-font-set-using-arbitrary-fonts-in-the-local-file-system

class FontLoader
{
private:
	// The instance
	static FontLoader m_this;

	struct fontInformation
	{
		std::wstring fontFile;
		std::wstring fontName;
	};

	// When we want to add a new font to the program, 
	// thier file name together with that the has to be added here.
	//std::vector<Microsoft::WRL::ComPtr<IDWriteFontFile>> m_fonts;
	std::vector<Microsoft::WRL::ComPtr<IDWriteFontFace3>> m_fonts;

	static const unsigned int m_numberOfFiles = 11;
	const fontInformation m_fontFiles[m_numberOfFiles]
	{
		{L"gogono-cocoa-mochi.regular.ttf", UIFonts::Fonts::GogonoCocoaMochi},
		{L"blok.heavy.ttf", UIFonts::Fonts::Blok},
		{L"luckiest-guy.regular.ttf", UIFonts::Fonts::LuckiestGuy},
		{L"sofija.regular.ttf", UIFonts::Fonts::Sofija},
		{L"blogger-sans.regular.ttf",UIFonts::Fonts::BloggerSans},
		{L"lekton.bold.ttf", UIFonts::Fonts::Lekton},
		{L"lekton.regular.ttf", UIFonts::Fonts::Lekton},
		{L"LilitaOne-Regular.ttf", UIFonts::Fonts::LilitaOne},
		{L"Jalnan2TTF.ttf", UIFonts::Fonts::Jalnan},
		{L"futomaru401.ttf", UIFonts::Fonts::Futomaru},
		{L"ZCOOLQingKeHuangYou-Regular.ttf", UIFonts::Fonts::QingKeHuangYou},
	};

	// The basic build components for loading in font files
	Microsoft::WRL::ComPtr<IDWriteFactory5> m_textFactory;
	Microsoft::WRL::ComPtr<IDWriteFontSetBuilder1> m_fontBuilder;
	Microsoft::WRL::ComPtr<IDWriteFontSet> m_fontSet;
	Microsoft::WRL::ComPtr<IDWriteFontCollection1> m_fontCollection;

	std::wstring getFontFilePath(std::wstring file);
	bool createTextFactory();
	bool createFontBuilder();
	void loadInFontFiles();
	bool createCustomFontSet();
	bool createFontFaces();
	void createCustomFontCollection();
	FontLoader();
public:
	~FontLoader();

	void initilize();
	static FontLoader* getInstance();
	static IDWriteFactory5* getTextFactory();
	static IDWriteFontCollection1* getFontCollection();
	static IDWriteFontFace3* getFontFace(std::wstring fontName);
};