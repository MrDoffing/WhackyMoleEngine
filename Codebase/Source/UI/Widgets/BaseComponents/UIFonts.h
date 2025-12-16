#pragma once
#include "pch.h"

// Forward declaration to avoid circular dependencies
class Localization;

/*
Makes it easier to change fonts in the whole code if we keep it in one spot.
For simplicity try using GameUI over Fonts.

If new fonts are added to the project it needs to be included under UIFonts::Fonts
and in the FontLoader.h
*/

namespace UIFonts {
	namespace Fonts {
		const std::wstring LilitaOne = L"Lilita One";
		const std::wstring BloggerSans = L"Blogger Sans";
		const std::wstring GogonoCocoaMochi = L"Gogono Cocoa Mochi";
		const std::wstring Blok = L"Blok";
		const std::wstring LuckiestGuy = L"LuckiestGuy";
		const std::wstring Sofija = L"Sofija";
		const std::wstring Lekton = L"Lekton";
		const std::wstring Jalnan = L"Jalnan2TTF";		//Korean
		const std::wstring Futomaru = L"futomaru401";	//Japanese
		const std::wstring QingKeHuangYou = L"ZCOOLQingKeHuangYou-Regular";	//Simplified Chinese
	}
	namespace GameUI {
		// Returns the appropriate font based on the current language
		std::wstring General();
	}
}
