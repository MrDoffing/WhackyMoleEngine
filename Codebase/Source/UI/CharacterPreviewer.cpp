#include "pch.h"
#include "CharacterPreviewer.h"
#include "PlayerAnimationStateMachine.h"
#include "ErrorLogger.h"



bool CharacterPreviewer::setEyes(const std::string& fbxNameEye_L, const std::string& fbxNameEye_R)
{
	bool loadedSuccessfully = true;
	loadedSuccessfully |= m_eyeRight.load(fbxNameEye_L);
	loadedSuccessfully |= m_eyeLeft.load(fbxNameEye_R);
	return loadedSuccessfully;
}



CharacterPreviewer::CharacterPreviewer()
{
	m_sceneRoot.load_rootScene("CharacterOverview");

	const std::vector<std::shared_ptr<AnimationObject>>& objects = *m_sceneRoot.getGameObjects<AnimationObject>();
	if (objects.size() > 0)
		m_character = objects[0];

	setEyes("Mole_Eyes_Normal_L.fbx", "Mole_Eyes_Normal_R.fbx");
	setHat("Mole_Hat_Mining.fbx");

	float2 screenSize((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	m_camOrbitHitbox = std::make_shared<UIEllipse>(
		GridPosition(float2(0, 0), 
			float2(screenSize.x * 0.30f, screenSize.y * 0.70f), 
			HorAlign::Center, VerAlign::Center)
	);

	m_camOrbitHitbox->setSolidFillColor(UIPalette::Transparent);
	//m_camOrbitHitbox->setSolidFillColor(Color(float3::One, 0.25f)); // DEBUG show hitbox
}

CharacterPreviewer::~CharacterPreviewer()
{
}



void CharacterPreviewer::draw()
{
	if (m_character->getAnimation().isLoaded())
	{
		float4x4 rotation = m_character->getRotationMatrix();
		m_eyeRight.draw(m_character->getAnimation().getBoneMatrix(24) * rotation);
		m_eyeLeft.draw(m_character->getAnimation().getBoneMatrix(21) * rotation);
		m_hat.draw(m_character->getAnimation().getBoneMatrix(13) * rotation);

		m_meleeTool.draw(m_character->getAnimation().getBoneMatrix(74) * rotation);
		m_explosionTool.draw(m_character->getAnimation().getBoneMatrix(49) * rotation);
	}
	
	m_sceneRoot.draw();
}

void CharacterPreviewer::update(float dt)
{
	m_sceneRoot.update(dt);

	if (m_character->getAnimation().isLoaded() && !m_character->getAnimation().isOngoing())
	{
		m_character->getAnimation().setLooping(true);
		m_character->getAnimation().setAnimation(PlayerStateMachine::Animation::Idle);
		setEyes("Mole_Eyes_Normal_L.fbx", "Mole_Eyes_Normal_R.fbx");
	}

	float2 screenSize((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	// Setup perspective
	Camera& camera = Graphics::getInstance()->getActiveCamera();
	float3 cameraPos = float3(-0.204f, 0.299f, 0.768f);
	Quaternion cameraRot = Quaternion(0.021f, 0.930f, -0.053f, 0.364f);
	camera.setPosition(cameraPos);
	camera.setRotation(cameraRot);
	camera.projectionProperties().m_fieldOfView = DegreeToRadian(60.f);

	// handle cam orbit
	if (Controls::usingGamePad()) {
		bool stickActive = abs(GP::getInstance()->leftStickX()) > 0.001f || abs(GP::getInstance()->leftStickY()) > 0.001f;
		if (!m_camOrbitEnabled && stickActive)
			m_camOrbitEnabled = true;
		if (m_camOrbitEnabled && !stickActive)
			m_camOrbitEnabled = false;
	}

	if (IO::mousePressed(IO::LEFT) && m_camOrbitHitbox->checkMouseIntersection()) {
		m_camOrbitEnabled = true;
	}
	if (IO::mouseReleased(IO::LEFT))
		m_camOrbitEnabled = false;
	if (m_camOrbitEnabled && !m_camOrbitLocked) {
		// mouse input
		float2 mouseMovement = float2((float)IO::getMouseMovement().x, (float)IO::getMouseMovement().y);
		m_camOrbit += -mouseMovement.x * 0.01f;
		// controller input
		m_camOrbit += -GP::getInstance()->leftStickX() * dt * 4.f;
		// Wrap orbit
		if (m_camOrbit > DirectX::XM_PI)
			m_camOrbit -= DirectX::XM_2PI;
		if (m_camOrbit < -DirectX::XM_PI)
			m_camOrbit += DirectX::XM_2PI;
	}
	else {
		m_camOrbit += (0.f - m_camOrbit) * (1.f - pow(0.0001f, dt));
	}

	// update mole rotation
	float4x4 orbitRotation = float4x4::CreateRotationY(m_camOrbit);
	m_character->lookTo(float3::TransformNormal(float3(0, 0, 1), orbitRotation));

	{ // update mole hitbox screen position
		const float3 focusWorldPoint(0, 0.2f, 0); // center of mole
		float4 homogeneousSpace = float4::Transform(float4(focusWorldPoint.x, focusWorldPoint.y, focusWorldPoint.z, 1), camera.getPerspectiveMatrix());
		homogeneousSpace = homogeneousSpace / homogeneousSpace.w; // perspective divide
		const float2 screenSpaceCoords = float2(homogeneousSpace.x * 0.5f + 0.5f, 1.f - (homogeneousSpace.y * 0.5f + 0.5f)); // homogeneous space to screen space
		const float2 screenSpacePos = screenSpaceCoords * screenSize;
		m_camOrbitHitbox->setTranslation(screenSpacePos);
	}
}



bool CharacterPreviewer::setMeleeTool(MeleeToolType type)
{
	bool toolLoaded = false;

	switch (type)
	{
		case MeleeToolType::Pickaxe:
			toolLoaded = m_meleeTool.load("Pickaxe.fbx");
			m_meleeTool.setScale(1.0f);
			if (toolLoaded) 
			{
				m_character->getAnimation().setLooping(false);
				m_character->getAnimation().setAnimation(PlayerStateMachine::Animation::Weapon_Switch_R);
				setEyes("Mole_Eyes_Happy_L.fbx", "Mole_Eyes_Happy_R.fbx");
			}
		break;
		case MeleeToolType::Shovel:
			toolLoaded = m_meleeTool.load("shovel.fbx");
			m_meleeTool.setScale(1.0f);
			if (toolLoaded)
			{
				m_character->getAnimation().setLooping(false);
				m_character->getAnimation().setAnimation(PlayerStateMachine::Animation::Weapon_Switch_R);
				setEyes("Mole_Eyes_Happy_L.fbx", "Mole_Eyes_Happy_R.fbx");
			}
		break;
		case MeleeToolType::Drill:
			toolLoaded = m_meleeTool.load("drill.fbx");
			m_meleeTool.setScale(0.02f);
			if (toolLoaded)
			{
				m_character->getAnimation().setLooping(false);
				m_character->getAnimation().setAnimation(PlayerStateMachine::Animation::Weapon_Switch_R);
				setEyes("Mole_Eyes_Happy_L.fbx", "Mole_Eyes_Happy_R.fbx");
			}
		break;
	}

	return toolLoaded;
}

bool CharacterPreviewer::setExplosionTool(ExplosionToolType type)
{
	bool toolLoaded = false;

	switch (type)
	{
	case ExplosionToolType::Dynamite:
		toolLoaded = m_explosionTool.load("Bomb.fbx");
		m_explosionTool.setScale(0.6f);
		if (toolLoaded)
		{
			m_character->getAnimation().setLooping(false);
			m_character->getAnimation().setAnimation(PlayerStateMachine::Animation::Weapon_Switch_L);
			setEyes("Mole_Eyes_Happy_L.fbx", "Mole_Eyes_Happy_R.fbx");
		}
		break;
	case ExplosionToolType::RocketLauncher:
		toolLoaded = m_explosionTool.load("Firework.fbx");
		m_explosionTool.setScale(1.0f);
		if (toolLoaded)
		{
			m_character->getAnimation().setLooping(false);
			m_character->getAnimation().setAnimation(PlayerStateMachine::Animation::Weapon_Switch_L);
			setEyes("Mole_Eyes_Happy_L.fbx", "Mole_Eyes_Happy_R.fbx");
		}
		break;
	case ExplosionToolType::MagneticBomb:
		toolLoaded = m_explosionTool.load("MagneticBomb.fbx");
		m_explosionTool.setScale(0.3f);
		if (toolLoaded)
		{
			m_character->getAnimation().setLooping(false);
			m_character->getAnimation().setAnimation(PlayerStateMachine::Animation::Weapon_Switch_L);
			setEyes("Mole_Eyes_Happy_L.fbx", "Mole_Eyes_Happy_R.fbx");
		}
		break;
	}

	return toolLoaded;
}

bool CharacterPreviewer::setMovementTool(MovementToolType type)
{
	return false;
}

bool CharacterPreviewer::setHat(const std::string& fbxName)
{
	return m_hat.load(fbxName);;
}

void CharacterPreviewer::setColor(Color color)
{
	m_character->getAnimation().setColor(color.getRGB());
}



void CharacterPreviewer::lockCameraOrbit(bool state)
{
	m_camOrbitLocked = state;
}

bool CharacterPreviewer::isCameraOrbitLocked() const
{
	return m_camOrbitLocked;
}

std::shared_ptr<UIEllipse> CharacterPreviewer::getCameraOrbitHitbox()
{
	return m_camOrbitHitbox;
}
