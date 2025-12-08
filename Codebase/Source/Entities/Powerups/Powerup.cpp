#include "pch.h"
#include "Powerup.h"
#include "Graphics.h"
#include "Scene.h"
#include "MineralPlacer.h" // for the colors
#include "GameplayEvents.h"

const std::vector<std::string> Powerup::m_meshFrameNamesPowerup = { 
	"Nuke.fbx", 
	"drillRocket.fbx", 
	"Magnet.fbx" 
};

void Powerup::_draw(const float4x4& matrix)
{
	m_mesh.draw(matrix);
}

void Powerup::init(const InitParams& params)
{
	setPowerupType(params.type);

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)Message::Init, NetworkMessageDestination::Clients);
		msg << params;
		msg.send();
	}
}

Powerup::Powerup() : GameObject(Identifier::GetClassID<Powerup>(), PhysicsType::None)
{
	m_sound_pickup.setSound("powerupPickup");
}

Powerup::~Powerup()
{

}

void Powerup::_update(float dt)
{
	updateAnimation(dt);

	Scene* scene = getScene();
	float distanceToPlayer = (scene->getPlayer().getPosition() - getPosition()).Length();
	if (!m_claimed && distanceToPlayer < m_grabDistance && scene->getPlayer().havePowerupCapacity())
	{
		scene->getPlayer().pickupPowerup(m_powerupType);

		m_sound_pickup.play();

		// Dispatch pickup event
		Event_PickedUpPowerup pickUpPowerupEvent;
		pickUpPowerupEvent.type = m_powerupType;
		pickUpPowerupEvent.clientId = scene->getPlayer().getClientId();
		pickUpPowerupEvent.dispatch();

		if (!isHost()) {
			ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)Message::Remove, NetworkMessageDestination::Host);
			msg.send();
		}
		else
		{
			markForDeletion();
		}

		m_claimed = true;
	}
}

void Powerup::onInternalMessage(int type, DataStream& message)
{
	Message msgType = (Message)type;
	switch (msgType)
	{
	case Message::Init: {
		InitParams params;
		message >> params;
		init(params);
	} break;
	case Message::Remove: {
		m_claimed = true;
		markForDeletion();
	} break;
	default:
		break;
	}
}

void Powerup::updateAnimation(float dt)
{
	const float rotationSpeed = 1.0f;
	const float hoverSpeed = 1.0f;
	const float maxOffset = 0.05f;

	static float currentSin = 0.0f;
	currentSin += dt * hoverSpeed;
	float3 hoverOffset = float3(0.f, sinf(currentSin), 0.f) * maxOffset;

	m_mesh.rotateByAxis(float3(0, 1, 0), dt * rotationSpeed);
	m_mesh.setPosition(hoverOffset);
}

DirectX::BoundingBox Powerup::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void Powerup::setMesh(PowerupType type)
{
	switch (type)
	{
	case Nuke:
		m_mesh.load(Powerup::m_meshFrameNamesPowerup[type]);
		m_mesh.setScale(float3(0.1f) * 1.5f);
		break;
	case Drill:
		m_mesh.load(Powerup::m_meshFrameNamesPowerup[type]);
		m_mesh.setScale(float3(0.35f) * 1.5f);
		m_mesh.setRotation(ToQuaternion(0.0f, -DirectX::XM_PI / 4.0f, 0.0f));
		break;
	case Magnet:
		m_mesh.load(Powerup::m_meshFrameNamesPowerup[type]);
		m_mesh.setScale(float3(0.2f) * 1.5f);
		m_mesh.setRotation(ToQuaternion(DirectX::XM_PI / 4.0f, 0.0f, DirectX::XM_PI / 2.0f));
		break;
	}
}

void Powerup::setPowerupType(PowerupType type)
{
	m_powerupType = type;
	setMesh(type);
	setColorByType(type);
}

PowerupType Powerup::getPowerupType() const
{
	return m_powerupType;
}

void Powerup::setColorByType(PowerupType type)
{
	m_color = getColorByType(type);
}

float3 Powerup::getColorByType(PowerupType type)
{
	switch (type)
	{
	case Nuke:
		return float3(0.f, 1.f, 0.f);
		break;

	case Drill:
		return float3(0.f, 0, 1.f);
		break;

	case Magnet:
		return float3(1.f, 1.f, 0.f);
		break;
	}
	return float3(0.f);
}

/******************************************************/
/******************************************************/
/******************************************************/

void PowerupBox::_draw(const float4x4& matrix)
{
	float4x4 matrix_shake = float4x4::CreateTranslation(m_shake) * matrix; // apply shake
	DrawableObject::updateMatrixBuffer(matrix_shake);

	fillPipeLineInstances();

	// simple draw 
	m_meshShell.draw(matrix_shake);
	m_meshPowerup.draw(matrix_shake);

	// draw Mineral
	float dist = float3::DistanceSquared(Graphics::getInstance()->getActiveCamera().getPosition(), getPosition());
	Graphics::getInstance()->pushPipelineInstance(m_pipelineInstance, -dist, RenderingSection::RefractionRendering);
}

void PowerupBox::onTransformChange()
{
	float3 center = getCenterPosition();
	setActorPosition(center);
}

void PowerupBox::fillPipeLineInstances()
{
	m_pipelineInstance->setConstantBuffer(0, getMatrixBuffer(), PipelineStage::Stage_Vertex);
	m_pipelineInstance->setConstantBuffer(2, m_objectBuffer, PipelineStage::Stage_Fragment);
	if (m_meshMineral.getMesh())
		m_meshMineral.getMesh()->fillPipelineInstance(*m_pipelineInstance);
	m_pipelineInstance->setShaderResourceView(4, m_texResource.get().getSRV(), PipelineStage::Stage_Fragment);
}

void PowerupBox::initConstantBuffer()
{
	m_objectBuffer.init();
	//float3 color = float3(0.24f, 0.02f, 0.47f);
	m_objectBuffer.cb_topColor = float4(Mineral::s_mineralColors[0].x, Mineral::s_mineralColors[0].y, Mineral::s_mineralColors[0].z, 1.0f);
	m_objectBuffer.cb_bottomColor = float4(Mineral::s_mineralColors[1].x, Mineral::s_mineralColors[1].y, Mineral::s_mineralColors[1].z, 1.0f);
	m_objectBuffer.cb_shineColor = float4(Mineral::s_mineralColors[2].x, Mineral::s_mineralColors[2].y, Mineral::s_mineralColors[2].z, 1.0f);
	m_objectBuffer.cb_refractionSettings = float4(0.1f, 0.f, 0.f, 0.f);
	m_objectBuffer.updateBuffer();
}

void PowerupBox::initLight()
{
	m_light.setIntensity(c_lightIntensityOrigin);
	float3 color = Mineral::s_mineralColors[0];
	m_light.setColor(color);
}

void PowerupBox::updateColor(float3 color)
{
	color.Normalize();

	// update color buffer
	m_objectBuffer.cb_topColor = float4(color.x, color.y, color.z, 1);
	m_objectBuffer.cb_bottomColor = float4(color.x, color.y, color.z, 1);
	m_objectBuffer.cb_shineColor = float4(color.x, color.y, color.z, 1);
	m_objectBuffer.updateBuffer();

	// update light
	m_light.setColor(color);
}

void PowerupBox::shake()
{
	m_shakeIntensity = 0.10f;
	m_shakeDuration = 0.3f;
	m_shakeFade = m_shakeDuration * 0.9f;
}

void PowerupBox::setMeshPowerup(PowerupType type)
{
	switch (type)
	{
	case Nuke:
		m_meshPowerup.load(Powerup::m_meshFrameNamesPowerup[type]);
		m_meshPowerup.setScale(float3(0.1f));
		break;
	case Drill:
		m_meshPowerup.load(Powerup::m_meshFrameNamesPowerup[type]);
		m_meshPowerup.setScale(float3(0.35f));
		break;
	case Magnet:
		m_meshPowerup.load(Powerup::m_meshFrameNamesPowerup[type]);
		m_meshPowerup.setScale(float3(0.2f));
		break;
	}
}

void PowerupBox::init(const InitParams& params)
{
	setType(params.type);

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)Message::Init, NetworkMessageDestination::Clients);
		msg << params;
		msg.send();
	}

	getScene()->m_mc->updateProtectedArea(m_protectedAreaId, getPosition() + getForward() * 0.15f, 0.5f);
}

PowerupBox::PowerupBox() : GameObject(Identifier::GetClassID<PowerupBox>(), PhysicsType::Static)
{
	Taggable::attachTag(Tag::Tag_Hitable);
	m_meshShell.load(m_meshFrameNamesShell[0]);
	m_meshMineral.load(m_meshFrameNamesMineral[0]);

	m_meshPowerup.setScale(float3(0.6f));
	setType(PowerupType::Nuke);

	setScale(float3(1.f));
	attachSphere(float3(), DirectX::SimpleMath::Quaternion(), getScale().x * 0.27f, float3(0.5f));
	initConstantBuffer();
	initLight();

	m_meshPowerup.setPosition(float3(0, 0, 1) * 0.27f);
}

PowerupBox::~PowerupBox()
{
}

void PowerupBox::_update(float dt)
{
	// update color
	m_rainbowInterpValue += dt * m_rainbowSpeed;
	if (m_rainbowInterpValue > 1.f)
	{
		m_rainbowInterpValue -= 1.f;
		m_rainbowInterpSource = (m_rainbowInterpSource + 1) % Mineral::s_mineralColors.size();
	}
	float3 colorSource = Mineral::s_mineralColors[m_rainbowInterpSource];
	float3 colorDest = Mineral::s_mineralColors[(m_rainbowInterpSource + 1) % Mineral::s_mineralColors.size()];

	float3 color = Lerp(colorSource, colorDest, m_rainbowInterpValue);
	updateColor(color);

	// update shake
	if (m_shakeDuration > 0)
	{
		m_shake.x = cos((0.3f - m_shakeDuration) * 100) * m_shakeFade * m_shakeIntensity;
		m_shake.y = sin((0.3f - m_shakeDuration) * 100) * m_shakeFade * m_shakeIntensity;

		m_shakeDuration -= dt;
		m_shakeFade = m_shakeDuration * 0.9f;
	}

	// light
	m_light.setPosition(getCenterPosition());
	m_light.draw();
}

void PowerupBox::onInternalMessage(int type, DataStream& message)
{
	Message msgType = (Message)type;
	switch (msgType)
	{
	case Message::Init: {
		InitParams params;
		message >> params;
		init(params);
	} break;
	case Message::TakeDamage: {
		float damage;
		message >> damage;
		takeDamage(damage, true);
	} break;
	default:
		break;

	}
}


float3 PowerupBox::getCenterPosition() const
{
	return getPosition() + getForward() * 0.27f * getScale().x;
}

PowerupType PowerupBox::getPowerupType()
{
	return m_type;
}

void PowerupBox::setType(PowerupType type)
{
	m_type = type;
	setMeshPowerup(type);
}

void PowerupBox::onDestruction()
{
	getScene()->m_mc->removeProtectedArea(m_protectedAreaId);
}


void PowerupBox::takeDamage(float damage, bool networkDamage)
{
	if (!networkDamage) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)Message::TakeDamage, NetworkMessageDestination::Others);
		msg << damage;
		msg.send();
	}

	float previousHealthFactor = (float)m_health / m_maxHealth;
	// sound
	if (m_soundNames.size() > 0) {
		int nrOfSounds = (int)m_soundNames.size();
		int soundIdx = Clamp<int>((int)((1 - previousHealthFactor) * nrOfSounds), 0, nrOfSounds - 1);

		AudioController::getInstance()->quickPlay3D(m_soundNames[soundIdx], getPosition(), 1.0f, 0.2f);
	}

	m_health = Clamp<float>(m_health - damage, 0, m_maxHealth); // reduce health
	shake();

	float healthFactor = (float)m_health / m_maxHealth;
	if (m_meshFrameNamesShell.size() > 0) {
		int nrOfFrames = (int)m_meshFrameNamesShell.size();
		int meshIdx = Clamp<int>((int)((1 - healthFactor) * nrOfFrames), 0, nrOfFrames - 1);
		m_meshShell.load(m_meshFrameNamesShell[meshIdx]);
		m_meshMineral.load(m_meshFrameNamesMineral[meshIdx]);
		fillPipeLineInstances();

		m_light.setIntensity(c_lightIntensityOrigin * (1.f + meshIdx * 0.3f)); // make light stronger as shell breaks
	}

	// On death
	if (isHost() && m_health <= 0.f) {
		this->markForDeletion();

		// spawn powerup
		Scene* scene = getScene();
		if (scene) {
			Powerup::InitParams params;
			params.type = m_type;
			std::shared_ptr<GameObject> obj = scene->createNetworkGameObject(Scene::NetworkClass::NOT_Powerup, getCenterPosition());
			Powerup* powerup = dynamic_cast<Powerup*>(obj.get());
			powerup->init(params);
		}
	}
}

DirectX::BoundingBox PowerupBox::getLocalBoundingBox() const
{
	return m_meshShell.getLocalBoundingBox();
}

bool PowerupBox::raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	return m_meshMineral.raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal, getMatrix()) ||
		m_meshShell.raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal, getMatrix());
}



