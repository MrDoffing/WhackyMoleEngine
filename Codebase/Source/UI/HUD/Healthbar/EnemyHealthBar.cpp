#include "pch.h"
#include "EnemyHealthBar.h"
#include "Scene.h"
#include "Profiler.h"
#include "EnemyPlayer.h"
#include "BotPlayer.h"

EnemyHealthBar::EnemyHealthBar()
{
	m_backgroundColor = { 0x2e222f, 0.5f };
	m_healthColor = { 0xae2334, 1.f };
	m_oldHealthColor = { 0xffeeee, 1.f };

	m_backgroundBar = D2D1::RectF(-200, 40, 200, 80);
	m_healthBar = m_backgroundBar;
	m_oldHealthBar = m_backgroundBar;
	m_oldHealthBar.right = getBarPosition(1);

	setHealth(1);
}

void EnemyHealthBar::updateAnimation(float dt)
{
	// set a strip of white bar over missing health to display damage taken. Fade after small time. "falls" a bit
	m_animationTimer += dt;

	const float moveSpeed = 25.f; // todo figure out hud speed.
	if (m_animationTimer < m_animationTimerDuration)
	{
		// "falling" anim
		m_oldHealthBar.bottom += moveSpeed * dt;
		m_oldHealthBar.top += moveSpeed * dt;

		m_oldHealthColor.m_opacity -= dt / m_animationTimerDuration; // maybe todo: rounder anim not linear
	}
}

void EnemyHealthBar::draw(const D2D1::Matrix3x2F& transform)
{
	//if (ImGui::BeginMainMenuBar())		// to try out bar size. remember to comment out when merging
	//{
	//	if (ImGui::BeginMenu("Health bar"))
	//	{
	//		static bool cosumisation = false;
	//		ImGui::Checkbox("Enable cosumization", &cosumisation);
	//		if (cosumisation)
	//		{
	//			ImGui::DragFloat("left", &m_backgroundBar.left);
	//			ImGui::DragFloat("right", &m_backgroundBar.right);
	//			ImGui::DragFloat("top", &m_backgroundBar.top);
	//			ImGui::DragFloat("bottom", &m_backgroundBar.bottom);
	//			updateBarSizes();
	//		}
	//		ImGui::EndMenu();
	//	}
	//	ImGui::EndMainMenuBar();
	//}

	if (m_currentHealthPercentage <= 0)
		return;

	Graphics2D::SetTransform(transform);

	setBrush(m_backgroundColor);
	Graphics2D::FillRectangle(m_backgroundBar, m_brush.Get());

	setBrush(m_healthColor);
	Graphics2D::FillRectangle(m_healthBar, m_brush.Get());

	if (m_animationTimer < m_animationTimerDuration)
	{
		setBrush(m_oldHealthColor);
		Graphics2D::FillRectangle(m_oldHealthBar, m_brush.Get());
	}
}

void EnemyHealthBar::setHealth(float healthPercentage)
{
	if (healthPercentage < m_currentHealthPercentage) // take damage
	{
		m_oldHealthPercentage = m_currentHealthPercentage;

		m_animationTimer = 0.f;
		m_oldHealthColor.m_opacity = 1.f;

		m_oldHealthBar = D2D1::RectF(
			getBarPosition(m_oldHealthPercentage),
			m_backgroundBar.top,
			getBarPosition(healthPercentage),
			m_backgroundBar.bottom);
	}

	m_currentHealthPercentage = healthPercentage;
	m_healthBar.left = getBarPosition(healthPercentage);
}

// temp
void EnemyHealthBar::updateBarSizes()
{
	m_healthBar = m_backgroundBar;
	m_healthBar.left = getBarPosition(m_currentHealthPercentage);

	m_oldHealthBar = D2D1::RectF(
		getBarPosition(m_oldHealthPercentage),
		m_backgroundBar.top,
		getBarPosition(m_currentHealthPercentage),
		m_backgroundBar.bottom);
}

float EnemyHealthBar::getBarPosition(float percentage)
{
	return Lerp(m_backgroundBar.right, m_backgroundBar.left, percentage);
}




///////////////////////////////////

void EnemyHealthbarRenderer::updateHealthBars()
{
	Scene* scene = getScene();
	if (scene == nullptr)
	{
		ErrorLogger::logError("scene unavailable in EnemyHealthbarRenderer::initHealthBars.");
		return;
	}

	const std::vector<std::shared_ptr<EnemyPlayer>>& enemies = *getScene()->getGameObjects<EnemyPlayer>();
	for (std::shared_ptr<EnemyPlayer> player : enemies)
	{
		ClientID id = player->getClientId();
		if (!m_healthBars.count(id))	// first access, init
		{
			m_healthBars[id] = std::make_shared<EnemyHealthBar>();
		}

		float health = player->getHealth() / 100.f; // todo update if max hp change

		m_healthBars[id]->setHealth(health);
	}

	for (std::shared_ptr<BotPlayer> botPlayer : *scene->getGameObjects<BotPlayer>())
	{
		ClientID id = botPlayer->getClientId();
		if (!m_healthBars.count(id))	// first access, init
		{
			m_healthBars[id] = std::make_shared<EnemyHealthBar>();
		}

		float health = botPlayer->getHealth() / 100.f; // todo update if max hp change

		m_healthBars[id]->setHealth(health);
	}
}

bool EnemyHealthbarRenderer::isOccluded(float3 position)
{
	Camera& camera = Graphics::getInstance()->getActiveCamera();

	float distance = (position - camera.getPosition()).Length();
	float3 rayPoint = camera.getPosition();
	float3 rayDir = position - rayPoint;
	rayDir.Normalize();
	float3 intersectionPoint, intersectionNormal;
	float rayLength = distance;
	bool occluded = getScene()->m_mc->raycast(rayPoint, rayDir, rayLength, intersectionPoint, intersectionNormal) && rayLength < distance;

	return occluded;
}


EnemyHealthbarRenderer::EnemyHealthbarRenderer()
{
}

// depricated remove unless other solution doesn't work
void EnemyHealthbarRenderer::initHealthBars()
{
	Scene* scene = getScene();
	if (scene == nullptr)
	{
		ErrorLogger::logError("scene unavailable in EnemyHealthbarRenderer::initHealthBars.");
		return;
	}

	m_healthBars.clear();

	const std::vector<std::shared_ptr<EnemyPlayer>>& enemies = *scene->getGameObjects<EnemyPlayer>();
	for (std::shared_ptr<EnemyPlayer> player : enemies)
	{
		m_healthBars[player->getClientId()] = std::make_shared<EnemyHealthBar>();
	}
}

void EnemyHealthbarRenderer::update(float dt)
{
	updateHealthBars();

	for (auto& pair : m_healthBars)
	{
		std::shared_ptr<EnemyHealthBar> healthBar = pair.second;

		healthBar->updateAnimation(dt);
	}
}

void EnemyHealthbarRenderer::draw()
{
	Scene* scene = getScene();
	if (scene == nullptr)
		return;

	Camera& camera = Graphics::getInstance()->getActiveCamera();
	float4x4 viewMat = camera.getViewMatrix();
	float2 clientSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().x);


	/*
	get position
	check frustum
		todo: check occlution

	get distance
	scale factor

	*/

	const std::vector<std::shared_ptr<EnemyPlayer>>& enemies = *scene->getGameObjects<EnemyPlayer>();
	for (std::shared_ptr<EnemyPlayer> enemy : enemies)
	{
		float3 position = enemy->getPosition();
		ClientID id = enemy->getClientId();
		float4 hPos;

		if (!isOccluded(position) && camera.isPointInsideFrustum(position, hPos))
		{
			// Calc where on screen to draw
			const float3 m_hoveringText_offset = float3(0, 0.17f, 0); // taken from SceneManager::drawTextAboveEnemy
			float3 drawPosition = position + float3::Transform(m_hoveringText_offset, enemy->getRotationMatrix());
			camera.isPointInsideFrustum(drawPosition, hPos);	// get screenpos of position above enemy head

			float2 uv = float2(Map(hPos.x, -1, 1, 0, 1), 1 - Map(hPos.y, -1, 1, 0, 1)); // transform [-1, 1] -> [0, 1]
			float2 fSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
			float2 screenCoord = uv * fSize;
			m_healthBars[id]->setTranslation(screenCoord);

			// Calc how big 
			const float2 m_hoveringText_scaleRange = float2(0.28f, 0.456f);
			const float2 m_hoveringText_distanceRange = float2(1.f, 10.f);

			float distance = (camera.getPosition() - position).Length();
			float scale = Clamp<float>(distance, m_hoveringText_distanceRange.x, m_hoveringText_distanceRange.y);
			scale = Map(scale, m_hoveringText_distanceRange.x, m_hoveringText_distanceRange.y, m_hoveringText_scaleRange.y, m_hoveringText_scaleRange.x);
			m_healthBars[id]->setScale(scale);

			m_healthBars[id]->render();
		}
	}

	for (std::shared_ptr<BotPlayer> bot : *scene->getGameObjects<BotPlayer>())
	{
		float3 position = bot->getPosition();
		ClientID id = bot->getClientId();
		float4 hPos;

		if (!isOccluded(position) && camera.isPointInsideFrustum(position, hPos))
		{
			// Calc where on screen to draw
			const float3 m_hoveringText_offset = float3(0, 0.57f, 0); // taken from SceneManager::drawTextAboveEnemy
			float3 drawPosition = position + float3::Transform(m_hoveringText_offset, bot->getRotationMatrix());
			camera.isPointInsideFrustum(drawPosition, hPos);	// get screenpos of position above enemy head

			float2 uv = float2(Map(hPos.x, -1, 1, 0, 1), 1 - Map(hPos.y, -1, 1, 0, 1)); // transform [-1, 1] -> [0, 1]
			float2 fSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
			float2 screenCoord = uv * fSize;
			m_healthBars[id]->setTranslation(screenCoord);

			// Calc how big 
			const float2 m_hoveringText_scaleRange = float2(0.28f, 0.456f);
			const float2 m_hoveringText_distanceRange = float2(1.f, 10.f);

			float distance = (camera.getPosition() - position).Length();
			float scale = Clamp<float>(distance, m_hoveringText_distanceRange.x, m_hoveringText_distanceRange.y);
			scale = Map(scale, m_hoveringText_distanceRange.x, m_hoveringText_distanceRange.y, m_hoveringText_scaleRange.y, m_hoveringText_scaleRange.x);
			m_healthBars[id]->setScale(scale);

			m_healthBars[id]->render();
		}
	}
}

