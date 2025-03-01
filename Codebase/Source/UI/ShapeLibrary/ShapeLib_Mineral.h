#pragma once

namespace ShapeLib::Mineral {

	const float2 pTop = float2(0, 0);
	const float2 pCenter = float2(0, 0.447710f);
	const float2 pUpperRight = float2(0.330602f, 0.305762f);
	const float2 pUpperLeft = float2(-0.330602f, 0.305762f);
	const float2 pLowerRight = float2(0.165301f, 1.0f);
	const float2 pLowerLeft = float2(-0.165301f, 1.0f);
	const float2 pBottom = float2(0, 1.0f);

	const std::vector<float2> partTop = {
		pTop,
		pUpperRight,
		pCenter,
		pUpperLeft
	};
	const std::vector<float2> partRight = {
		pUpperRight,
		pLowerRight,
		pBottom,
		pCenter
	};
	const std::vector<float2> partLeft = {
		pUpperLeft,
		pCenter,
		pBottom,
		pLowerLeft
	};
	const std::vector<float2> partFull = {
		pTop,
		pUpperRight,
		pLowerRight,
		pLowerLeft,
		pUpperLeft
	};

	static std::vector<float2> scaleShape(const std::vector<float2>& shape, float scale) {
		std::vector<float2> scaledShape;
		for (const auto& point : shape) {
			scaledShape.push_back(point * scale);
		}
		return scaledShape;
	}

	// DEBUG blend colors
	//constexpr float3 a = float3(136, 139,155);
	//constexpr float3 b = float3(107, 100, 120);
	//constexpr float t = 0.75f;
	//constexpr float3 c = float3(a.x * t + b.x * (1 - t), a.y * t + b.y * (1 - t), a.z * t + b.z * (1 - t));

	// Need to match TeamVariables::ColorType
	enum class ColorType {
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
	enum class PartType {
		Top,
		Right,
		Left,
		LENGTH
	};

	const std::array<std::array<Color, (int)PartType::LENGTH>, (int)ColorType::LENGTH> colors = {
		/*      Part Top         Part Right       Part Left  */
		std::array{ Color(0x908090), Color(0x221f24), Color(0x56535f) }, // Black
		std::array{ Color(0xda7ac8), Color(0x9352b3), Color(0x8970c3) }, // Purple
		std::array{ Color(0xffa1ba), Color(0xff4e8a), Color(0xff8cd3) }, // Pink
		std::array{ Color(0xe94931), Color(0xb22334), Color(0xe02f51) }, // Red
		std::array{ Color(0xf2ad26), Color(0xf45924), Color(0xfb821d) }, // Orange
		std::array{ Color(0xf0e775), Color(0xf9962b), Color(0xf9c22b) }, // Yellow
		std::array{ Color(0xc5e045), Color(0x71b234), Color(0x7dcd56) }, // LightGreen
		std::array{ Color(0x39cf8b), Color(0x296a38), Color(0x5ba648) }, // DarkGreen
		std::array{ Color(0x9aebfa), Color(0x44bfd1), Color(0x52e4c0) }, // LightBlue
		std::array{ Color(0x67a8f9), Color(0x124e89), Color(0x1d95c5) }, // DarkBlue
		std::array{ Color(0xefedef), Color(0xb5b3bc), Color(0xd1d1d6) }, // White
		std::array{ Color(0xbdafc0), Color(0x6b6478), Color(0x818192) }, // Grey
	};
	static Color getPartColor(ColorType color, PartType part) {
		return colors[static_cast<int>(color)][static_cast<int>(part)];
	}
} // ShapeLib::Mineral