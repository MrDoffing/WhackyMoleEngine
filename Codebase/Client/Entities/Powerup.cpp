#include "pch.h"
#include "Powerup.h"
#include "Graphics.h"
#include "Scene.h"

void Powerup::_draw(const float4x4& matrix)
{
	Graphics::getInstance()->debugDraw_model("sphere.fbx", matrix, m_color);

}

Powerup::Powerup() : GameObject(Identifier::GetClassID<Powerup>(), PhysicsType::Static)
{
	setScale(float3(0.2f));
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

		NetworkPowerup p;
		p.claimId = Client::getInstance()->m_clientId;
		p.networkId = m_networkId;
		p.type = m_powerupType;
		Client::getInstance()->sendTCPData(ClientToServer::packageType::ClaimPowerUp, p);

		markForDeletion();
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

int Powerup::getNetworkId()
{
	return m_networkId;
}

void Powerup::setNetworkId(int id)
{
	m_networkId = id;
}

PowerupType Powerup::getPowerupType() const
{
	return m_powerupType;
}

void Powerup::setColorByType()
{
	switch (m_powerupType)
	{
	case 0:
		m_color = float3(1.f, 0.f, 0.f);
		break;

	case 1:
		m_color = float3(1.f, 1.f, 0.f);
		break;

	case 2:
		m_color = float3(0.f, 1.f, 0.f);
		break;


	}
}

/******************************************************/
/******************************************************/
/******************************************************/

void PowerupBox::_draw(const float4x4& matrix)
{
	m_mesh.draw();
}

void PowerupBox::onTransformChange()
{
	float3 position = getPosition();
	m_mesh.setPosition(position);
	m_mesh.setScale(getScale());
	m_mesh.setRotation(getRotation());
	setActorPosition(position);

}

PowerupBox::PowerupBox() : GameObject(Identifier::GetClassID<PowerupBox>(), PhysicsType::Static)
{
	Taggable::attachTag(Tag::Tag_Hitable);
	m_mesh.load(m_meshFrameNames[0]);
	setScale(float3(0.2f));
	attachBox(float3(), DirectX::SimpleMath::Quaternion(), getScale(), float3(0.5f));

}

PowerupBox::~PowerupBox()
{
}

int PowerupBox::getNetworkId()
{
	return m_networkId;
}

void PowerupBox::setNetworkId(int id)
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
	m_mesh.setColor(m_mesh.getColor() * Map(healthFactor, 0, 1, 0.3f, 1));
	if (m_meshFrameNames.size() > 0) {
		int nrOfFrames = (int)m_meshFrameNames.size();
		int meshIdx = Clamp<int>((int)((1 - healthFactor) * nrOfFrames), 0, nrOfFrames - 1);
		m_mesh.load(m_meshFrameNames[meshIdx]);
	}

	//todo network damage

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
	return m_mesh.getLocalBoundingBox();
}

bool PowerupBox::raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	return m_mesh.raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal);
}



