#pragma once
#include "Drawable.h"
#include "DrawableMesh.h"
#include "Mesh.h"

class GrapplingRope
{
private:
	std::string m_ropeMesh = "rope.fbx";
	float m_radius = 0.75f;
	float m_pieceLength = 0.075f;
	float3 m_position_begin, m_position_end;

public:
	void setPoints(float3 begin, float3 end);

	void draw();

	void imgui_properties();

	GrapplingRope();
};

