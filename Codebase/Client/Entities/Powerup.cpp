#include "pch.h"
#include "Powerup.h"
#include "Graphics.h"

void Powerup::_draw(const float4x4& matrix)
{
	Graphics::getInstance()->debugDraw_model("sphere.fbx", matrix, float3(1, 1, 1));

}

Powerup::Powerup() : GameObject(Identifier::GetClassID<Powerup>(), PhysicsType::Static)
{
}

Powerup::~Powerup()
{
}

/******************************************************/
/******************************************************/
/******************************************************/

void PowerupBox::_draw(const float4x4& matrix)
{
	m_mesh.draw(matrix);
}

PowerupBox::PowerupBox() : GameObject(Identifier::GetClassID<PowerupBox>(), PhysicsType::Static)
{
	Taggable::attachTag(Tag::Tag_Hitable);
	m_mesh.load(m_meshFrameNames[0]);

}

PowerupBox::~PowerupBox()
{
}

void PowerupBox::fillPipelineInstances()
{
}

void PowerupBox::setHitBox()
{
	float3 position = getPosition();
	
	attachBox(float3(), float3(), float3(0.5f), float3(0.5f));
	setActorPosition(position);
}

void PowerupBox::takeDamage(int damage, bool networkDamage)
{
	//todo sound


	m_health = Clamp<float>(m_health - damage, 0, m_maxHealth); // reduce health
	//todo shake

	float healthFactor = (float)m_health / m_maxHealth;
	m_mesh.setColor(m_mesh.getColor() * Map(healthFactor, 0, 1, 0.3f, 1));	
	if (m_meshFrameNames.size() > 0) {
		int nrOfFrames = (int)m_meshFrameNames.size();
		int meshIdx = Clamp<int>((int)((1 - healthFactor) * nrOfFrames), 0, nrOfFrames - 1);
		m_mesh.load(m_meshFrameNames[meshIdx]);

		fillPipelineInstances();
	}

	//todo network damage

	// On death
	if (m_health == 0)
	{
		this->markForDeletion();

		//todo sparkly sparkly particles

		// spawn pickup
		SpawnPowerUp e(getPosition());
	}
}


