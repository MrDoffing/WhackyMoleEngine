#pragma once
#include "Color.h"

namespace UIPalette
{
	const Color Transparent = Color(0xffffff, 0.f);
	const Color White = Color(0xffffff);
	const Color Black = Color(0x000000);
	const Color CarrotOrange = Color(0xF79617);
	const Color Purple = Color(0x6b3e75);
	const Color DarkPurple = Color(0x341E39);
	const Color BlackPurple = Color(0x120A14);

	namespace GameUI {
		const Color SectionOutline = White;
		const Color SectionBackground = Color(BlackPurple.m_color, 0.25f);
		const Color SectionHeaderText = White;
		const Color SectionHeaderFadeBegin = Purple;
		const Color SectionHeaderFadeEnd = DarkPurple;
	}
}