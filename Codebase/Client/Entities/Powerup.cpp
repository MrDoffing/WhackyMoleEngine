#include "pch.h"
#include "Powerup.h"
#include "Graphics.h"
#include "Scene.h"

const std::vector<std::string> Powerup::m_meshFrameNamesPowerup = { "powerup_cluster.fbx","powerup_infGrapple.fbx","powerup_quickpick.fbx" };

void Powerup::_draw(const float4x4& matrix)
{
	Graphics::getInstance()->debugDraw_model(m_meshFrameNamesPowerup[m_powerupType], matrix, m_color);
}

Powerup::Powerup() : GameObject(Identifier::GetClassID<Powerup>(), PhysicsType::Static)
{
}

Powerup::~Powerup()
{
}

void Powerup::update(double dt)
{
	Scene* scene = getScene();
	float distanceToPlayer = (scene->m_player.getPosition() - getPosition()).Length();
	if (distanceToPlayer < m_grabDistance)
	{
		// player
		AudioController* ac = AudioController::getInstance();
		SoundID pickupSound = ac->createSound("mineral_pickup");	// todo: unikt ljud
		ac->setPitch(pickupSound, 0.7f);
		ac->play(pickupSound); // play pickup sound

		// send pickup event
		if (m_powerupType == Cluster)
		{
			Event_PowerupPickup_Cluster e;
			e.dispatch();
		}
		else if (m_powerupType == QuickPick)
		{
			Event_PowerupPickup_QuickPick e;
			e.dispatch();
		}
		else if (m_powerupType == QuickGrapple)
		{
			Event_PowerupPickup_QuickGrapple e;
			e.dispatch();
		}


		//Client::getInstance()->sendTCPData(ClientToServer::packageType::ClaimMineralDrop, m_dropId); //todo
		markForDeletion();
	}
}

DirectX::BoundingBox Powerup::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void Powerup::setPowerupType(int type)
{
	m_powerupType = (PowerTypes)type;
	setColorByType();
}

void Powerup::setPowerupType(PowerTypes type)
{
	m_powerupType = type;
	setColorByType();
}

Powerup::PowerTypes Powerup::getPowerupType() const
{
	return m_powerupType;
}

void Powerup::setColorByType()
{
	m_color = getColorByType(m_powerupType);
}

float3 Powerup::getColorByType(PowerTypes type)
{
	switch (type)
	{
	case Cluster:
		return float3(1.f, 0.f, 0.f);
		break;

	case QuickPick:
		return float3(1.f, 1.f, 0.f);
		break;

	case QuickGrapple:
		return float3(0.f, 1.f, 0.f);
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

	// draw shell
	m_meshShell.draw();
	m_meshPowerup.draw();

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

	float3 center = position + getForward() * 0.27f * getScale().x;
	m_meshPowerup.setPosition(center);

	setActorPosition(center);
}

void PowerupBox::fillPipeLineInstances()
{
	m_pipelineInstance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_Mineral);
	m_pipelineInstance->setConstantBuffer(0, getMatrixBuffer(), PipelineStage::Stage_Vertex);
	m_pipelineInstance->setConstantBuffer(3, m_objectBuffer, PipelineStage::Stage_Fragment);
	m_meshMineral.getMesh()->fillPipelineInstance(*m_pipelineInstance);
	m_pipelineInstance->setShaderResourceView(4, m_resource->m_texture.getSRV(), PipelineStage::Stage_Fragment);
}

void PowerupBox::initConstantBuffer()
{
	m_objectBuffer.init();
	float3 color = float3(0.24f, 0.02f, 0.47f);
	m_objectBuffer.cb_color = float4(color.x, color.y, color.z, 1);
	m_objectBuffer.cb_refractionSettings = float4(0.1f, 0.f, 0.f, 0.f);
	m_objectBuffer.updateBuffer();
}

PowerupBox::PowerupBox() : GameObject(Identifier::GetClassID<PowerupBox>(), PhysicsType::Static)
{
	Taggable::attachTag(Tag::Tag_Hitable);
	m_meshShell.load(m_meshFrameNamesShell[0]);
	m_meshMineral.load(m_meshFrameNamesMineral[0]);
	
	m_meshPowerup.setScale(float3(0.6f));
	setPowerupType(Powerup::PowerTypes::QuickGrapple);

	setScale(float3(1.f));
	attachSphere(float3(), float3(), getScale().x * 0.27f, float3(0.5f));
	initConstantBuffer();
	fillPipeLineInstances();
}

PowerupBox::~PowerupBox()
{
}

void PowerupBox::setPowerupType(Powerup::PowerTypes type)
{
	m_pickupType = type;
	m_meshPowerup.load(Powerup::m_meshFrameNamesPowerup[type]);
	m_meshPowerup.setColor(Powerup::getColorByType(type));
}

Powerup::PowerTypes PowerupBox::getPowerupType() const
{
	return m_pickupType;
}


void PowerupBox::takeDamage(int damage, bool networkDamage)
{
	//todo sound
	float previousHealthFactor = (float)m_health / m_maxHealth;
	// sound
	if (m_soundNames.size() > 0) {
		int nrOfSounds = (int)m_soundNames.size();
		int soundIdx = Clamp<int>((int)((1 - previousHealthFactor) * nrOfSounds), 0, nrOfSounds - 1);

		AudioController* ac = AudioController::getInstance();
		m_mineralSound = ac->createSound(m_soundNames[soundIdx]);
		ac->setPosition(m_mineralSound, getPosition());
		ac->setPitch(m_mineralSound, 0.2f);
		ac->play(m_mineralSound);
	}

	m_health = Clamp<float>(m_health - damage, 0, m_maxHealth); // reduce health
	//todo shake

	float healthFactor = (float)m_health / m_maxHealth;
	if (m_meshFrameNamesShell.size() > 0) {
		int nrOfFrames = (int)m_meshFrameNamesShell.size();
		int meshIdx = Clamp<int>((int)((1 - healthFactor) * nrOfFrames), 0, nrOfFrames - 1);
		m_meshShell.load(m_meshFrameNamesShell[meshIdx]);
		m_meshMineral.load(m_meshFrameNamesMineral[meshIdx]);
		fillPipeLineInstances();
	}

	//todo network damage

	// On death
	if (m_health == 0)
	{
		this->markForDeletion();

		//todo sparkly sparkly particles

		// spawn pickup
		float3 center = getPosition() + getForward() * 0.27f * getScale().x;
		SpawnPowerUp e(center);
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



