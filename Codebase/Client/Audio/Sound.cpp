#include "pch.h"
#include "Sound.h"


#include "ErrorLogger.h"	// Remove?


void Sound::createSound()
{
	id = ac->createSoundInstance(m_data);
}

Sound::Sound(std::string sound, SoundType type)
{
	ac = AudioController::getInstance();
	setSound(sound, type);
}

Sound::Sound()	// Remove this constructor?
{
	ac = AudioController::getInstance();
}

Sound::~Sound()
{
	int index = ac->findID(id);
	if (index >= 0)
	{
		// Make and call function set looping
		ac->m_playlist[index].setLooping(false);
		m_data.looping = false;
	}

}

void Sound::setSound(std::string sound, SoundType type)
{
	// Need to load new buffer etc? Maybe remove this function?
	m_data.sound = sound;
	m_data.type = type;
}

void Sound::play(bool loop)
{


	ErrorLogger::log("!!!!!!!!!!!!!!!! " + m_data.sound + " should START PLAYING now !!!!!!!!!!!!!!!!");


	m_data.looping = loop;

	int index = ac->findID(id);
	if (index >= 0)
	{
		ErrorLogger::log("!!!!!!!!!!!!!!!! " + m_data.sound + " ID found sound EXIST !!!!!!!!!!!!!!!!");

		ac->m_playlist[index].play();
		ac->m_playlist[index].setLooping(loop);
	}
	else
	{
		ErrorLogger::log("!!!!!!!!!!!!!!!! " + m_data.sound + " ID NOT found sound DO NOT exist !!!!!!!!!!!!!!!!");

		createSound();
		ac->m_playlist.back().play();
		ac->m_playlist.back().setLooping(loop);
	}
}

void Sound::pause()
{
	int index = ac->findID(id);
	if (index >= 0)
	{
		ac->m_playlist[index].pause();
	}
}

void Sound::setTimeOffset(float time)
{
	int index = ac->findID(id);
	if (index >= 0)
	{
		ac->m_playlist[index].setTimeOffset(time);
	}
	else
	{
		createSound();
		ac->m_playlist.back().setTimeOffset(time);
	}
}

float Sound::getTimeOffset() const
{
	float time = 0.0;

	int index = ac->findID(id);
	if (index >= 0)
	{
		time = ac->m_playlist[index].getTimeOffset();
	}

	return time;
}

void Sound::setVolume(float volume)
{
	m_data.volume = volume;

	int index = ac->findID(id);
	if (index >= 0)
	{
		ac->m_playlist[index].setVolume(volume);
	}
}

float Sound::getVolume() const
{
	return m_data.volume;
}

void Sound::setPitch(float pitch)
{
	m_data.pitch = pitch;

	int index = ac->findID(id);
	if (index >= 0)
	{
		ac->m_playlist[index].setPitch(pitch);
	}
}

float Sound::getPitch() const
{
	return m_data.pitch;
}

void Sound::setPosition(float3 position, bool relative)
{
	m_data.position = position;
	m_data.relative = relative;

	int index = ac->findID(id);
	if (index >= 0)
	{
		ac->m_playlist[index].setPosition(position, relative);
	}
}

float3 Sound::getPosition() const
{
	return m_data.position;
}

void Sound::setAttenuation(const AttenuationModel& model)
{
	m_data.soundAttenuation = model;
	m_data.effectsEnabled = true;

	int index = ac->findID(id);
	if (index >= 0)
	{
		ac->m_playlist[index].setAttenuation(model);
	}
}

void Sound::setSoundAttenuation(AttenuationFunction function, float rolloff, float offset, bool clamp, float maxClamp, float minClamp, float maxClampEnd, float minClampStart)
{
	AttenuationModel model;
	model.function = function;
	model.rolloff = rolloff;
	model.offset = offset;
	model.clamp = clamp;
	model.clampMax = maxClamp;
	model.clampMin = minClamp;
	model.clampMaxEnd = maxClampEnd;
	model.clampMinStart = minClampStart;

	setAttenuation(model);
}

void Sound::setOcclusionMuffle(float minVolume, float minPitch)
{
	m_data.effectsEnabled = true;
	m_data.minObstructionVolume = minVolume;
	m_data.minObstructionPitch = minPitch;

	int index = ac->findID(id);
	if (index >= 0)
	{
		ac->m_playlist[index].setOcclusionMuffle(minVolume, minPitch);
	}
}

void Sound::setEffects(bool enable)
{
	m_data.effectsEnabled = enable;

	int index = ac->findID(id);
	if (index >= 0)
	{
		ac->m_playlist[index].setEffects(enable);
	}
}

//void Sound::fadeIn(double time)
//{
//	std::shared_ptr<SoundData> data = m_data.lock();
//	if (data)
//	{
//		std::shared_ptr<SoundEvent> fadeInEv = std::make_shared<FadeIn>(m_data, time);
//		AudioController::getInstance()->pushSoundEvent(fadeInEv);
//	}
//	else
//		ErrorLogger::logWarning("(Sound) fadeIn was called but no valid SoundData is attached");
//}

void Sound::fadeIn(double time)		// temp
{

}

void Sound::fadeOut(double time)		// temp
{

}

//void Sound::fadeOut(double time)
//{
//	std::shared_ptr<SoundData> data = m_data.lock();
//	if (data)
//	{
//		std::shared_ptr<SoundEvent> fadeOutEv = std::make_shared<FadeOut>(m_data, time);
//		AudioController::getInstance()->pushSoundEvent(fadeOutEv);
//	}
//	else
//		ErrorLogger::logWarning("(Sound) fadeOut was called but no valid SoundData is attached");
//}

bool Sound::isPlaying() const
{
	bool playing = false;

	int index = ac->findID(id);
	if (index >= 0)
	{
		playing = ac->m_playlist[index].isPlaying();
	}

	return playing;
}

bool Sound::isLooping() const
{
	return m_data.looping;
}

bool Sound::isRelative() const
{
	return m_data.relative;
}

bool Sound::isEffectsEnabled() const
{
	return m_data.effectsEnabled;
}

