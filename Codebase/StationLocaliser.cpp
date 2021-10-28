#include "pch.h"
#include "StationLocaliser.h"
#include "Scene.h"
#include "DepositStation.h"
#include "Graphics.h"

void StationLocaliser::drawStationIcon(float2 position, float scale, float alpha)
{
	Graphics::getInstance()->drawColoredRectangle(position - float2(1.f) * scale, position + float2(1.f) * scale, float4(1.f, 0, 0, alpha), true);
}

void StationLocaliser::drawArrowIcon(float2 position, float rotation, float scale, float alpha)
{
	Graphics::getInstance()->drawColoredRectangle(position - float2(1.f) * scale, position + float2(1.f) * scale, float4(0, 1.f, 0, alpha), true);
}

void StationLocaliser::update(double dt)
{
	Scene* scene = getScene();
	if (scene == nullptr)
		return;

	float maxTime = m_timeOpaque + m_timeFade;
	float scannerCooldown = scene->m_mc.getScannerCooldown();
	if (!m_active) // Inactive
	{
		if (scannerCooldown == -1) 
		{
			// activate localisation
			m_active = true;
			m_timer = 0;
		}
	}
	else // Active
	{
		m_timer = Clamp<float>(m_timer + dt, 0, maxTime);
		if (m_timer < m_timeOpaque)
			m_iconAlpha = 1.f;
		else if (m_timer < m_timeOpaque + m_timeFade)
			m_iconAlpha = Map(m_timer, m_timeOpaque, m_timeOpaque + m_timeFade, 1, 0);
		else {
			// disable localisation
			m_active = false;
			m_iconAlpha = 0.f;
		}
	}
}

void StationLocaliser::drawUI()
{
	Scene* scene = getScene();
	if (scene == nullptr)
		return;

	const std::vector<std::shared_ptr<DepositStation>>* tempStations = scene->getGameObjects<DepositStation>();
	if (tempStations != nullptr) {
		float4x4 viewMat = Graphics::getInstance()->getActiveCamera().getViewMatrix();
		float4x4 perspectiveMat = Graphics::getInstance()->getActiveCamera().getPerspectiveMatrix();
		Camera::ProjectionProperties camProperties = Graphics::getInstance()->getActiveCamera().projectionProperties();
		const std::vector<std::shared_ptr<DepositStation>>& stations = *tempStations;
		for (size_t i = 0; i < stations.size(); i++)
		{
			float3 wPos = stations[i]->getPosition();
			float distance = (scene->m_player.getPosition() - wPos).Length();
			float scaleFactor = min(1.f / distance, 1);

			float4 hPos = float4::Transform(float4(wPos.x, wPos.y, wPos.z, 1), perspectiveMat);
			bool front = (hPos.z > 0);
			hPos /= hPos.w;
			if (hPos.z > 0 && hPos.x > -1 && hPos.x < 1 && hPos.y > -1 && hPos.y < 1 && front) {
				float scale = Lerp(m_stationIcon_scaleRange.x, m_stationIcon_scaleRange.y, scaleFactor);
				float2 uv = float2(Map(hPos.x, -1, 1, 0, 1), 1 - Map(hPos.y, -1, 1, 0, 1)); // transform [-1, 1] -> [0, 1]
				drawStationIcon(uv, scale, m_iconAlpha);
			}
			else
			{
				float3 vPos = float3::Transform(wPos, viewMat); // transform to view space
				float2 point = float2(vPos.x, vPos.y); // remove z axis
				point.Normalize(); // normalize xy space
				float angle = (point.y > 0 ? acos(point.x) : -acos(point.x)); // angle from camera
				float2 uv = float2(cos(angle), sin(angle)); // circular position
				float2 offset = float2(1.f) * m_edgeOffset;
				float2 screenSize = float2(camProperties.m_aspectRatio, 1.f) - offset;
				float2 t_f2 = screenSize / float2(abs(uv.x), abs(uv.y)); // calc screen edge intersection
				float tmin = min(t_f2.x, t_f2.y); // take closest intersection
				uv *= tmin; // set intersection point
				uv.x /= camProperties.m_aspectRatio; // normalize to screen space
				uv = float2(Map(uv.x, -1, 1, 0, 1), 1 - Map(uv.y, -1, 1, 0, 1)); // Map [-1, 1] -> [0, 1]

				drawArrowIcon(uv, 0, 0.02f, m_iconAlpha);
			}
		}
	}
}

StationLocaliser::StationLocaliser()
{
}
