#include "pch.h"
#include "Powerup.h"
#include "Graphics.h"
#include "Scene.h"
#include "MineralPlacer.h" // for the colors

const std::vector<std::string> Powerup::m_meshFrameNamesPowerup = { "powerup_cluster.fbx","powerup_quickpick.fbx","powerup_infGrapple.fbx", "powerup_scanEnemy.fbx"};

void Powerup::_draw(const float4x4& matrix)
{
	Graphics::getInstance()->debugDraw_model(m_meshFrameNamesPowerup[m_powerupType], matrix, float3(1.f));
}

Powerup::Powerup() : GameObject(Identifier::GetClassID<Powerup>(), PhysicsType::Static)
{
}

Powerup::~Powerup()
{
}

void Powerup::update(double dt)
{
	rotateByAxis(float3(0, 1, 0), (float)dt);

	if (Client::getInstance()->m_gameState != ClientGameState::spectateGame)
	{
		Scene* scene = getScene();
		float distanceToPlayer = (scene->m_player.getPosition() - getPosition()).Length();
		if (distanceToPlayer < m_grabDistance && scene->m_player.isPickingUpPowerups())
		{
			// player
			AudioController::getInstance()->quickPlay("mineral_pickup", 1.0f, 0.7f); // todo: unikt ljud

			NetworkPowerup p;
			p.claimId = Client::getInstance()->getClientId();
			p.networkId = m_networkId;
			p.type = m_powerupType;
			p.messageType = NetworkPowerup::MessageType::Claim;
			Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::PowerUpEvent, p);

			markForDeletion();
		}
	}
}

DirectX::BoundingBox Powerup::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void Powerup::setPowerupType(PowerupType type)
{
	m_powerupType = type;
	setColorByType();
}

NetworkID Powerup::getNetworkId()
{
	return m_networkId;
}

void Powerup::setNetworkId(NetworkID id)
{
	m_networkId = id;
}

PowerupType Powerup::getPowerupType() const
{
	return m_powerupType;
}

void Powerup::setColorByType()
{
	m_color = getColorByType(m_powerupType);
}

float3 Powerup::getColorByType(PowerupType type)
{
	switch (type)
	{
	case Cluster:
		return float3(1.f, 0.f, 0.f);
		break;

	case FastPick:
		return float3(1.f, 1.f, 0.f);
		break;

	case QuickGrapple:
		return float3(0.f, 1.f, 0.f);
		break;

	case EnemyOnScanner:
		return float3(0.f, 0, 1.f);
		break;
	}
	return float3(0.f);
}

/******************************************************/
/******************************************************/
/******************************************************/

void PowerupBox::_draw(const float4x4& matrix)
{
	DrawableObject::updateMatrixBuffer(m_meshShell.getMatrix());

	// simple draw 
	m_meshShell.draw();
	m_meshPowerup.draw(matrix);
	m_light.draw();

	// draw Mineral
	float dist = float3::DistanceSquared(Graphics::getInstance()->getActiveCamera().getPosition(), getPosition());
	Graphics::getInstance()->pushPipelineInstance(m_pipelineInstance, -dist, RenderingSection::RefractionRendering);
}

void PowerupBox::onTransformChange()
{
	float3 position = getPosition();
	m_meshShell.setPosition(position);
	m_meshShell.setScale(getScale());
	m_meshShell.setRotation(getRotation());

	m_meshMineral.setPosition(position);
	m_meshMineral.setScale(getScale());
	m_meshMineral.setRotation(getRotation());

	float3 center = getCenterPosition();
	m_light.setPosition(center);
	setActorPosition(center);
}

void PowerupBox::fillPipeLineInstances()
{
	m_pipelineInstance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_Mineral);
	m_pipelineInstance->setConstantBuffer(0, getMatrixBuffer(), PipelineStage::Stage_Vertex);
	m_pipelineInstance->setConstantBuffer(2, m_objectBuffer, PipelineStage::Stage_Fragment);
	m_meshMineral.getMesh()->fillPipelineInstance(*m_pipelineInstance);
	m_pipelineInstance->setShaderResourceView(4, m_resource->m_texture.getSRV(), PipelineStage::Stage_Fragment);
}

void PowerupBox::initConstantBuffer()
{
	m_objectBuffer.init();
	//float3 color = float3(0.24f, 0.02f, 0.47f);
	float3 color = Mineral::s_mineralColors[0];
	m_objectBuffer.cb_color = float4(color.x, color.y, color.z, 1);
	m_objectBuffer.cb_refractionSettings = float4(0.1f, 0.f, 0.f, 0.f);
	m_objectBuffer.updateBuffer();
}

void PowerupBox::initLight()
{
	m_light.setPosition(getCenterPosition());
	m_light.setRadius(c_lightRadiusOrigin);
	float3 color = Mineral::s_mineralColors[0];
	m_light.setDiffuseColor(color);
	m_light.setSpecularColor(color * 0.5f);
}

void PowerupBox::updateColor(float3 color)
{
	color.Normalize();

	// update color buffer
	m_objectBuffer.cb_color = float4(color.x, color.y, color.z, 1);
	m_objectBuffer.updateBuffer();

	// update light
	const float intensity = 5;
	m_light.setDiffuseColor(color * intensity);
	m_light.setSpecularColor(color * intensity);
}

void PowerupBox::shake()
{
	m_shakeIntensity = 0.10f;
	m_shakeDuration = 0.3f;
	m_shakeFade = m_shakeDuration * 0.9f;
}

PowerupBox::PowerupBox(float maxHealth) : GameObject(Identifier::GetClassID<PowerupBox>(), PhysicsType::Static),
	m_maxHealth(maxHealth), m_health(maxHealth)
{
	Taggable::attachTag(Tag::Tag_Hitable);
	m_meshShell.load(m_meshFrameNamesShell[0]);
	m_meshMineral.load(m_meshFrameNamesMineral[0]);

	m_meshPowerup.setScale(float3(0.6f));
	setType(PowerupType::QuickGrapple);

	setScale(float3(1.f));
	attachSphere(float3(), DirectX::SimpleMath::Quaternion(), getScale().x * 0.27f, float3(0.5f));
	initConstantBuffer();
	fillPipeLineInstances();
	initLight();

	m_meshPowerup.setPosition(getCenterPosition() - getPosition());
}

PowerupBox::~PowerupBox()
{
}

void PowerupBox::update(double dt)
{
	// update color
	m_rainbowInterpValue += (float)dt * m_rainbowSpeed;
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

		m_shakeDuration -= (float)dt;
		m_shakeFade = m_shakeDuration * 0.9f;
	}
	m_meshShell.setPosition(getPosition() + m_shake);
	m_meshMineral.setPosition(getPosition() + m_shake);
}


float3 PowerupBox::getCenterPosition() const
{
	return getPosition() + getForward() * 0.27f * getScale().x;
}

NetworkID PowerupBox::getNetworkId()
{
	return m_networkId;
}

void PowerupBox::setNetworkId(NetworkID id)
{
	m_networkId = id;
}

PowerupType PowerupBox::getPowerupType()
{
	return m_type;
}

void PowerupBox::setType(PowerupType type)
{
	m_type = type;
	m_meshPowerup.load(Powerup::m_meshFrameNamesPowerup[type]);
}


void PowerupBox::takeDamage(int damage, bool networkDamage)
{
	// network damage event is done in pickaxe_hit and dynamite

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

		m_light.setRadius(c_lightRadiusOrigin + (meshIdx * 0.3f));	// make light stronger as shell breaks
	}

	// On death
	if (m_health == 0)
	{
		this->markForDeletion();

		//todo sparkly sparkly particles

		// spawn pickup
		//SpawnPowerUp e(getPosition()); //Let server handle this
	}
}

DirectX::BoundingBox PowerupBox::getLocalBoundingBox() const
{
	return m_meshShell.getLocalBoundingBox();
}

bool PowerupBox::raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	return m_meshMineral.raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal) ||
		m_meshMineral.raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal);
}



