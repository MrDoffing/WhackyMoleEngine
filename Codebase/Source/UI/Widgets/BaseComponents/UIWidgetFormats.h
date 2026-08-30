#pragma once
#include "_UIWidgets.h"

namespace UIWidgetFormat {
	namespace ButtonFormat {
		const UIButton::Format OrangeDefault = {
			UIRect(10.f, 2.5f, 10.f, 2.5f),			// textIndentation
			UIRect(),								// edgeIndentation
			15.f,									// edgeRoundness
			8u,										// edgeRoundnessQuality
			10.f,									// shadowOffset
			UIPalette::Button::Standard::Base,		// colorFront
			UIPalette::Button::Standard::Shadow,	// colorShadow
			UIPalette::Button::Standard::Text,		// colorText
			0.f										// outlineThickness
		};
		const UIButton::Format RedDefault = {
			UIRect(10.f, 2.5f, 10.f, 2.5f),			// textIndentation
			UIRect(),								// edgeIndentation
			15.f,									// edgeRoundness
			8u,										// edgeRoundnessQuality
			10.f,									// shadowOffset
			UIPalette::Button::Back::Base,			// colorFront
			UIPalette::Button::Back::Shadow,		// colorShadow
			UIPalette::Button::Back::Text,			// colorText
			0.f										// outlineThickness
		};
		const UIButton::Format BlueDefault{
			UIRect(10.f, 2.5f, 10.f, 2.5f),			// textIndentation
			UIRect(),								// edgeIndentation
			15.f,									// edgeRoundness
			8u,										// edgeRoundnessQuality
			10.f,									// shadowOffset
			UIPalette::Button::Settings::Base,		// colorFront
			UIPalette::Button::Settings::Shadow,	// colorShadow
			UIPalette::Button::Settings::Text,		// colorText
			0.f										// outlineThickness
		};
		const UIButton::Format GreenDefault{
			UIRect(10.f, 2.5f, 10.f, 2.5f),			// textIndentation
			UIRect(),								// edgeIndentation
			15.f,									// edgeRoundness
			8u,										// edgeRoundnessQuality
			10.f,									// shadowOffset
			UIPalette::Button::Invite::Base,		// colorFront
			UIPalette::Button::Invite::Shadow,		// colorShadow
			UIPalette::Button::Invite::Text,		// colorText
			0.f										// outlineThickness
		};
	}
}