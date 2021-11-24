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
	float2 clientSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
	const std::vector<std::shared_ptr<Dynamite>>& bombs = *scene->getGameObjects<Dynamite>();
	for (size_t i = 0; i < bombs.size(); i++)
	{
		float distance = (bombs[i]->getPosition() - scene->m_player.getPosition()).Length();
		if (distance < m_warningDistance) {
			bool inside = false;
			float2 pos = Graphics::getInstance()->getActiveCamera().getScreenCoordinateFromWorldPosition(bombs[i]->getPosition(), 0.25f, &inside) * clientSize;
			float2 p1 = pos - m_bombSize / 2.f, p2 = pos + m_bombSize / 2.f;
			if (!inside) {
				m_bombIcon->setAbsolutePosition(p1.x, p2.x, p1.y, p2.y);
				float scale = abs(cos(m_bombTimer * DirectX::XM_PI * m_pulsesPerSecond));
				m_bombIcon->setScale(Map(scale, 0, 1, m_scaleRange.x, m_scaleRange.y));
				m_bombIcon->setOpacity(Map(scale, 0, 1, m_alphaRange.x, m_alphaRange.y));
				m_bombIcon->render();
			}
		}
	}
}

BombWarningHandler::BombWarningHandler()
{
	m_bombIcon = std::make_unique<SVGLoader>(GridPosition(0, m_bombSize.x, 0, m_bombSize.y), L"bombEx2.svg");
}
