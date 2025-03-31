#pragma once

namespace ShapeLib::Utility
{
	/*
	* Takes a path shape and roundifies its edges by the radius parameter.
	* The quality param spceifies number of points for the roundified edges. Quality cannot go below 3.
	*/
	std::vector<float2> roundify(const std::vector<float2>& points, float radius, size_t quality);

	float2 rotate(const float2 vec, float radian);

} // ShapeLib::Utility