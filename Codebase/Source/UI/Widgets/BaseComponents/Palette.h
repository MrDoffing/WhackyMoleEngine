#pragma once
#include "Color.h"

namespace GamePalette
{
	const Color Headlamp = Color(0xFBFF86, 1.f);

	namespace DepositStationLight {
		const Color Off = Color(0x000000, 0.f);
		const Color Green = Color(0x63C74D, 1.f);
		const Color Yellow = Color(0xFEAE34, 1.f);
		const Color Red = Color(0xE43B44, 1.f);
	}

	namespace Mineral {
		namespace Purple {
			const Color Top = Color(0x8970C4, 1.f);
			const Color Bottom = Color(0x44BFD1, 1.f);
		}
		namespace Pink {
			const Color Top = Color(0xFF8CD3, 1.f);
			const Color Bottom = Color(0x8970C4, 1.f);
		}
		namespace Red {
			const Color Top = Color(0xF55F4E, 1.f);
			const Color Bottom = Color(0xD23D6C, 1.f);
		}
		namespace Orange {
			const Color Top = Color(0xFB821D, 1.f);
			const Color Bottom = Color(0xE02F51, 1.f);
		}
		namespace Yellow {
			const Color Top = Color(0xF9C71D, 1.f);
			const Color Bottom = Color(0xF45924, 1.f);
		}
		namespace Green {
			const Color Top = Color(0x7DCD56, 1.f);
			const Color Bottom = Color(0xF9C22B, 1.f);
		}

		namespace Cyan {
			const Color Top = Color(0x52E4C0, 1.f);
			const Color Bottom = Color(0x9BE045, 1.f);
		}
		namespace Blue {
			const Color Top = Color(0x1D96C5, 1.f);
			const Color Bottom = Color(0x2FD293, 1.f);
		}
	}
	/*
	namespace UIMineral {
		namespace Purple {}
		namespace Pink {}
		namespace Red {}
		namespace Orange {}
		namespace Yellow {}
		namespace LightGreen {}
		namespace DarkGreen {}
		namespace LightBlue {}
		namespace DarkBlue {}
	}
	*/
}

/*
	enum class ColorType {
		Purple,
		Pink,
		Red,
		Orange,
		Yellow,
		LightGreen,
		DarkGreen,
		LightBlue,
		DarkBlue,
		Grey,
		LENGTH
	};
	enum class PartType {
		Top,
		Right,
		Left,
		LENGTH
	};

	const std::array<std::array<Color, (int)PartType::LENGTH>, (int)ColorType::LENGTH> colors = {
		//      Part Top         Part Right       Part Left
std::array{ Color(0xda7ac8), Color(0x9352b3), Color(0x8970c3) }, // Purple
std::array{ Color(0xffa1ba), Color(0xff4e8a), Color(0xff8cd3) }, // Pink
std::array{ Color(0xe94931), Color(0xb22334), Color(0xe02f51) }, // Red
std::array{ Color(0xf2ad26), Color(0xf45924), Color(0xfb821d) }, // Orange
std::array{ Color(0xf0e775), Color(0xf9962b), Color(0xf9c22b) }, // Yellow
std::array{ Color(0xc5e045), Color(0x71b234), Color(0x7dcd56) }, // LightGreen
std::array{ Color(0x39cf8b), Color(0x296a38), Color(0x5ba648) }, // DarkGreen
std::array{ Color(0x9aebfa), Color(0x44bfd1), Color(0x52e4c0) }, // LightBlue
std::array{ Color(0x67a8f9), Color(0x124e89), Color(0x1d95c5) }, // DarkBlue
std::array{ Color(0xbdafc0), Color(0x6b6478), Color(0x818192) }, // Grey
	};
	static Color getPartColor(ColorType color, PartType part) {
		return colors[static_cast<int>(color)][static_cast<int>(part)];
	}
*/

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

	namespace Button {
		namespace Standard {	//The orange one for [CONFITM] and [PLAY]
			const Color Text = Color(0xffffff, 1.0f);
			const Color Base = Color(0xF79617, 1.0f);
			const Color Shadow = Color(0xFB6B1D, 1.0f);
		}
		namespace Settings { //Blue custom things, such as [SETTINGS]
			const Color Text = Color(0xffffff, 1.0f);
			const Color Base = Color(0x2D71B7, 1.0f);
			const Color Shadow = Color(0x2B3C75, 1.0f);
		}
		namespace Miscellaneous { //Grey for the ones you do not have to press, such as [CREDITS]
			const Color Text = Color(0xffffff, 1.0f);
			const Color Base = Color(0x625565, 1.0f);
			const Color Shadow = Color(0x3E3546, 1.0f);
		}
		namespace Back { //Red for [EXIT] and [BACK]
			const Color Text = Color(0xffffff, 1.0f);
			const Color Base = Color(0xE83B3B, 1.0f);
			const Color Shadow = Color(0xAE2334, 1.0f);
		}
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