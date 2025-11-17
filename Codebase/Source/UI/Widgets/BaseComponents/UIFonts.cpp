#include "pch.h"
#include "UIFonts.h"
#include "../../Localization.h"

namespace UIFonts {
	namespace GameUI {
		// Returns the appropriate font based on the current language
		std::wstring General()
		{
			std::string currentLang = Localization::getInstance().getCurrentLanguage();
			
			// Korean
			if (currentLang == "ko-KR")
			{
				return Fonts::Jalnan;
			}
			// Japanese
			else if (currentLang == "ja-JP")
			{
				return Fonts::Futomaru;
			}
			// Simplified Chinese
			else if (currentLang == "zh-Hans-CN")
			{
				return Fonts::QingKeHuangYou;
			}
			// Traditional Chinese
			else if (currentLang == "zh-Hant-TW")
			{
				return Fonts::QingKeHuangYou;
			}
			// Default to Lilita One for all other languages
			else
			{
				return Fonts::LilitaOne;
			}
		}
	}
}
