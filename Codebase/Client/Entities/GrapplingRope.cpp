#include "pch.h"
#include "GrapplingRope.h"
#include "Graphics.h"
#include "MeshRepository.h"

void GrapplingRope::setPoints(float3 begin, float3 end)
{
	m_position_begin = begin;
	m_position_end = end;
}

void GrapplingRope::draw()
{
	float3 scale = float3(m_radius, m_radius, 1) * m_pieceLength;

	float3 dir = m_position_end - m_position_begin;
	float length = dir.Length();
	dir.Normalize();
	float stepSize = m_pieceLength;
	int steps = (int)ceil(length / stepSize);
	float3 iterPos = m_position_end;
	for (size_t i = 0; i < steps; i++)
	{
		Graphics::getInstance()->debugDraw_model(m_ropeMesh, iterPos, VectorToEulerAngles(-dir), scale, float3(1.f));
		iterPos -= dir * stepSize;
	}
}

void GrapplingRope::imgui_properties()
{
	ImGui::InputFloat3("Begin", (float*)&m_position_begin);
	ImGui::InputFloat3("End", (float*)&m_position_end);
}

GrapplingRope::GrapplingRope()
{
	MeshRepository::getInstance()->get(m_ropeMesh); // pre load mesh
}
