#include "pch.h"
#include "Sound.h"
#include "AudioRepository.h"

bool Sound::createSound()
{
	m_id = m_ac->createSoundInstance(m_data);
	return *m_id != -1;
}

void Sound::initialize()
{
	m_ac = AudioController::getInstance();
	m_id = std::make_shared<SoundID>(-1);
}

Sound::Sound(std::string sound, SoundType type)
{
	initialize();
	setSound(sound, type);
}

Sound::Sound()
{
	initialize();
}

Sound::~Sound()
{
	int index = *m_id;
	if (index >= 0)
	{
		m_ac->m_playlist[index].setLooping(false);

		ALenum state = m_ac->m_playlist[index].getState();
		if (state == AL_PAUSED)
		{
			m_ac->m_playlist[index].stop();
		}
	}

}

void Sound::setSound(std::string sound, SoundType type)
{
	m_data.sound = sound;
	m_data.type = type;

	int index = *m_id;
	if (index >= 0)
	{
		Resource<AudioBuffer> bufferResource = AudioRepository::getInstance()->get(sound, false);
		ALuint buffer = 0;
		if (bufferResource.isLoaded())
			buffer = bufferResource.get().getBuffer();

		if (buffer != 0)
		{
			m_ac->m_playlist[index].setBuffer(buffer);
		}
		m_ac->m_playlist[index].setType(type);
	}
}

void Sound::play(bool loop)
{

	int index = *m_id;
	if (index >= 0)
	{
		if (!m_ac->m_playlist[index].isPlaying())
		{
			m_ac->m_playlist[index].play();
		}
		m_ac->m_playlist[index].setLooping(loop);
	}
	else
	{
		if(createSound())
		{
			m_ac->m_playlist.back().play();
			m_ac->m_playlist.back().setLooping(loop);
		}
			
	}
}

void Sound::pause()
{
	int index = *m_id;
	if (index >= 0)
	{
		m_ac->m_playlist[index].pause();
	}
}

void Sound::stop()
{
	int index = *m_id;
	if (index >= 0)
	{
		m_ac->m_playlist[index].stop();
	}
}

void Sound::setTimeOffset(float time)
{
	int index = *m_id;
	if (index >= 0)
	{
		m_ac->m_playlist[index].setTimeOffset(time);
	}
	else
	{
		if(createSound())
		{
			m_ac->m_playlist.back().setTimeOffset(time);
		}
	}
}

float Sound::getTimeOffset() const
{
	float time = 0.0;

	int index = *m_id;
	if (index >= 0)
	{
		time = m_ac->m_playlist[index].getTimeOffset();
	}

	return time;
}

void Sound::setVolume(float volume)
{
	m_data.volume = volume;

	int index = *m_id;
	if (index >= 0)
	{
		m_ac->m_playlist[index].setVolume(volume);
	}
}

float Sound::getVolume() const
{
	return m_data.volume;
}

void Sound::setPitch(float pitch)
{
	m_data.pitch = pitch;

	int index = *m_id;
	if (index >= 0)
	{
		m_ac->m_playlist[index].setPitch(pitch);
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

	int index = *m_id;
	if (index >= 0)
	{
		m_ac->m_playlist[index].setPosition(position, relative);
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

	int index = *m_id;
	if (index >= 0)
	{
		m_ac->m_playlist[index].setAttenuation(model);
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

	int index = *m_id;
	if (index >= 0)
	{
		m_ac->m_playlist[index].setOcclusionMuffle(minVolume, minPitch);
	}
}

void Sound::setEffects(bool enable)
{
	m_data.effectsEnabled = enable;

	int index = *m_id;
	if (index >= 0)
	{
		m_ac->m_playlist[index].setEffects(enable);
	}
}

void Sound::setCulling(bool enable)
{
	m_data.cullingEnabled = enable;

	int index = *m_id;
	if (index >= 0)
	{
		m_ac->m_playlist[index].setCulling(enable);
	}
}

bool Sound::isCullingEnabled() const
{
	return m_data.cullingEnabled;
}

void Sound::setCullingThreshold(float threshold)
{
	m_data.cullingThreshold = threshold;

	int index = *m_id;
	if (index >= 0)
	{
		m_ac->m_playlist[index].setCullingThreshold(threshold);
	}
}

float Sound::getCullingThreshold() const
{
	return m_data.cullingThreshold;
}

void Sound::fadeIn(double time)
{
	int index = *m_id;
	if (index >= 0)
	{
		m_ac->m_playlist[index].startFadeIn(time);
	}
}

void Sound::fadeOut(double time)
{
	int index = *m_id;
	if (index >= 0)
	{
		m_ac->m_playlist[index].startFadeOut(time);
	}
}

bool Sound::isPlaying() const
{
	bool playing = false;

	int index = *m_id;
	if (index >= 0)
	{
		playing = m_ac->m_playlist[index].isPlaying();
	}

	return playing;
}

bool Sound::isLooping() const
{
	bool looping = false;

	int index = *m_id;
	if (index >= 0)
	{
		looping = m_ac->m_playlist[index].isLooping();
	}

	return looping;
}

bool Sound::isRelative() const
{
	return m_data.relative;
}

bool Sound::isEffectsEnabled() const
{
	return m_data.effectsEnabled;
}

