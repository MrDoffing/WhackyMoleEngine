#include "pch.h"
#include "CharacterPreviewer.h"
#include "PlayerAnimationStateMachine.h"
#include "ErrorLogger.h"



bool CharacterPreviewer::setEyes(const std::string& fbxNameEye_L, const std::string& fbxNameEye_R)
{
	bool loadedSuccessfully = true;
	loadedSuccessfully |= m_eyeRight.mesh.load(fbxNameEye_R);
	loadedSuccessfully |= m_eyeLeft.mesh.load(fbxNameEye_L);
	return loadedSuccessfully;
}

void CharacterPreviewer::updateInteractions(float dt)
{
	float2 screenSize((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	// Setup perspective
	Camera& camera = Graphics::getInstance()->getActiveCamera();
	float3 cameraPos = float3(-0.204f, 0.299f, 0.768f) * m_cameraDistance;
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

		m_camOrbitHitbox->setUIPosition(UIPosition(float2(), float2(screenSize.x * 0.30f, screenSize.y * 0.70f)));
		m_camOrbitHitbox->setTranslation(screenSpacePos);
	}
}



CharacterPreviewer::CharacterPreviewer()
{
	m_sceneRoot.load_rootScene("CharacterOverview");

	const std::vector<std::shared_ptr<AnimationObject>>& objects = *m_sceneRoot.getGameObjects<AnimationObject>();
	if (objects.size() > 0)
		m_character = objects[0];

	m_eyeRight.boneId = 24;
	m_eyeLeft.boneId = 21;
	m_hat.boneId = 13;

	setEyes("Mole_Eyes_Normal_L.fbx", "Mole_Eyes_Normal_R.fbx");
	//setHat("Mole_Hat_Mining.fbx");

	float2 screenSize((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	m_camOrbitHitbox = std::make_shared<UIEllipse>(UIPosition(float2(0, 0), float2(screenSize.x * 0.30f, screenSize.y * 0.70f), HorAlign::Center, VerAlign::Center));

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
		m_eyeRight.draw(m_character, rotation);
		m_eyeLeft.draw(m_character, rotation);
		m_hat.draw(m_character, rotation);

		if (m_currentRightHandTool == RightHandToolType::Melee)
			m_meleeTool.draw(m_character, rotation);
		else if (m_currentRightHandTool == RightHandToolType::Explosive)
			m_explosionTool.draw(m_character, rotation);

		m_movementTool.draw(m_character, rotation);
	}
	
	m_sceneRoot.draw();
}

void CharacterPreviewer::update(float dt)
{
	m_sceneRoot.update(dt);

	m_eyeLeft.update(dt);
	m_eyeRight.update(dt);
	m_hat.update(dt);

	m_meleeTool.update(dt);
	m_explosionTool.update(dt);
	m_movementTool.update(dt);

	switch (m_state)
	{
		case CharacterState::Idle:
			if (m_currentRightHandTool != m_desiredRightHandTool)
			{
				m_state = CharacterState::SwappingTool;
				m_character->getAnimation().setLooping(false);
				m_character->getAnimation().setAnimation(PlayerStateMachine::Animation::Weapon_Switch_L);
			}
			break;
		case CharacterState::SwappingTool:
			if (m_character->getAnimation().getAnimationTime() >= m_character->getAnimation().getCurrentAnimationLastFrameTime() / 2.0f)
			{
				m_currentRightHandTool = m_desiredRightHandTool;
			}

			if (!m_character->getAnimation().isOngoing())
			{
				m_state = CharacterState::Idle;
				m_character->getAnimation().setLooping(true);
				m_character->getAnimation().setAnimation(PlayerStateMachine::Animation::Idle);
				//setEyes("Mole_Eyes_Normal_L.fbx", "Mole_Eyes_Normal_R.fbx");
			}
			break;
		case CharacterState::loading:
			if (m_character->getAnimation().isLoaded())
			{
				m_state = CharacterState::Idle;
				m_character->getAnimation().setLooping(true);
				m_character->getAnimation().setAnimation(PlayerStateMachine::Animation::Idle);
			}
			break;
	}

	updateInteractions(dt);
}



void CharacterPreviewer::swapToolToMelee()
{
	m_desiredRightHandTool = RightHandToolType::Melee;
}

void CharacterPreviewer::swapToolToExplosive()
{
	m_desiredRightHandTool = RightHandToolType::Explosive;
}

bool CharacterPreviewer::setMeleeTool(MeleeToolType type)
{
	bool toolLoaded = false;

	m_meleeTool.setAnimation = true;
	m_meleeTool.animationId = -1;
	m_meleeTool.drawMatrix = float4x4::Identity;

	switch (type)
	{
		case MeleeToolType::Pickaxe:
			toolLoaded = m_meleeTool.mesh.load("Pickaxe.fbx");
			m_meleeTool.boneId = 49;
			m_meleeTool.drawMatrix = float4x4::CreateScale(1.0f) * float4x4::CreateRotationX(DirectX::XM_PI / 2) * float4x4::CreateTranslation(float3(-0.02f, 0.f, 0.02f));
		break;
		case MeleeToolType::Shovel:
			toolLoaded = m_meleeTool.mesh.load("shovel.fbx");
			m_meleeTool.boneId = 49;
			m_meleeTool.drawMatrix = float4x4::CreateScale(1.0f) * float4x4::CreateRotationX(DirectX::XM_PI / 2) * float4x4::CreateTranslation(float3(-0.02f, 0.f, 0.02f));
		break;
		case MeleeToolType::Drill:
			toolLoaded = m_meleeTool.mesh.load("drill.fbx");
			m_meleeTool.boneId = 49;
			m_meleeTool.drawMatrix = float4x4::CreateScale(0.02f) * float4x4::CreateRotationX(-DirectX::XM_PI / 2) * float4x4::CreateTranslation(float3(-0.02f, 0.1f, 0.f));
		break;
		case MeleeToolType::Vacuum:
			toolLoaded = m_meleeTool.mesh.load("sphere.fbx");
			m_meleeTool.boneId = 49;
			m_meleeTool.drawMatrix = float4x4::CreateScale(0.03f);
		break;
	}

	/*if (toolLoaded)
	{
		m_character->getAnimation().setLooping(false);
		m_character->getAnimation().setAnimation(PlayerStateMachine::Animation::Weapon_Switch_L);
		setEyes("Mole_Eyes_Happy_L.fbx", "Mole_Eyes_Happy_R.fbx");
	}*/

	return toolLoaded;
}

bool CharacterPreviewer::setExplosionTool(ExplosionToolType type)
{
	bool toolLoaded = false;

	m_explosionTool.setAnimation = true;
	m_explosionTool.animationId = -1;
	m_explosionTool.drawMatrix = float4x4::Identity;

	switch (type)
	{
	case ExplosionToolType::Dynamite:
		toolLoaded = m_explosionTool.mesh.load("Bomb.fbx");
		m_explosionTool.boneId = 49;
		m_explosionTool.drawMatrix = float4x4::CreateScale(0.6f) * float4x4::CreateTranslation(float3(-0.05f, 0.03f, 0.02f));
		break;
	case ExplosionToolType::RocketLauncher:
		toolLoaded = m_explosionTool.mesh.load("Firework.fbx");
		m_explosionTool.boneId = 49;
		m_explosionTool.drawMatrix = float4x4::CreateScale(1.0f) * float4x4::CreateRotationX(DirectX::XM_PI / 2) * float4x4::CreateTranslation(float3(0.f, 0.1f, 0.02f));
		break;
	case ExplosionToolType::MagneticBomb:
		toolLoaded = m_explosionTool.mesh.load("MagneticBomb.fbx");
		m_explosionTool.boneId = 49;
		m_explosionTool.drawMatrix = float4x4::CreateScale(0.3f);
		break;
	case ExplosionToolType::DetonableSticky:
		toolLoaded = m_explosionTool.mesh.load("detonable.fbx");
		m_explosionTool.boneId = 49;
		m_explosionTool.drawMatrix = float4x4::CreateScale(0.15f) * float4x4::CreateRotationX(DirectX::XM_PI / 1.7f) * float4x4::CreateRotationY(DirectX::XM_PI / 4.f) * float4x4::CreateTranslation(float3(-0.02f, 0.03f, 0.02f));
		break;
	}

	/*if (toolLoaded)
	{
		m_character->getAnimation().setLooping(false);
		m_character->getAnimation().setAnimation(PlayerStateMachine::Animation::Weapon_Switch_L);
		setEyes("Mole_Eyes_Happy_L.fbx", "Mole_Eyes_Happy_R.fbx");
	}*/

	return toolLoaded;
}

bool CharacterPreviewer::setMovementTool(MovementToolType type)
{
	bool toolLoaded = false;

	m_movementTool.setAnimation = true;
	m_movementTool.animationId = -1;
	m_movementTool.drawMatrix = float4x4::Identity;

	switch (type)
	{
	case MovementToolType::Grapple:
		toolLoaded = m_movementTool.mesh.load("grapplingHookAnimated.fbx");
		m_movementTool.animationId = 4;
		m_movementTool.boneId = 74;
		//m_movementTool.drawMatrix = float4x4::CreateScale(0.02f) * float4x4::CreateRotationY(-DirectX::XM_PI / 3) * float4x4::CreateTranslation(float3(0.f, 0.03f, 0.02f));
		m_movementTool.drawMatrix = float4x4::CreateScale(0.02f) * float4x4::CreateRotationY(DirectX::XM_PI / 3) * float4x4::CreateTranslation(float3(0.f, 0.03f, 0.02f));
		break;
	case MovementToolType::Jetpack:
		toolLoaded = m_movementTool.mesh.load("Jetpack.fbx");
		m_movementTool.boneId = 75;
		m_movementTool.drawMatrix = float4x4::CreateScale(0.15f) * float4x4::CreateRotationX(DirectX::XM_PI / 2.2f);
		break;
	}

	/*if (toolLoaded)
	{
		m_character->getAnimation().setLooping(false);
		m_character->getAnimation().setAnimation(PlayerStateMachine::Animation::Weapon_Switch_R);
		setEyes("Mole_Eyes_Happy_L.fbx", "Mole_Eyes_Happy_R.fbx");
	}*/

	return toolLoaded;
}

bool CharacterPreviewer::setHat(HatType type)
{
	return m_hat.mesh.load(hatModelNames[(int)type]);
}

void CharacterPreviewer::setColor(Color color)
{
	m_character->getAnimation().setColor(color.getRGB());
}



void CharacterPreviewer::setCameraDistance(float distance)
{
	m_cameraDistance = distance;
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
