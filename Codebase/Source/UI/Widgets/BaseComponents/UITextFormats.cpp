#include "pch.h"
#include "UIFonts.h"
#include "UITextFormats.h"

namespace UITextFormats
{

	std::shared_ptr<TextFormat> textFormatHandles[Formats::LENGTH];

	std::shared_ptr<TextFormat> CreateFormatType(Formats formatType) {
		switch (formatType)
		{
		case Button:
			return CreateFormat(UIFonts::GameUI::General(), 30.0f, DWRITE_TEXT_ALIGNMENT_CENTER);
		case TitleText:
			return CreateFormat(UIFonts::GameUI::General(), 50.0f, DWRITE_TEXT_ALIGNMENT_CENTER);
		case GeneralText:
			return CreateFormat(UIFonts::GameUI::General(), 25.0f, DWRITE_TEXT_ALIGNMENT_LEADING);
		case GeneralLargeText:
			return CreateFormat(UIFonts::GameUI::General(), 30.0f, DWRITE_TEXT_ALIGNMENT_LEADING);
		case ListText:
			return CreateFormat(UIFonts::GameUI::General(), 25.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
		case OptionsText:
			return CreateFormat(UIFonts::GameUI::General(), 20.0f, DWRITE_TEXT_ALIGNMENT_LEADING);
		case RulesText:
			return CreateFormat(UIFonts::GameUI::General(), 18.0f, DWRITE_TEXT_ALIGNMENT_CENTER);
		case Slider:
			return CreateFormat(UIFonts::GameUI::General(), 10.0f);
		default:
			ErrorLogger::logError("Invalid format type. Cannot create font!");
			return nullptr;
		}
	}

	std::shared_ptr<TextFormat> GetFormat(Formats formatType)
	{
		std::shared_ptr<TextFormat>& format = textFormatHandles[formatType];
		if (format == nullptr) {
			format = CreateFormatType(formatType);
		}
		return format;
	}

	std::shared_ptr<TextFormat> CreateFormat(const std::wstring& fontName, float fontSize, DWRITE_TEXT_ALIGNMENT textAlignment, DWRITE_PARAGRAPH_ALIGNMENT paragraphAlignment)
	{
		auto format = std::make_shared<TextFormat>(fontName, fontSize);
		format->setTextAlignment(textAlignment);
		format->setParagraphAlignment(paragraphAlignment);
		return format;
	}

} // namespace UITextFormats