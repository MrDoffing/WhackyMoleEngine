#pragma once
#include "TextFormat.h"

namespace UITextFormats
{
	enum Formats
	{
		Button,
		TitleText,
		GeneralText,
		GeneralLargeText,
		ListText,
		OptionsText,
		RulesText,
		Slider,
		LENGTH
	};

	std::shared_ptr<TextFormat> GetFormat(Formats format);
	std::shared_ptr<TextFormat> CreateFormat(const std::wstring& fontName, float fontSize, DWRITE_TEXT_ALIGNMENT textAlignment = DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT paragraphAlignment = DWRITE_PARAGRAPH_ALIGNMENT_NEAR);

}
