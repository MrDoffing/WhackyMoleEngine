#pragma once
#include "Sound.h"
#include "SoundEntityRepository.h"

class SoundEntityManager;

class SoundEntity {
private:
	friend SoundEntityManager;

	time_t m_latestRead = 0;
	std::string m_loadedIdentifier;
	Resource<SoundEntityDesc> m_soundDescription;

	std::vector<std::vector<Sound>> m_soundItems;
	int m_activeSoundItems = -1;

	bool m_usingPosition = false;
	float3 m_position;

private:
	void reset();
	void updateSoundItems();

	void updateSound(Sound& sound, int itemIndex) const;

	void update(double dt);

public:

	void setSound(std::string soundEntityDescriptionIdentifier);
	std::string getSound() const;

	void play();

	//void pause(); // no use case for pause

	void stop();

	bool isPlaying() const;

	void setPosition(float3 position);
	float3 getPosition() const;

	SoundEntity(std::string soundEntityDescriptionIdentifier);
	SoundEntity();
	~SoundEntity();
};
