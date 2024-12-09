#include "pch.h"
#include "BombWarningHandler.h"
#include "Scene.h"
#include "Dynamite.h"

void BombWarningHandler::drawBombWarningsUI()
{
	Scene* scene = getScene();
	Camera& camera = Graphics::getInstance()->getActiveCamera();
	float2 clientSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
	const std::vector<std::shared_ptr<Dynamite>>& bombs = *scene->getGameObjects<Dynamite>();
	for (size_t i = 0; i < bombs.size(); i++)
	{
		if (bombs[i]->isIgnited()) {
			float3 position = bombs[i]->getPosition();
			float distance = (position - scene->getPlayer().getPosition()).Length();
			if (distance < m_bombWarningDistance + m_warningFadeOutDistance) {
				bool inside = false;
				float4 hPos;
				if (camera.isPointInsideFrustum(position, hPos))
				{
					//uv = float2(Map(hPos.x, -1, 1, 0, 1), 1 - Map(hPos.y, -1, 1, 0, 1)); // transform [-1, 1] -> [0, 1]

				}
				else
				{
					float angle = 0;
					float2 uv = camera.getScreenEdgeCoordinateFromWorldPosition(position, 0.25f, angle) * clientSize;
					m_bombIcon->setTranslation(uv);
					float scale = abs(cos(m_bombTimer * DirectX::XM_PI * m_pulsesPerSecond));
					m_bombIcon->setScale(Map(scale, 0, 1, m_scaleRange.x, m_scaleRange.y));
					float alphaDistanceFactor = Map(distance, m_bombWarningDistance, m_bombWarningDistance + m_warningFadeOutDistance, 1, 0);
					alphaDistanceFactor = Clamp<float>(alphaDistanceFactor, 0, 1);
					m_bombIcon->setOpacity(Map(scale, 0, 1, m_alphaRange.x, m_alphaRange.y) * alphaDistanceFactor);
					m_bombIcon->render();
				}
			}
		}
	}
}

void BombWarningHandler::drawNukeWarningsUI()
{
	Scene* scene = getScene();
	Camera& camera = Graphics::getInstance()->getActiveCamera();
	float2 clientSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
	const std::vector<std::shared_ptr<NuclearBomb>>& bombs = *scene->getGameObjects<NuclearBomb>();
	for (size_t i = 0; i < bombs.size(); i++)
	{
		if (bombs[i]->isIgnited()) {
			float3 position = bombs[i]->getPosition();
			float distance = (position - scene->getPlayer().getPosition()).Length();
			if (distance < m_nukeWarningDistance + m_warningFadeOutDistance) {
				bool inside = false;
				float4 hPos;
				if (camera.isPointInsideFrustum(position, hPos))
				{
					//uv = float2(Map(hPos.x, -1, 1, 0, 1), 1 - Map(hPos.y, -1, 1, 0, 1)); // transform [-1, 1] -> [0, 1]

				}
				else
				{
					float angle = 0;
					float2 uv = camera.getScreenEdgeCoordinateFromWorldPosition(position, 0.25f, angle) * clientSize;
					m_nukeIcon->setTranslation(uv);
					float scale = abs(cos(m_bombTimer * DirectX::XM_PI * m_pulsesPerSecond));
					m_nukeIcon->setScale(Map(scale, 0, 1, m_scaleRange.x, m_scaleRange.y));
					float alphaDistanceFactor = Map(distance, m_nukeWarningDistance, m_nukeWarningDistance + m_warningFadeOutDistance, 1, 0);
					alphaDistanceFactor = Clamp<float>(alphaDistanceFactor, 0, 1);
					m_nukeIcon->setOpacity(Map(scale, 0, 1, m_alphaRange.x, m_alphaRange.y) * alphaDistanceFactor);
					m_nukeIcon->render();
				}
			}
		}
	}
}

void BombWarningHandler::update(double dt)
{
	m_bombTimer += (float)dt;
}

void BombWarningHandler::drawUI()
{
	drawBombWarningsUI();
	drawNukeWarningsUI();
}

BombWarningHandler::BombWarningHandler()
{
	m_bombIcon = std::make_unique<SVGLoader>(GridPosition(float2(), m_bombSize), L"bombEx2.svg");
	m_nukeIcon = std::make_unique<SVGLoader>(GridPosition(float2(), m_nukeSize), L"NuclearWarning.svg");
}
