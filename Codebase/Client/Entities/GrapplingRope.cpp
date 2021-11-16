#include "pch.h"
#include "GrapplingRope.h"
#include "Graphics.h"

void GrapplingRope::setPoints(float3 begin, float3 end)
{
	m_position_begin = begin;
	m_position_end = end;
}

void GrapplingRope::draw()
{
	//m_rope.setPosition(m_position_begin);
	//m_rope.lookTo(m_position_end - m_position_begin);
	//m_rope.setScale(float3(m_radius, m_radius, (m_position_end - m_position_begin).Length()));
	//m_rope.draw();

	float pieceLength = 0.075f;
	float r = 0.75f;
	float3 scale = float3(pieceLength*r, pieceLength*r, pieceLength);

	float3 dir = m_position_end - m_position_begin;
	float length = dir.Length();
	dir.Normalize();
	int steps = ceil(length / pieceLength);
	float3 iterPos = m_position_end;
	for (size_t i = 0; i < steps; i++)
	{
		Graphics::getInstance()->debugDraw_model(m_ropeMesh, iterPos, VectorToEulerAngles(-dir), scale, float3(1.f));

		iterPos -= dir * pieceLength;
	}

	//m_rope.setPosition(m_position_begin);
	//m_rope.lookTo(dir);
	//m_rope.setScale(float3(m_radius, m_radius, (m_position_end - m_position_begin).Length()));
	//m_rope.draw();


}

void GrapplingRope::imgui_properties()
{
	ImGui::InputFloat3("Begin", (float*)&m_position_begin);
	ImGui::InputFloat3("End", (float*)&m_position_end);
}

GrapplingRope::GrapplingRope()
{
	m_rope.load(m_ropeMesh);
	//m_rope.load("ropeBase.fbx");
}
