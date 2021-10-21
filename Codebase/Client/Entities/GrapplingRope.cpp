#include "pch.h"
#include "GrapplingRope.h"

void GrapplingRope::setPoints(float3 begin, float3 end)
{
	m_position_begin = begin;
	m_position_end = end;
}

void GrapplingRope::draw()
{
	m_rope.setPosition(m_position_begin);
	m_rope.lookTo(m_position_end - m_position_begin);
	m_rope.setScale(float3(m_radius, m_radius, (m_position_end - m_position_begin).Length()));
	m_rope.draw();
}

void GrapplingRope::imgui_properties()
{
	ImGui::InputFloat3("Begin", (float*)&m_position_begin);
	ImGui::InputFloat3("End", (float*)&m_position_end);
}

GrapplingRope::GrapplingRope()
{
	m_rope.load("ropeBase.fbx");
}
