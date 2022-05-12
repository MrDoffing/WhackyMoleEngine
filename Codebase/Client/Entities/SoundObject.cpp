#include "pch.h"
#include "SoundObject.h"

void SoundObject::_draw(const float4x4& matrix)
{
}

DirectX::BoundingBox SoundObject::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void SoundObject::setPosition(float3 position)
{
	Transformation::setPosition(position);
	m_sound.setPosition(position);
}

void SoundObject::update(double dt)
{
	if (m_isMarkedForDel && !m_sound.isPlaying())
		GameObject::markForDeletion(); // delete sound object when done
}

void SoundObject::initilize(std::string sound, float3 position, float soundRange, float volume)
{
	m_sound.createSound(sound);
	setPosition(position);
	m_sound.setSoundAttenuation(customNegativeExponentialAttenuation, 3, soundRange);
	m_sound.setVolume(volume);
	m_sound.play();
}

Sound& SoundObject::getSound()
{
	return m_sound;
}

void SoundObject::markForDeletion()
{
	m_isMarkedForDel = true;
	if (!m_sound.isPlaying())
		GameObject::markForDeletion();
}

SoundObject::SoundObject() : GameObject(Identifier::GetClassID<SoundObject>(), PhysicsType::Static)
{
}
