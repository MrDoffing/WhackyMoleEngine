#pragma once
#include <Color.h>

namespace TeamVariables {
	const std::vector<std::wstring> teamNames = {
		L"BOMB EXPLODERS",
		L"CAVE SCAVANGES",
		L"MINERAL SMACKERS",
		L"MOLE COLLECTORS",
		L"SHARD HOARDERS",
		L"LARRY LOVERS",
		L"CART RIDERS",
		L"PEACE DESTROYERS",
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