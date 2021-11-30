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
	float3 dir = m_position_end - m_position_begin;
	float length = dir.Length();
	dir.Normalize();
	float stepSize = m_pieceLength;
	int steps = (int)floor(length / stepSize); // full steps
	float frac = (length / stepSize) - steps; // partical step
	// draw full steps
	float3 pyr = VectorToEulerAngles(-dir);
	DirectX::SimpleMath::Quaternion quat = DirectX::SimpleMath::Quaternion::CreateFromYawPitchRoll(pyr.y, pyr.x, pyr.z);
	float3 iterPos = m_position_end;
	for (size_t i = 0; i < steps; i++)
	{
		Graphics::getInstance()->debugDraw_model(
			m_ropeMesh,
			iterPos,
			quat,
			float3(m_radius, m_radius, 1) * m_pieceLength,
			float3(1.f));
		iterPos -= dir * stepSize;
	}
	// draw partial step
	Graphics::getInstance()->debugDraw_model(
		m_ropeMesh,
		iterPos,
		quat,
		float3(m_radius, m_radius, frac) * m_pieceLength,
		float3(1.f));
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
