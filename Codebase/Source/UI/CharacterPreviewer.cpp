#include "pch.h"
#include "CharacterPreviewer.h"
#include "ErrorLogger.h"



CharacterPreviewer::CharacterPreviewer()
{
	m_sceneRoot.load_rootScene("CharacterOverview");

	const std::vector<std::shared_ptr<AnimationObject>>& objects = *m_sceneRoot.getGameObjects<AnimationObject>();
	if (objects.size() > 0)
		m_character = objects[0];

	m_eyeRight.load("Mole_Eyes_Normal_R.fbx");
	m_eyeLeft.load("Mole_Eyes_Normal_L.fbx");
	m_hat.load("Mole_Hat_Mining.fbx");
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
	}
	
	m_sceneRoot.draw();
}

void CharacterPreviewer::update(float dt)
{
	m_sceneRoot.update(dt);

	if (m_setupCharacter && m_character->getAnimation().isLoaded()) {
		m_character->getAnimation().setAnimation(1);
		m_setupCharacter = false;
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

	if (IO::mousePressed(IO::LEFT) && m_camOrbitHitbox->checkMouseIntersection() /*&& !m_groupMatchmakingWidget->checkMouseIntersection()*/) {
		m_camOrbitEnabled = true;
	}
	if (IO::mouseReleased(IO::LEFT))
		m_camOrbitEnabled = false;
	if (m_camOrbitEnabled) {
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
	const std::vector<std::shared_ptr<AnimationObject>>& objects = *m_sceneRoot.getGameObjects<AnimationObject>();
	if (objects.size() > 0) {
		const std::shared_ptr<AnimationObject>& obj = objects[0];
		float4x4 orbitRotation = float4x4::CreateRotationY(m_camOrbit);
		obj->lookTo(float3::TransformNormal(float3(0, 0, 1), orbitRotation));
	}

	{ // update mole hitbox screen position
		const float3 focusWorldPoint(0, 0.2f, 0); // center of mole
		float4 homogeneousSpace = float4::Transform(float4(focusWorldPoint.x, focusWorldPoint.y, focusWorldPoint.z, 1), camera.getPerspectiveMatrix());
		homogeneousSpace = homogeneousSpace / homogeneousSpace.w; // perspective divide
		const float2 screenSpaceCoords = float2(homogeneousSpace.x * 0.5f + 0.5f, 1.f - (homogeneousSpace.y * 0.5f + 0.5f)); // homogeneous space to screen space
		const float2 screenSpacePos = screenSpaceCoords * screenSize;
		m_camOrbitHitbox->setTranslation(screenSpacePos);
	}
}




void CharacterPreviewer::setColor(Color color)
{
	m_character->getAnimation().setColor(color.getRGB());
}

void CharacterPreviewer::setCamOrbitHitbox(std::shared_ptr<UIEllipse> hitbox)
{
	m_camOrbitHitbox = hitbox;
}
