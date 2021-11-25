#include "pch.h"
#include "BombWarningHandler.h"
#include "Scene.h"
#include "Dynamite.h"

void BombWarningHandler::update(double dt)
{
	m_bombTimer += (float)dt;
}

void BombWarningHandler::drawUI()
{
	Scene* scene = getScene();
	Camera& camera = Graphics::getInstance()->getActiveCamera();
	float2 clientSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
	const std::vector<std::shared_ptr<Dynamite>>& bombs = *scene->getGameObjects<Dynamite>();
	for (size_t i = 0; i < bombs.size(); i++)
	{
		float3 position = bombs[i]->getPosition();
		float distance = (position - scene->m_player.getPosition()).Length();
		if (distance < m_warningDistance + m_warningFadeOutDistance) {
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
				float2 p1 = uv - m_bombSize / 2.f, p2 = uv + m_bombSize / 2.f;
				m_bombIcon->setAbsolutePosition(p1.x, p2.x, p1.y, p2.y);
				float scale = abs(cos(m_bombTimer * DirectX::XM_PI * m_pulsesPerSecond));
				m_bombIcon->setScale(Map(scale, 0, 1, m_scaleRange.x, m_scaleRange.y));
				float alphaDistanceFactor = Map(distance, m_warningDistance, m_warningDistance + m_warningFadeOutDistance, 1, 0);
				alphaDistanceFactor = Clamp<float>(alphaDistanceFactor, 0, 1);
				m_bombIcon->setOpacity(Map(scale, 0, 1, m_alphaRange.x, m_alphaRange.y) * alphaDistanceFactor);
				m_bombIcon->render();
			}
		}
	}
}

BombWarningHandler::BombWarningHandler()
{
	m_bombIcon = std::make_unique<SVGLoader>(GridPosition(0, m_bombSize.x, 0, m_bombSize.y), L"bombEx2.svg");
}
