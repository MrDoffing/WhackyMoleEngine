#include "pch.h"
#include "Sound.h"
#include "AudioController.h"
#include "ErrorLogger.h"

Sound::Sound(std::string sound, SoundType type, bool streamAudio)
{
	AudioController* ac = AudioController::getInstance();
	std::shared_ptr<SoundData> data = ac->createSoundData(sound, type, streamAudio).lock();
	if (data)
	{
		data->connectedToSound = true;
		m_data = data;
	}
	else
		ErrorLogger::logWarning("(Sound) Constructor did not create sound, invalid SoundData");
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
			//alSourcei(data->source, AL_LOOPING, false);
			alCall(alSourcei, data->source, AL_LOOPING, false);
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
		if (!m_data.expired())
		{
			std::shared_ptr<SoundData> oldData = m_data.lock();
			oldData->connectedToSound = false;
		}

		data->connectedToSound = true;
		m_data = data;
	}
	else
		ErrorLogger::logWarning("(Sound) createSound did not create a sound, invalid SoundData");
}

void Sound::play(bool loop)
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		ALint state;
		//alGetSourcei(data->source, AL_SOURCE_STATE, &state);
		alCall(alGetSourcei, data->source, AL_SOURCE_STATE, &state);

		data->looping = loop;

		if (state != AL_PLAYING)
			data->startPlaying = true;
	}
	else
		ErrorLogger::logWarning("(Sound) play was called but no valid SoundData is attached");
}

void Sound::pause()
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		data->startPlaying = false;
		//alSourcePause(data->source);
		alCall(alSourcePause, data->source);
	}
	else
		ErrorLogger::logWarning("(Sound) pause was called but no valid SoundData is attached");
}

void Sound::setTimeOffset(float time)
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		if (!data->streamingData)
		{
			//alSourcef(data->source, AL_SEC_OFFSET, time);
			alCall(alSourcef, data->source, AL_SEC_OFFSET, time);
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
			//alSourceStop(data->source);
			alCall(alSourceStop, data->source);
			//alSourcei(data->source, AL_BUFFER, 0);
			alCall(alSourcei, data->source, AL_BUFFER, 0);

			// Forward the file reader to the right offset
			sf::Time sfTime = sf::seconds(time);
			data->fileStream.seek(sfTime);

			// Rewind back the read cursor to the first buffer
			//alSourceRewind(data->source);
			alCall(alSourceRewind, data->source);


			data->streamActive = streamActive;
			data->startPlaying = startPlaying;
		}
	}
	else
		ErrorLogger::logWarning("(Sound) setTimeOffset was called but no valid SoundData is attached");
}

float Sound::getTimeOffset() const
{
	float time = 0.0;

	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		if (!data->streamingData)
		{
			//alGetSourcef(data->source, AL_SEC_OFFSET, &time);
			alCall(alGetSourcef, data->source, AL_SEC_OFFSET, &time);
		}
		else
		{
			sf::Time sfTime = data->fileStream.getTimeOffset();
			time = sfTime.asSeconds();
		}
	}
	else
		ErrorLogger::logWarning("(Sound) getTimeOffset was called but no valid SoundData is attached");

	return time;
}

void Sound::setVolume(float volume)
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
		data->instanceVolume = volume;
	else
		ErrorLogger::logWarning("(Sound) setVolume was called but no valid SoundData is attached");
}

float Sound::getVolume() const
{
	float volume = 0.0f;

	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
		volume = data->instanceVolume;
	else
		ErrorLogger::logWarning("(Sound) getVolume was called but no valid SoundData is attached");

	return volume;
}

void Sound::setPitch(float pitch)
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
		data->instancePitch = pitch;
	else
		ErrorLogger::logWarning("(Sound) setPitch was called but no valid SoundData is attached");
}

float Sound::getPitch() const
{
	float pitch = 0.0f;

	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
		pitch = data->instancePitch;
	else
		ErrorLogger::logWarning("(Sound) getPitch was called but no valid SoundData is attached");

	return pitch;
}

void Sound::setPosition(float3 position, bool relative)
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		//alSourcei(data->source, AL_SOURCE_RELATIVE, relative);
		alCall(alSourcei, data->source, AL_SOURCE_RELATIVE, relative);
		//alSource3f(data->source, AL_POSITION, position.x, position.y, -position.z);
		alCall(alSource3f, data->source, AL_POSITION, position.x, position.y, -position.z);
	}
	else
		ErrorLogger::logWarning("(Sound) setPosition was called but no valid SoundData is attached");
}

float3 Sound::getPosition() const
{
	float3 position;

	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		//alGetSource3f(data->source, AL_POSITION, &position.x, &position.y, &position.z);
		alCall(alGetSource3f, data->source, AL_POSITION, &position.x, &position.y, &position.z);
		position.z = -position.z;
	}
	else
		ErrorLogger::logWarning("(Sound) getPosition was called but no valid SoundData is attached");

	return position;
}

void Sound::setSoundAttenuation(AttenuationModel model)
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		data->soundAttenuation = model;
		data->effectsEnabled = true;
	}
	else
		ErrorLogger::logWarning("(Sound) setSoundAttenuation was called but no valid SoundData is attached");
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
		data->effectsEnabled = true;
	}
	else
		ErrorLogger::logWarning("(Sound) setSoundAttenuation was called but no valid SoundData is attached");
}

void Sound::setOcclusionMuffle(float minVolume, float minPitch)
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		data->effectsEnabled = true;
		data->minObstructionVolume = minVolume;
		data->minObstructionPitch = minPitch;
	}
	else
		ErrorLogger::logWarning("(Sound) setOcclusionMuffle was called but no valid SoundData is attached");
}

void Sound::setEffects(bool enable)
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
		data->effectsEnabled = enable;
	else
		ErrorLogger::logWarning("(Sound) setEffects was called but no valid SoundData is attached");
}

void Sound::fadeIn(double time)
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		std::shared_ptr<SoundEvent> fadeInEv = std::make_shared<FadeIn>(m_data, time);
		AudioController::getInstance()->pushSoundEvent(fadeInEv);
	}
	else
		ErrorLogger::logWarning("(Sound) fadeIn was called but no valid SoundData is attached");
}

void Sound::fadeOut(double time)
{
	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		std::shared_ptr<SoundEvent> fadeOutEv = std::make_shared<FadeOut>(m_data, time);
		AudioController::getInstance()->pushSoundEvent(fadeOutEv);
	}
	else
		ErrorLogger::logWarning("(Sound) fadeOut was called but no valid SoundData is attached");
}

bool Sound::isPlaying() const
{
	bool playing = false;

	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		ALint state;

		//alGetSourcei(data->source, AL_SOURCE_STATE, &state);
		alCall(alGetSourcei, data->source, AL_SOURCE_STATE, &state);

		if (state == AL_PLAYING)
			playing = true;
	}
	else
		ErrorLogger::logWarning("(Sound) isPlaying was called but no valid SoundData is attached");

	return playing;
}

bool Sound::isLooping() const
{
	bool looping = false;

	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
		looping = data->looping;
	else
		ErrorLogger::logWarning("(Sound) isLooping was called but no valid SoundData is attached");

	return looping;
}

bool Sound::isRelative() const
{
	ALint relative = 0;

	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
		//alGetSourcei(data->source, AL_SOURCE_RELATIVE, &relative);
		alCall(alGetSourcei, data->source, AL_SOURCE_RELATIVE, &relative);
	else
		ErrorLogger::logWarning("(Sound) isRelative was called but no valid SoundData is attached");

	return relative;
}

