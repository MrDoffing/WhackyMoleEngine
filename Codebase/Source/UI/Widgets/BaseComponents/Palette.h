#pragma once
#include "Color.h"

namespace GamePalette
{
	const Color Headlamp = Color(0xFBFF86, 1.f);
}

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

	namespace V2 {
		const Color Transparent = Color(0xffffff, 0.f);
		const Color White = Color(0xffffff, 1.f); // Text
		const Color LightOrange = Color(0xf9c22b, 1.f);
		const Color Orange = Color(0xf79617, 1.f); // Important info
		const Color DarkOrange = Color(0xfb6b1d, 1.f);
		const Color Red = Color(0xe83b3b, 1.f);
		const Color DarkRed = Color(0xae2334, 1.f);
		const Color FadedDarkPurple = Color(0x2b212a, 0.75f); // deepest background
		const Color DarkPurple = Color(0x2b212a, 1.f);
		const Color VeryDarkPurple = Color(0x2e222f, 1.f);
		const Color Purple = Color(0x3d3445, 1.f);
		const Color LightPurple = Color(0x6b6478, 1.f);
		const Color Blue = Color(0x2d71b7, 1.f);
		const Color DarkBlue = Color(0x2b3c75, 1.f);
		const Color Green = Color(0x4da24a, 1.f);
		const Color DarkGreen = Color(0x265c42, 1.f);
		const Color GreenAlt = Color(0x72a934, 1.f);

		const Color ShardStatEmptyFill = Color(0x2b212a, 1.f);
		const Color ShardStatEmptyOutline = Color(0x3d3445, 1.f);
		const Color ShardStatRed = Color(0xb22334, 1.f);
		const Color ShardStatOrange = Color(0xf79617, 1.f);

		const Color FlipSelectorBackgroundEdge = Color(0x625565, 1.f);
		const Color FlipSelectorBackground = Color(0x3e3546, 1.f);
	}
}