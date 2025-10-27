#include "pch.h"
#include "ShapeLib_Utility.h"

std::vector<float2> ShapeLib::Utility::roundify(const std::vector<float2>& points, float radius, size_t quality)
{
	if (radius <= 0)
		return points; // nothing to be done
	quality = max(quality, 3); // dont go below 3

	std::vector<float2> roundedPoints;
	for (int i = 1; i <= (int)points.size(); i++)
	{
		float2 pPre = points[(i - 1) % points.size()];
		float2 pCur = points[(i + 0) % points.size()];
		float2 pNex = points[(i + 1) % points.size()];
		float2 toPre = (pPre - pCur) / (pPre - pCur).Length();
		float2 toNex = (pNex - pCur) / (pNex - pCur).Length();
		float radians = DirectX::XM_PI - acos(toPre.Dot(toNex));

		float t1 = radius * (toPre.y + toNex.y) / (toPre.x - toNex.x); // solution 1
		float t2 = -radius * (toPre.x + toNex.x) / (toPre.y - toNex.y); // solution 2
		float t = abs(t1 > t2 ? t1 : t2);

		float2 pBegin = pCur + toPre * t;
		//float2 pEnd = pCur + toNex * t; // unused
		float2 pCircle = pBegin + float2(toPre.y, -toPre.x) * radius;

		for (size_t i = 0; i < quality; i++)
		{
			float v = ((float)i / (quality - 1)) * radians;
			float2 d = (pBegin - pCircle) / (pBegin - pCircle).Length();
			d = rotate(d, v);
			roundedPoints.push_back(pCircle + d * radius);
		}
	}

	return roundedPoints;
}

float2 ShapeLib::Utility::rotate(const float2 vec, float radians)
{
	const float cosr = cos(radians);
	const float sinr = sin(radians);
	return float2(vec.x * cosr - vec.y * sinr, vec.x * sinr + vec.y * cosr);
}
