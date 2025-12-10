#include "pch.h"
#include "MineralMadnessLogo.h"

void MineralMadnessLogo::refreshUI()
{
	float scale = getGlobalScale();
	float2 position = m_UIPosition.getPosition();
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	m_mineralMadness->setUIPosition(UIPosition(position, m_logoSize * scale, HorAlign::Center, VerAlign::Center));
	m_fuse->setUIPosition(UIPosition(float2(0, 0), m_fuseSize * scale, HorAlign::Center, VerAlign::Center));
	m_fuse->setTranslation(m_logoSize * scale * 0.5f * float2(0.85f, -0.70f));
	m_sparkleBomb->setUIPosition(UIPosition(float2(0, 0), m_sparkleSize * 0.5f * scale, HorAlign::Center, VerAlign::Center));
	m_sparkleBomb->setTranslation(m_logoSize * scale * 0.5f * float2(0.50f, -0.75f));
	m_sparkleM->setUIPosition(UIPosition(float2(0, 0), m_sparkleSize * 0.75f * scale, HorAlign::Center, VerAlign::Center));
	m_sparkleM->setTranslation(m_logoSize * scale * 0.5f * float2(0.25f, 0.92f));
	m_sparkleE->setUIPosition(UIPosition(float2(0, 0), m_sparkleSize * 0.65f * scale, HorAlign::Center, VerAlign::Center));
	m_sparkleE->setTranslation(m_logoSize * scale * 0.5f * float2(-0.925f, -0.84f));

	// do we take main menu buttons into consideration or not
	if (m_mainMenuPosition) {
		m_root->setTranslation(float2(screenSize.x * 0.5f, (screenSize.y * 0.5f) - ((m_logoSize.y + m_logoPadding) * scale)));
	}
	else {
		m_root->setTranslation(float2(screenSize.x * 0.5f, (60.0f + (m_logoSize.y * 0.5f) * scale)));
	}
}

MineralMadnessLogo::MineralMadnessLogo() noexcept
{
	m_root = std::make_shared<UIGroup>();
	UINode::addChild(m_root);

	m_localScale = 0.9f;

	m_mineralMadness = std::make_shared<SVGLoader>(UIPosition(), L"MineralMadness.svg");
	m_fuse = std::make_shared<SVGLoader>(UIPosition(), L"Fuse.svg");
	m_sparkleBomb = std::make_shared<SVGLoader>(UIPosition(), L"Sparkle.svg");
	m_sparkleM = std::make_shared<SVGLoader>(UIPosition(), L"Sparkle.svg");
	m_sparkleE = std::make_shared<SVGLoader>(UIPosition(), L"Sparkle.svg");

	m_root->addChild(m_mineralMadness);
	m_mineralMadness->addChild(m_fuse);
	m_mineralMadness->addChild(m_sparkleBomb);
	m_mineralMadness->addChild(m_sparkleM);
	m_mineralMadness->addChild(m_sparkleE);

	refreshUI();
}

void MineralMadnessLogo::update(float dt) {
	// Update animation of the objects
	m_titleAnimationTimer += dt;
	float animation = Map(fmod(m_titleAnimationTimer, m_animationLoop), 0, m_animationLoop, 0, 1);

	// Set title animation
	float titleAnimation = animation * DirectX::XM_PI * 2.0f * m_animationSpeed;
	m_mineralMadness->setRotation(sin(titleAnimation) * 0.5f);

	// Set fuse animation
	int fuseAnimation = int(animation * 90.0f) % 360;
	m_fuse->setRotation((float)fuseAnimation);

	// Set sparkle animations
	float sparkleAnimation = animation * DirectX::XM_PI * 2.0f * m_animationSpeed;
	m_sparkleBomb->setRotation(-sin(sparkleAnimation) * 30.0f);
	m_sparkleM->setRotation(sin(sparkleAnimation) * 30.0f);
	m_sparkleE->setRotation(-sin(sparkleAnimation) * 30.0f);
}

void MineralMadnessLogo::updateTitleZoomIn(float dt)
{
	m_startTimer += dt;
	if(m_startTimer <= m_zoomDuration)
	{
		float scale = sqrtf(static_cast<float>(m_startTimer / m_zoomDuration));
		m_fuse->setScale(scale);
		m_sparkleBomb->setScale(scale);
		m_sparkleM->setScale(scale);
		m_sparkleE->setScale(scale);
		m_mineralMadness->setScale(scale);
	}
}

bool MineralMadnessLogo::isZoomAnimationFinished() const
{
	bool finished = false;
	if (m_startTimer >= m_zoomDuration)
	{
		finished = true;
	}
	return finished;
}

void MineralMadnessLogo::setLocalScale(float scale)
{
	m_localScale = scale;
	refreshUI();
}

void MineralMadnessLogo::toggleMainMenuPosition(bool position)
{
	m_mainMenuPosition = position;
}
