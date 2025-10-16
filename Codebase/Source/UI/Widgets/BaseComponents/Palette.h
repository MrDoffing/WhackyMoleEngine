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

	namespace ScreenFlash {
		namespace Damage {
			const Color Inner = Color(0xE83B3B, 0.0f);
			const Color Middle = Color(0xCB2F38, 0.5f);
			const Color Outer = Color(0xAE2334, 1.0f);
		}
		namespace Healing {
			const Color Inner = Color(0x91DB69, 0.0f);
			const Color Middle = Color(0x58CB6E, 0.5f);
			const Color Outer = Color(0x1EBC73, 1.0f);
		}
	}

	namespace Mineral {
		namespace Purple {
			const Color Top = Color(0x8970C4, 1.f);
			const Color Bottom = Color(0x44BFD1, 1.f);
			const Color Shine = Color(0xCDBCFF, 1.f);
		}
		namespace Pink {
			const Color Top = Color(0xFF8CD3, 1.f);
			const Color Bottom = Color(0x6F4AC5, 1.f);
			const Color Shine = Color(0xFBA0FF, 1.f);
		}
		namespace Red {
			const Color Top = Color(0xF55F4E, 1.f);
			const Color Bottom = Color(0xD23D6C, 1.f);
			const Color Shine = Color(0xFF9ABE, 1.f);
		}
		namespace Orange {
			const Color Top = Color(0xFB821D, 1.f);
			const Color Bottom = Color(0xE02F51, 1.f);
			const Color Shine = Color(0xFFA861, 1.f);
		}
		namespace Yellow {
			const Color Top = Color(0xF9C71D, 1.f);
			const Color Bottom = Color(0xF45924, 1.f);
			const Color Shine = Color(0xFED74E, 1.f);
		}
		namespace Green {
			const Color Top = Color(0x7DCD56, 1.f);
			const Color Bottom = Color(0xF9C22B, 1.f);
			const Color Shine = Color(0xF3F361, 1.f);
		}

		namespace Cyan {
			const Color Top = Color(0x52E4C0, 1.f);
			const Color Bottom = Color(0x9BE045, 1.f);
			const Color Shine = Color(0xBEFFB8, 1.f);
		}
		namespace Blue {
			const Color Top = Color(0x1D96C5, 1.f);
			const Color Bottom = Color(0x2FD293, 1.f);
			const Color Shine = Color(0x76FFE3, 1.f);
		}
	}

	namespace Player {
		namespace Purple {
			const Color Belly = Color(0xEAADED, 1.f);
			const Color Body = Color(0x6B3E75, 1.f);
			const Color Nose = Color(0xED8099, 1.f);
			const Color Bone = Color(0xEAD4AA, 1.f);
		}
		namespace Pink {
			const Color Belly = Color(0xF696A3, 1.f);
			const Color Body = Color(0xCE4D76, 1.f);
			const Color Nose = Color(0xFC7580, 1.f);
			const Color Bone = Color(0xFDB49E, 1.f);
		}
		namespace Red {
			const Color Belly = Color(0xF27E59, 1.f);
			const Color Body = Color(0xB22C32, 1.f);
			const Color Nose = Color(0xFE6963, 1.f);
			const Color Bone = Color(0xF6AA79, 1.f);
		}
		namespace Orange {
			const Color Belly = Color(0xFFAF5E, 1.f);
			const Color Body = Color(0xE2602A, 1.f);
			const Color Nose = Color(0xFF7564, 1.f);
			const Color Bone = Color(0xF9CA91, 1.f);
		}
		namespace Yellow {
			const Color Belly = Color(0xFFD157, 1.f);
			const Color Body = Color(0xF99A31, 1.f);
			const Color Nose = Color(0xE96B59, 1.f);
			const Color Bone = Color(0xFBDB9A, 1.f);
		}
		namespace LightGreen {
			const Color Belly = Color(0xC4CE6C, 1.f);
			const Color Body = Color(0x759E3A, 1.f);
			const Color Nose = Color(0xD87169, 1.f);
			const Color Bone = Color(0xFFD19C, 1.f);
		}
		namespace DarkGreen {
			const Color Belly = Color(0x5DAC6D, 1.f);
			const Color Body = Color(0x2F6136, 1.f);
			const Color Nose = Color(0xD87666, 1.f);
			const Color Bone = Color(0xEADC8D, 1.f);
		}
		namespace LightBlue {
			const Color Belly = Color(0x7FDADF, 1.f);
			const Color Body = Color(0x48A5B9, 1.f);
			const Color Nose = Color(0xFF81A2, 1.f);
			const Color Bone = Color(0xF8D0AF, 1.f);
		}
		namespace DarkBlue {
			const Color Belly = Color(0x8A84DF, 1.f);
			const Color Body = Color(0x234177, 1.f);
			const Color Nose = Color(0xD1686F, 1.f);
			const Color Bone = Color(0xECC59F, 1.f);
		}
		namespace Grey {
			const Color Belly = Color(0xACACC0, 1.f);
			const Color Body = Color(0x736E80, 1.f);
			const Color Nose = Color(0xDF93A7, 1.f);
			const Color Bone = Color(0xEAD9E4, 1.f);
		}
	}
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

	namespace Tutorial {
		//const Color Background = Color(0x3E3546, 1.0f);
		const Color Background = Color(0x2e222f, 1.0f);
		const Color CompletedText = Color(0x7f708a, 1.0f);
		const Color TutorialText = Color(0xffffff, 1.0f);
		const Color Checkbox = Color(0x2e222f, 1.0f);
		const Color CheckboxCheck = Color(0x4DA24A, 1.0f);
	}

	namespace GameUI {
		const Color SectionOutline = White;
		const Color SectionBackground = Color(BlackPurple.m_color, 0.25f);
		const Color SectionHeaderText = White;
		const Color SectionHeaderFadeBegin = Purple;
		const Color SectionHeaderFadeEnd = DarkPurple;
	}

	namespace GameInformation {
		const Color Background = Color(0x251F25, 0.5f);
		const Color Outline = Color(0x2E222F, 1.0f);
		const Color ItemBackground = Color(0x3E3546, 1.0f);
		const Color Text = Color(0xffffff, 1.0f);
		const Color PickupTextPositive = Color(0x91DB69, 1.0f);
		const Color PickupTextNegative = Color(0xE83B3B, 1.0f);
	}

	namespace Group {
		const Color Strip = Color(0x3E3546, 1.0f);
		const Color Icon = Color(0x251F25, 1.0f);
		const Color FriendBackground = Color(0x251F25, 1.0f);
		const Color PlayerBorder = Color(0xF79617, 1.0f);
		const Color Window = Color(0x2E222F, 0.7f);
		const Color Frame = Color(0x3D3445, 1.0f);
		const Color Offline = Color(0x625465, 1.0f);
		const Color Online = Color(0x4DA24A, 1.0f);
		const Color Invited = Color(0xF79617, 1.0f);
		const Color InGroup = Color(0xffffff, 1.0f);
		const Color Text = Color(0xffffff, 1.0f);
	}

	namespace PopUp {
		const Color Text = Color(0xffffff, 1.0f);
		const Color Background = Color(0x3E3546, 1.f);
		const Color Border = Color(0x2E222F, 1.0f);
		const Color ScreenShadow = Color(0x0C080C, 0.5f);
	}

	namespace Notification {
		const Color Background = Color(0x3E3546, 1.f);
		const Color Border = Color(0x2E222F, 1.0f);
		const Color Text = Color(0xffffff, 1.0f);
		const Color Infomation = Color(0x2D71B7, 1.0f);
		const Color Warning = Color(0xF79617, 1.0f);
		const Color Error = Color(0xE83B3B, 1.0f);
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
		namespace Invite { //Green for [INVITE] and [+]
			const Color Text = Color(0xffffff, 1.0f);
			const Color Base = Color(0x4DA24A, 1.0f);
			const Color Shadow = Color(0x265C42, 1.0f);
		}
		namespace Discord { //For discord only
			const Color Text = Color(0xffffff, 1.0f);
			const Color Base = Color(0x7289da, 1.0f);
			const Color Shadow = Color(0x4f5f98, 1.0f);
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