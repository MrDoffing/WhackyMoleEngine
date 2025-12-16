#include "pch.h"
#include "StationLocaliser.h"
#include "Scene.h"
#include "UITextFormats.h"
#include "DepositStation.h"
#include "MineralHotspot.h"
#include "Graphics.h"
#include "Profiler.h"
#include "ErrorLogger.h"

void StationLocaliser::drawIcon(SVGLoader& svgIcon, float2 position, float rotation, float scale, float alpha)
{
	DirectX::XMINT2 clientSize = Graphics::getInstance()->getClientSize();
	position *= float2((float)clientSize.x, (float)clientSize.y);
	svgIcon.setTranslation(position.x, position.y);
	svgIcon.setRotation(-rotation * (180 / DirectX::XM_PI));
	svgIcon.setScale(scale);
	svgIcon.setOpacity(alpha);
	svgIcon.render();
}

void StationLocaliser::drawStationIcon(float2 position, float scale, float alpha, int index)
{
	DirectX::XMINT2 clientSize = Graphics::getInstance()->getClientSize();
	position *= float2((float)clientSize.x, (float)clientSize.y);
	m_icons[index].setTranslation(position.x, position.y);
	m_icons[index].setScale(scale);
	m_icons[index].setOpacity(alpha);
	m_icons[index].render();
}

void StationLocaliser::drawArrowIcon(float2 position, float rotation, float scale, float alpha)
{
	DirectX::XMINT2 clientSize = Graphics::getInstance()->getClientSize();
	position *= float2((float)clientSize.x, (float)clientSize.y);
	m_arrow.setTranslation(position.x, position.y);
	m_arrow.setRotation(-rotation * (180 / DirectX::XM_PI) - 45);
	m_arrow.setScale(scale);
	m_arrow.setOpacity(alpha);
	m_arrow.render();
}

void StationLocaliser::update(float dt)
{
	Scene* scene = getScene();
	if (scene == nullptr)
		return;

	bool scannerActive = scene->m_mc->isScannerActive();
	if (scannerActive)
		m_timer = Clamp<float>(m_timer + dt * (1.f / m_timeStartFade), 0, 1);
	else
		m_timer = Clamp<float>(m_timer - dt * (1.f / m_timeEndFade), 0, 1);
	m_iconAlpha = Map(m_timer, 0, 1, 0, m_baseAlpha);

	// Separate alpha for latest hotspot icon. Always show when a new hotspot spawns
	if (m_hotspotTimer < m_hotspotVisibilityDuration)
	{
		m_hotspotTimer += dt;
		if (m_hotspotTimer < m_hotspotVisibilityDuration - m_timeEndFade)
			m_hotspotTimerFade = Clamp<float>(m_hotspotTimerFade + dt * (1.f / m_timeStartFade), 0, 1);
		else
			m_hotspotTimerFade = Clamp<float>(m_hotspotTimerFade - dt * (1.f / m_timeEndFade), 0, 1);
		m_hotspotIconAlpha = Map(m_hotspotTimerFade, 0, 1, 0, m_baseAlpha);

		float timeFactor = Map(sinf(m_hotspotTimer * 4), -1, 1, 0, 1);
		m_backgroundScaleFactor = Map(timeFactor, 0, 1, 1.8f, 3.6f);
		m_backgroundAlphaFactor = timeFactor;
	}
	else
		m_backgroundAlphaFactor = 0;

	// Separate alpha for deposit icon. Always show when a new deposit spawns
	for (auto& sf : m_stationIcons)
	{
		if (sf.second.timer < m_stationVisibilityDuration)
		{
			sf.second.timer += dt;
			if (sf.second.timer < m_stationVisibilityDuration - m_timeEndFade)
				sf.second.timerFade = Clamp<float>(sf.second.timerFade + dt * (1.f / m_timeStartFade), 0, 1);
			else
				sf.second.timerFade = Clamp<float>(sf.second.timerFade - dt * (1.f / m_timeEndFade), 0, 1);
			sf.second.iconAlpha = Map(sf.second.timerFade, 0, 1, 0, m_baseAlpha);

			float timeFactor = Map(sinf(sf.second.timer * 4), -1, 1, 0, 1);
			sf.second.backgroundScaleFactor = Map(timeFactor, 0, 1, 1.8f, 3.6f);
			sf.second.backgroundAlphaFactor = timeFactor;
		}
		else
			sf.second.backgroundAlphaFactor = 0;
	}
}

void StationLocaliser::showHotspots()
{
	m_hotspotTimer = 0.f;
}

void StationLocaliser::showStation(int stationId)
{
	if (!m_stationIcons.count(stationId))
	{
		m_stationIcons[stationId] = StationFlash();

		std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 50.0f);
		titleTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
		m_stationIcons[stationId].inventoryText = std::make_shared<Text>(UIPosition(float2(), float2(400.f, 50.f)), titleTextFormat, L"TEMP");
		m_stationIcons[stationId].inventoryText->setScale(0.3f);
	}

	m_stationIcons[stationId].timer = 0.0f;
}

static std::vector<std::shared_ptr<MineralHotspot>> getClosestHotspots(const std::vector<std::shared_ptr<MineralHotspot>>& original, float3 playerPos, bool includeLatest)
{
	// Limit to max 3 closest hotspots + latest spawned one.
	constexpr int maxHotspotsToShow = 3;
	if (original.size() <= maxHotspotsToShow) return original;

	auto mineralsCopy = original;

	auto distanceToPlayer = [&playerPos](const auto& obj) -> float {
		return (playerPos - obj->getPosition()).LengthSquared();
		};
	auto closer = [&distanceToPlayer](const auto& a, const auto& b) {
		return distanceToPlayer(a) < distanceToPlayer(b);
		};
	// Get 3 closest hotspots
	std::ranges::nth_element(mineralsCopy, mineralsCopy.begin() + maxHotspotsToShow - 1, closer);
	mineralsCopy.resize(3);

	if (includeLatest && !xtd::contains(mineralsCopy, original.back()))
	{
		mineralsCopy.push_back(original.back()); // always show latest hotspot
	}
	return mineralsCopy;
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
	const std::vector<std::shared_ptr<DepositStation>>& stations = *scene->getGameObjects<DepositStation>();
	const std::vector<std::shared_ptr<MineralHotspot>>& minerals = *scene->getGameObjects<MineralHotspot>();

	// closest deposit station
	int closestStationIndex = -1;
	float closestStationDistance = -1;
	for (int i = 0; i < stations.size(); i++)
	{
		float distance = (camera.getPosition() - stations[i]->getPosition()).Length();
		if (stations[i]->getActive() && (closestStationDistance == -1 || distance < closestStationDistance))
		{
			closestStationIndex = i;
			closestStationDistance = distance;
		}
	}

	// draw station icons
	Profiler::start("Draw Station Icons");
	for (size_t i = 0; i < stations.size(); i++)
	{
		if (!stations[i]->getActive())
			continue;

		float3 position = stations[i]->getPosition();

		float distance = (scene->getPlayer().getPosition() - position).Length();
		float scaleFactor = Map(distance, m_scaleDistanceRange.x, m_scaleDistanceRange.y, 1, 0);
		scaleFactor = Clamp<float>(scaleFactor, 0, 1);
		float scale = Lerp(m_stationIcon_scaleRange.x, m_stationIcon_scaleRange.y, scaleFactor);
		float iconAlpha = max(m_iconAlpha, m_stationIcons[stations[i]->getStationId()].iconAlpha);
		float stationBackgroundScaleFactor = m_stationIcons[stations[i]->getStationId()].backgroundScaleFactor;
		float stationBackgroundAlphaFactor = m_stationIcons[stations[i]->getStationId()].backgroundAlphaFactor;
		bool highlightedStation = (closestStationIndex == i || m_stationIcons[stations[i]->getStationId()].timer < m_stationVisibilityDuration); //Closest station or new station

		float4 hPos;
		if (camera.isPointInsideFrustum(position, hPos))
		{
			float2 uv = float2(Map(hPos.x, -1, 1, 0, 1), 1 - Map(hPos.y, -1, 1, 0, 1)); // transform [-1, 1] -> [0, 1]
			drawIcon(m_iconBackground, uv, 0, scale * stationBackgroundScaleFactor, iconAlpha * stationBackgroundAlphaFactor);
			if (highlightedStation)
				drawIcon(m_icons[0], uv, 0, scale, iconAlpha * 2.f);
			else
				drawIcon(m_icons[0], uv, 0, scale, iconAlpha);

			float2 fSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
			float2 screenCoord = uv * fSize + float2(0.f, 150.f * scale);
			m_stationIcons[stations[i]->getStationId()].inventoryText->setTranslation(screenCoord);
			m_stationIcons[stations[i]->getStationId()].inventoryText->setOpacity(iconAlpha);
			m_stationIcons[stations[i]->getStationId()].inventoryText->setText(stations[i]->getInventoryPercentage());
			m_stationIcons[stations[i]->getStationId()].inventoryText->render();
		}
		else if (highlightedStation)
		{
			float angle = 0;
			float2 uv = camera.getScreenEdgeCoordinateFromWorldPosition(position, m_outOfFrustumIconEdgeOffset, angle);
			drawIcon(m_iconBackground, uv, 0, scale * stationBackgroundScaleFactor, iconAlpha * stationBackgroundAlphaFactor);
			drawIcon(m_icons[0], uv, 0, scale, iconAlpha * 2.f);
			drawIcon(m_arrow,
				uv + float2(cos(-angle) / camera.projectionProperties().m_aspectRatio, sin(-angle)) * 400 * scale / clientSize,
				angle,
				scale * 0.5f,
				iconAlpha * 2.f);
		}
	}
	Profiler::stop();

	// draw mineral icons
	Profiler::start("Draw Mineral Icons");
	for (const auto& mineral : getClosestHotspots(minerals, camera.getPosition(), m_hotspotIconAlpha > 0.f))
	{
		float3 position = mineral->getPosition();

		float distance = (scene->getPlayer().getPosition() - position).Length();
		float scaleFactor = Map(distance, m_scaleDistanceRange.x, m_scaleDistanceRange.y, 1, 0);
		scaleFactor = Clamp<float>(scaleFactor, 0, 1);
		float scale = Lerp(m_stationIcon_scaleRange.x, m_stationIcon_scaleRange.y, scaleFactor);
		float iconAlpha = m_iconAlpha;
		bool drawHotspotBackground = false;

		//Only show the latest icon when a new hotspot spawns
		if (mineral == minerals.back()) {
			iconAlpha = max(m_hotspotIconAlpha, m_iconAlpha);
			drawHotspotBackground = true;
		}

		float4 hPos;
		if (camera.isPointInsideFrustum(position, hPos)) {
			float2 uv = float2(Map(hPos.x, -1, 1, 0, 1), 1 - Map(hPos.y, -1, 1, 0, 1)); // transform [-1, 1] -> [0, 1]
			if (drawHotspotBackground)
				drawIcon(m_iconBackground, uv, 0, scale * m_backgroundScaleFactor, iconAlpha * m_backgroundAlphaFactor);
			drawIcon(m_icons[1], uv, 0, scale, iconAlpha);
		}
		else {
			float angle = 0;
			float2 uv = camera.getScreenEdgeCoordinateFromWorldPosition(position, m_outOfFrustumIconEdgeOffset, angle);
			if (drawHotspotBackground)
				drawIcon(m_iconBackground, uv, 0, scale * m_backgroundScaleFactor, iconAlpha * m_backgroundAlphaFactor);
			drawIcon(m_icons[1], uv, 0, scale, iconAlpha);
			drawIcon(m_arrow,
				uv + float2(cos(-angle) / camera.projectionProperties().m_aspectRatio, sin(-angle)) * 400 * scale / clientSize,
				angle,
				scale * 0.5f,
				iconAlpha);
		}
	}
	Profiler::stop();
}

StationLocaliser::StationLocaliser()
{
	m_icons.push_back(SVGLoader(UIPosition(float2(), float2(400.0f, 400.0f)), L"DepositStationFinderIcon.svg"));
	m_icons.push_back(SVGLoader(UIPosition(float2(), float2(350.0f, 350.0f)), L"HotSpotFinderIcon.svg"));
	m_arrow = SVGLoader(UIPosition(float2(), float2(200.0f, 200.0f)), L"arrowV3.svg");
	m_iconBackground = SVGLoader(UIPosition(float2(), float2(200.0f, 200.0f)), L"hotspotBackground.svg"); //not needed, but I leave it for now


}
