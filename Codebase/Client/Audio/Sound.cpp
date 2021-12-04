#include "pch.h"
#include "Sound.h"
#include "AudioController.h"

Sound::Sound(std::string sound, SoundType type, bool streamAudio)
{
	AudioController* ac = AudioController::getInstance();
	std::shared_ptr<SoundData> data = ac->createSoundData(sound, type, streamAudio).lock();
	if (data)
	{
		data->connectedToSound = true;
		m_data = data;
	}
}

Sound::Sound()
{
}

Sound::~Sound()
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		if (!data->streamingData)
			alSourcei(data->source, AL_LOOPING, false);
		data->looping = false;

		data->connectedToSound = false;
	}

}

void Sound::createSound(std::string sound, SoundType type, bool streamAudio)
{
	AudioController* ac = AudioController::getInstance();
	std::shared_ptr<SoundData> data = ac->createSoundData(sound, type, streamAudio).lock();
	if (data)
	{
		data->connectedToSound = true;
		m_data = data;
	}
}

void Sound::play(bool loop)
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		ALint state;
		alGetSourcei(data->source, AL_SOURCE_STATE, &state);

		data->looping = loop;

		if (state != AL_PLAYING)
			data->startPlaying = true;
	}
}

void Sound::pause()
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		data->startPlaying = false;
		alSourcePause(data->source);
	}
}

void Sound::setTimeOffset(float time)
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		if (!data->streamingData)
		{
			alSourcef(data->source, AL_SEC_OFFSET, time);
		}
		else
		{
			bool streamActive = data->streamActive, startPlaying = data->startPlaying;

			/*
			** This might be a problem if a a reading thread sets streamingActive to
			** false.
			*/

			data->streamActive = false;
			data->startPlaying = false;

			/*
			** In the future, somthing more might need to be done to tell the streaming
			** thread to stop filling the buffers before emptying them.
			*/

			// Stop the music and clear the buffers
			alSourceStop(data->source);
			alSourcei(data->source, AL_BUFFER, 0);

			// Forward the file reader to the right offset
			sf::Time sfTime = sf::seconds(time);
			data->fileStream.seek(sfTime);

			// Rewind back the read cursor to the first buffer
			alSourceRewind(data->source);


			data->streamActive = streamActive;
			data->startPlaying = startPlaying;
		}
	}
}

float Sound::getTimeOffset() const
{
	float time = 0.0;

	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		if (!data->streamingData)
		{
			alGetSourcef(data->source, AL_SEC_OFFSET, &time);
		}
		else
		{
			sf::Time sfTime = data->fileStream.getTimeOffset();
			time = sfTime.asSeconds();
		}
	}

	return time;
}

void Sound::setVolume(float volume)
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
		data->instanceVolume = volume;
}

float Sound::getVolume() const
{
	float volume = 0.0f;

	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
		volume = data->instanceVolume;

	return volume;
}

void Sound::setPitch(float pitch)
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
		data->instancePitch = pitch;
}

float Sound::getPitch() const
{
	float pitch = 0.0f;

	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
		pitch = data->instancePitch;

	return pitch;
}

void Sound::setPosition(float3 position, bool relative)
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		alSourcei(data->source, AL_SOURCE_RELATIVE, relative);
		alSource3f(data->source, AL_POSITION, position.x, position.y, -position.z);
	}
}

float3 Sound::getPosition() const
{
	float3 position;

	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		alGetSource3f(data->source, AL_POSITION, &position.x, &position.y, &position.z);
		position.z = -position.z;
	}

	return position;
}

void Sound::setSoundAttenuation(AttenuationModel model)
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		data->soundAttenuation = model;
		data->soundAttenuationAttached = true;
	}
}

void Sound::setSoundAttenuation(AttenuationFunction function, float rolloff, float offset, bool clamp, float maxClamp, float minClamp, float maxClampEnd, float minClampStart)
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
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

		data->soundAttenuation = model;
		data->soundAttenuationAttached = true;
	}
}

bool Sound::isPlaying() const
{
	bool playing = false;

	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		ALint state;

		alGetSourcei(data->source, AL_SOURCE_STATE, &state);

		if (state == AL_PLAYING)
			playing = true;
	}

	return playing;
}

bool Sound::isLooping() const
{
	bool looping = false;

	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
		looping = data->looping;

	return looping;
}

bool Sound::isRelative() const
{
	ALint relative = 0;

	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
		alGetSourcei(data->source, AL_SOURCE_RELATIVE, &relative);

	return relative;
}

