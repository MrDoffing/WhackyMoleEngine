#include "pch.h"
#include "StationLocaliser.h"
#include "Scene.h"
#include "DepositStation.h"
#include "Graphics.h"

void StationLocaliser::drawStationIcon(float2 position, float scale, float alpha, int index)
{
	DirectX::XMINT2 clientSize = Graphics::getInstance()->getClientSize();
	position *= float2((float)clientSize.x, (float)clientSize.y);
	m_icons[index].setAbsolutePosition(position.x, position.y);
	m_icons[index].setScale(scale);
	m_icons[index].setOpacity(alpha);
	m_icons[index].render();
}

void StationLocaliser::drawArrowIcon(float2 position, float rotation, float scale, float alpha)
{
	DirectX::XMINT2 clientSize = Graphics::getInstance()->getClientSize();
	position *= float2((float)clientSize.x, (float)clientSize.y);
	m_arrow.setAbsolutePosition(position.x, position.y);
	m_arrow.setRotation(-rotation * (180 / DirectX::XM_PI) - 45);
	m_arrow.setScale(scale);
	m_arrow.setOpacity(alpha);
	m_arrow.render();
}

void StationLocaliser::update(double dt)
{
	Scene* scene = getScene();
	if (scene == nullptr)
		return;

	float scannerCooldown = scene->m_mc->getScannerCooldown();
	if (!m_active) // Inactive
	{
		if (scannerCooldown == -1) // activate localiser when scanner is activated
		{
			// activate localisation
			m_active = true;
			m_timer = 0; // reset timer
		}
	}
	else // Active
	{
		float timestamp1 = m_timeStartFade; // first animation threshold
		float timestamp2 = timestamp1 + m_timeVisible; // second animation threshold
		float timestamp3 = timestamp2 + m_timeEndFade; // time when animation end
		m_timer = Clamp<float>(m_timer + (float)dt, 0, timestamp3);
		if (m_timer < timestamp1)
			m_iconAlpha = Map(m_timer, 0, timestamp1, 0, 1) * m_baseAlpha; // fade in
		else if (m_timer < timestamp2)
			m_iconAlpha = m_baseAlpha; // full opaque
		else if (m_timer < timestamp3)
			m_iconAlpha = Map(m_timer, timestamp2, timestamp3, 1, 0) * m_baseAlpha; // fade out
		else
		{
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

	const std::vector<std::shared_ptr<GameObject>>* tempStations = scene->getGameObjects(Taggable::Tag::Tag_IconDrawable);
	if (tempStations != nullptr)
	{
		float4x4 viewMat = Graphics::getInstance()->getActiveCamera().getViewMatrix();
		float4x4 perspectiveMat = Graphics::getInstance()->getActiveCamera().getPerspectiveMatrix();
		Camera::ProjectionProperties camProperties = Graphics::getInstance()->getActiveCamera().projectionProperties();
		const std::vector<std::shared_ptr<GameObject>>& stations = *tempStations;
		for (size_t i = 0; i < stations.size(); i++)
		{
			int index;
			ClassID classID = stations[i]->getClassID();
			if (classID == Identifier::GetClassID<DepositStation>())
				index = 0;
			else if (classID == Identifier::GetClassID<Mineral>())
				index = 1;

			float3 wPos = stations[i]->getPosition();
			float distance = (scene->m_player.getPosition() - wPos).Length();
			float scaleFactor = Map(distance, m_scaleDistanceRange.x, m_scaleDistanceRange.y, 1, 0);
			scaleFactor = Clamp<float>(scaleFactor, 0, 1);

			float4 hPos = float4::Transform(float4(wPos.x, wPos.y, wPos.z, 1), perspectiveMat);
			if (hPos.w > 0 && (hPos /= hPos.w).w && hPos.x > -1 && hPos.x < 1 && hPos.y > -1 && hPos.y < 1) // hpos.w > 0 (if in front of camera), (hPos /= hPos.w).w (divide in 'if' statement, always returns true)
			{
				// coords is within screen space
				// calc uv coord
				float2 uv = float2(Map(hPos.x, -1, 1, 0, 1), 1 - Map(hPos.y, -1, 1, 0, 1)); // transform [-1, 1] -> [0, 1]
				float scale = Lerp(m_stationIcon_scaleRange.x, m_stationIcon_scaleRange.y, scaleFactor);
				drawStationIcon(uv, scale, m_iconAlpha, index);
			}
			else
			{
				// coords are outside screen space.
				// calc closest screen space coord.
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

				float scale = Lerp(m_arrowIcon_scaleRange.x, m_arrowIcon_scaleRange.y, scaleFactor);
				drawArrowIcon(uv, angle, scale, m_iconAlpha);
			}
		}
	}
}

StationLocaliser::StationLocaliser()
{
	m_icons.push_back(SVGLoader(GridPosition(GRID_X::XNONE, GRID_Y::YNONE, 500.0f, 500.0f, GRID_POSITION_TYPE::NONE), L"depositIcon.svg"));
	m_icons.push_back(SVGLoader(GridPosition(GRID_X::XNONE, GRID_Y::YNONE, 500.0f, 500.0f, GRID_POSITION_TYPE::NONE), L"minerals.svg"));
	m_arrow = SVGLoader(GridPosition(GRID_X::XNONE, GRID_Y::YNONE, 200.0f, 200.0f, GRID_POSITION_TYPE::NONE), L"arrow.svg");
}
