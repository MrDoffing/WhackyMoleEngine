#pragma once
#include "Drawable.h"
#include "DrawableMesh.h"
#include "Mesh.h"

class GrapplingRope
{
private:
	const float m_radius = 0.05f;
	float3 m_position_begin, m_position_end;
	DrawableMesh m_rope;

public:
	void setPoints(float3 begin, float3 end);

	void draw();

	void imgui_properties();

	GrapplingRope();
};

