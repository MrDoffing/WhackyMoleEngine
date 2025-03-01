#pragma once
#include <Color.h>

//struct TeamColors
//{
//	static const size_t nrOfColors = 8;
//	float3 red = float3(.91f, .23f, .23f);
//	float3 green = float3(.57f, .86f, .41f);
//	float3 blue = float3(.56f, .83f, .99f);
//	float3 yellow = float3(.97f, .76f, .17f);
//	float3 cyan = float3(.10f, .69f, .61f);
//	float3 orange = float3(.98f, .42f, .11f);
//	float3 pink = float3(.93f, .50f, .60f);
//	float3 purple = float3(.66f, .52f, .95f);
//	std::array<float3, nrOfColors> m_colorList = { red, green, blue, yellow, cyan, orange, pink, purple };
//	std::wstring m_teamNames[nrOfColors] = { L"TEAM RED", L"TEAM GREEN", L"TEAM BLUE", L"TEAM YELLOW", L"TEAM CYAN", L"TEAM ORANGE", L"TEAM PINK", L"TEAM PURPLE" };
//};

namespace TeamVariables {
	const std::vector<std::wstring> teamNames = {
		L"Bomb Exploders",
		L"Cave Scavanges",
		L"Mineral Smackers",
		L"Mole Collectors",
		L"Shard Hoarders",
		L"Larry Lovers",
		L"Cart Riders",
		L"Peace Destroyers",
	};
	enum class ColorType : int {
		Black,
		Purple,
		Pink,
		Red,
		Orange,
		Yellow,
		LightGreen,
		DarkGreen,
		LightBlue,
		DarkBlue,
		White,
		Grey,
		LENGTH
	};
	constexpr size_t MAX_COLORS = (size_t)ColorType::LENGTH;
	const std::array<Color, MAX_COLORS> teamColors = {
		Color(0x221f24), // Black
		Color(0x9352b3), // Purple
		Color(0xff4e8a), // Pink
		Color(0xb22334), // Red
		Color(0xf45924), // Orange
		Color(0xf9962b), // Yellow
		Color(0x71b234), // LightGreen
		Color(0x296a38), // DarkGreen
		Color(0x44bfd1), // LightBlue
		Color(0x124e89), // DarkBlue
		Color(0xb5b3bc), // White
		Color(0x6b6478), // Grey
	};
	inline Color getTeamColor(ColorType type) {
		return teamColors[(int)type];
	}
}