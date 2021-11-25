#include "pch.h"
#include "StationLocaliser.h"
#include "Scene.h"
#include "DepositStation.h"
#include "Graphics.h"

void StationLocaliser::drawIcon(SVGLoader& svgIcon, float2 position, float rotation, float scale, float alpha)
{
	DirectX::XMINT2 clientSize = Graphics::getInstance()->getClientSize();
	position *= float2((float)clientSize.x, (float)clientSize.y);
	svgIcon.setAbsolutePosition(position.x, position.y);
	svgIcon.setRotation(-rotation * (180 / DirectX::XM_PI));
	svgIcon.setScale(scale);
	svgIcon.setOpacity(alpha);
	svgIcon.render();
}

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
		/*          ____________Animation___________
			Time -> |----------|----------|----------| <-
					   FadeIn     Visible    FadeOut
		*/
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

	Camera& camera = Graphics::getInstance()->getActiveCamera();
	float4x4 viewMat = camera.getViewMatrix();
	float2 clientSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().x);

	// filter icons types
	const std::vector<std::shared_ptr<GameObject>>& locations = *scene->getGameObjects(Taggable::Tag::Tag_IconDrawable);
	std::vector<std::shared_ptr<GameObject>> stations, minerals;
	for (size_t i = 0; i < locations.size(); i++)
	{
		ClassID classID = locations[i]->getClassID();
		if (classID == Identifier::GetClassID<DepositStation>())
			stations.push_back(locations[i]);
		else if (classID == Identifier::GetClassID<Mineral>())
			minerals.push_back(locations[i]);
	}

	// closest deposit station
	int closestStationIndex = -1;
	float closestStationDistance = -1;
	for (int i = 0; i < stations.size(); i++)
	{
		float distance = (camera.getPosition() - stations[i]->getPosition()).Length();
		if (closestStationDistance == -1 || distance < closestStationDistance)
		{
			closestStationIndex = i;
			closestStationDistance = distance;
		}
	}

	// draw station icons
	for (size_t i = 0; i < stations.size(); i++)
	{
		float3 position = stations[i]->getPosition();

		float distance = (scene->m_player.getPosition() - position).Length();
		float scaleFactor = Map(distance, m_scaleDistanceRange.x, m_scaleDistanceRange.y, 1, 0);
		scaleFactor = Clamp<float>(scaleFactor, 0, 1);
		float scale = Lerp(m_stationIcon_scaleRange.x, m_stationIcon_scaleRange.y, scaleFactor);

		float4 hPos;
		if (camera.isPointInsideFrustum(position, hPos))
		{
			float2 uv = float2(Map(hPos.x, -1, 1, 0, 1), 1 - Map(hPos.y, -1, 1, 0, 1)); // transform [-1, 1] -> [0, 1]
			if (closestStationIndex == i)
				drawIcon(m_icons[0], uv, 0, scale, m_iconAlpha * 2.f);
			else
				drawIcon(m_icons[0], uv, 0, scale, m_iconAlpha);
		}
		else if (closestStationIndex == i)
		{
			float angle = 0;
			float2 uv = camera.getScreenEdgeCoordinateFromWorldPosition(position, 0.25f, angle);
			drawIcon(m_icons[0], uv, 0, scale, m_iconAlpha * 2.f);
			drawIcon(m_arrow,
				uv + float2(cos(-angle) / camera.projectionProperties().m_aspectRatio, sin(-angle)) * 400 * scale / clientSize,
				angle,
				scale * 0.5f,
				m_iconAlpha * 2.f);
		}
	}

	// draw mineral icons
	for (size_t i = 0; i < minerals.size(); i++)
	{
		float3 position = minerals[i]->getPosition();

		float distance = (scene->m_player.getPosition() - position).Length();
		float scaleFactor = Map(distance, m_scaleDistanceRange.x, m_scaleDistanceRange.y, 1, 0);
		scaleFactor = Clamp<float>(scaleFactor, 0, 1);
		float scale = Lerp(m_stationIcon_scaleRange.x, m_stationIcon_scaleRange.y, scaleFactor);

		float4 hPos;
		if (camera.isPointInsideFrustum(position, hPos)) {
			float2 uv = float2(Map(hPos.x, -1, 1, 0, 1), 1 - Map(hPos.y, -1, 1, 0, 1)); // transform [-1, 1] -> [0, 1]
			drawIcon(m_icons[1], uv, 0, scale, m_iconAlpha);
		}
		else {
			float angle = 0;
			float2 uv = camera.getScreenEdgeCoordinateFromWorldPosition(position, 0.25f, angle);
			drawIcon(m_icons[1], uv, 0, scale, m_iconAlpha);
			drawIcon(m_arrow,
				uv + float2(cos(-angle) / camera.projectionProperties().m_aspectRatio, sin(-angle)) * 400 * scale / clientSize,
				angle,
				scale * 0.5f,
				m_iconAlpha);
		}
	}
}

StationLocaliser::StationLocaliser()
{
	m_icons.push_back(SVGLoader(GridPosition(GRID_X::XNONE, GRID_Y::YNONE, 500.0f, 500.0f, GRID_POSITION_TYPE::NONE), L"depositIconV2.svg"));
	m_icons.push_back(SVGLoader(GridPosition(GRID_X::XNONE, GRID_Y::YNONE, 500.0f, 500.0f, GRID_POSITION_TYPE::NONE), L"minerals.svg"));
	m_arrow = SVGLoader(GridPosition(GRID_X::XNONE, GRID_Y::YNONE, 200.0f, 200.0f, GRID_POSITION_TYPE::NONE), L"arrowV2.svg");
}
