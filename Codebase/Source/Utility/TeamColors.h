#pragma once

struct TeamColors
{
	static const size_t nrOfColors = 8;
	float3 red = float3(.91f, .23f, .23f);
	float3 green = float3(.57f, .86f, .41f);
	float3 blue = float3(.56f, .83f, .99f);
	float3 yellow = float3(.97f, .76f, .17f);
	float3 cyan = float3(.10f, .69f, .61f);
	float3 orange = float3(.98f, .42f, .11f);
	float3 pink = float3(.93f, .50f, .60f);
	float3 purple = float3(.66f, .52f, .95f);
	std::array<float3, nrOfColors> m_colorList = { red, green, blue, yellow, cyan, orange, pink, purple };
	std::wstring m_teamNames[nrOfColors] = { L"TEAM RED", L"TEAM GREEN", L"TEAM BLUE", L"TEAM YELLOW", L"TEAM CYAN", L"TEAM ORANGE", L"TEAM PINK", L"TEAM PURPLE" };
};