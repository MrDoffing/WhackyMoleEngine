#include "pch.h"
#include "SoundEntity.h"
#include "SoundEntityManager.h"

void SoundEntity::reset()
{
	m_activeSoundItems = -1;
	m_soundItems.clear();
}

void SoundEntity::updateSoundItems()
{
	reset();
	if (m_soundDescription.isLoaded()) {
		m_latestRead = m_soundDescription.getAge();
		const SoundEntityDesc& soundDesc = m_soundDescription.get();
		m_soundItems.resize(soundDesc.m_items.size());
		for (size_t i = 0; i < soundDesc.m_items.size(); i++)
		{
			const SoundEntityDesc::Item& item = soundDesc.m_items[i];
			for (size_t iSound = 0; iSound < m_soundItems[i].size(); iSound++)
			{
				Sound& sound = m_soundItems[i][iSound];
				updateSound(sound, i);
			}
		}
	}
}

void SoundEntity::updateSound(Sound& sound, int itemIndex) const
{
	if (!m_soundDescription.isLoaded())
		return; // not loaded
	const SoundEntityDesc& soundDesc = m_soundDescription.get();
	if (itemIndex < 0 || itemIndex >= soundDesc.m_items.size())
		return; // out of range
	const SoundEntityDesc::Item& item = soundDesc.m_items[itemIndex];

	// Item
	sound.setSound(item.m_soundPath, SoundType::Effect);
	// pitch: random every call to play
	sound.setVolume(item.m_volume);
	// Looping
	// ... handled at update
	// Effect
	if (soundDesc.m_effect.m_enabled) {
		// Attenuation
		AttenuationModel model;
		model.function = AttenuationFunc::AsMethod(soundDesc.m_effect.m_attenuation.m_func);
		model.rolloff = soundDesc.m_effect.m_attenuation.m_rolloff;
		model.offset = soundDesc.m_effect.m_attenuation.m_offset;
		model.clamp = soundDesc.m_effect.m_attenuation.m_clamp.m_enabled;
		if (model.clamp) {
			model.clampMax = soundDesc.m_effect.m_attenuation.m_clamp.m_max;
			model.clampMin = soundDesc.m_effect.m_attenuation.m_clamp.m_min;
			model.clampMaxEnd = soundDesc.m_effect.m_attenuation.m_clamp.m_maxEnd;
			model.clampMinStart = soundDesc.m_effect.m_attenuation.m_clamp.m_minStart;
		}
		sound.setAttenuation(model);
		// Muffle
		sound.setOcclusionMuffle(soundDesc.m_effect.m_muffle.m_minVolume, soundDesc.m_effect.m_muffle.m_minPitch);
	}
	// Culling
	sound.setCulling(soundDesc.m_culling.m_enabled);
	if (soundDesc.m_culling.m_enabled) {
		sound.setCullingThreshold(soundDesc.m_culling.m_threshold);
	}
	// Time Offset
	sound.setTimeOffset(soundDesc.m_timeOffset);

	// Position
	if (m_usingPosition)
		sound.setPosition(m_position);
}

void SoundEntity::update(double dt)
{
	if (m_soundDescription.isLoaded()) {
		// reload resource if updated
		bool resourceNeedsUpdate = m_latestRead < m_soundDescription.getAge();
		if (resourceNeedsUpdate) {
			updateSoundItems();
		}

		// handle looping
		const SoundEntityDesc& soundDesc = m_soundDescription.get();
		if (soundDesc.m_looping) {
			if (m_activeSoundItems != -1 && !isPlaying())
				play();
		}
	}
}

void SoundEntity::setSound(std::string soundEntityDescriptionIdentifier)
{
	m_loadedIdentifier = soundEntityDescriptionIdentifier;
	std::string path = soundEntityDescriptionIdentifier + "." + std::string(SOUND_ENTITY_ENDIAN);
	m_soundDescription = SoundEntityRepository::getInstance()->get(path);
	if (m_soundDescription.isLoaded())
		updateSoundItems();
}

std::string SoundEntity::getSound() const
{
	return m_loadedIdentifier;
}

void SoundEntity::play()
{
	if (m_soundItems.size() == 0)
		return;

	if (m_activeSoundItems != -1) {
		// find new but not the same
		if (m_soundItems.size() > 1) {
			int idxOffset = 1 + (rand() % (m_soundItems.size() - 1));
			m_activeSoundItems = (m_activeSoundItems + idxOffset) % m_soundItems.size();
		}
	}
	else {
		// find new
		m_activeSoundItems = rand() % m_soundItems.size();
	}

	// get sound instance
	Sound* availSound = nullptr;
	for (size_t i = 0; i < m_soundItems[m_activeSoundItems].size(); i++)
	{
		if (!m_soundItems[m_activeSoundItems][i].isPlaying()) {
			availSound = &m_soundItems[m_activeSoundItems][i]; // reuse instance
		}
	}
	if (availSound == nullptr) {
		// create new instance
		m_soundItems[m_activeSoundItems].push_back(Sound());
		availSound = &m_soundItems[m_activeSoundItems].back();
		updateSound(*availSound, m_activeSoundItems);
	}

	// set pitch
	float pitch = 1.f;
	if (m_soundDescription.isLoaded()) {
		float2 range = m_soundDescription.get().m_items[m_activeSoundItems].m_pitchRange;
		if (range.x == range.y)
			pitch = range.x;
		else
			pitch = RandomFloat(range.x, range.y);
	}
	availSound->setPitch(pitch);

	availSound->play();
}

//void SoundEntity::pause()
//{
//	for (size_t iItem = 0; iItem < m_soundItems.size(); iItem++)
//	{
//		for (size_t iSound = 0; iSound < m_soundItems[iItem].size(); iSound++)
//		{
//			m_soundItems[iItem][iSound].pause();
//		}
//	}
//	m_activeSoundItems = -1;
//}

void SoundEntity::stop()
{
	for (size_t iItem = 0; iItem < m_soundItems.size(); iItem++)
	{
		for (size_t iSound = 0; iSound < m_soundItems[iItem].size(); iSound++)
		{
			m_soundItems[iItem][iSound].stop();
		}
	}
	m_activeSoundItems = -1;
}

bool SoundEntity::isPlaying() const
{
	// check if any instance is playing
	for (size_t iItem = 0; iItem < m_soundItems.size(); iItem++)
	{
		for (size_t iSound = 0; iSound < m_soundItems[iItem].size(); iSound++)
		{
			if (m_soundItems[iItem][iSound].isPlaying())
				return true;
		}
	}
	return false;
}

void SoundEntity::setPosition(float3 position)
{
	// set position of all existing sounds
	for (size_t iItem = 0; iItem < m_soundItems.size(); iItem++)
	{
		for (size_t iSound = 0; iSound < m_soundItems[iItem].size(); iSound++)
		{
			m_soundItems[iItem][iSound].setPosition(position);
		}
	}

	m_position = position;
	m_usingPosition = true;
}

float3 SoundEntity::getPosition() const
{
	return m_position;
}

SoundEntity::SoundEntity(std::string soundEntityDescriptionIdentifier)
{
	SoundEntityManager::addRef(this);
	setSound(soundEntityDescriptionIdentifier);
}

SoundEntity::SoundEntity()
{
	SoundEntityManager::addRef(this);
}

SoundEntity::~SoundEntity()
{
	if (isPlaying())
		stop();
	SoundEntityManager::delRef(this);
}
