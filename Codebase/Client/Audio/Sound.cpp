#include "pch.h"
#include "Sound.h"
#include "AudioController.h"
#include "MarchingCubeHandler.h"

void Sound::resetValues()
{
	AudioController* ac = AudioController::getInstance();
	float volume = m_data->instanceVolume * ac->getMasterVolume();

	if (m_data->type == SoundType::Effect)
		volume *= ac->getEffectsVolume();
	else
		volume *= ac->getMusicVolume();

	float gain = Map(volume, 0.0f, 1.0f, ac->getMinGain(), ac->getMaxGain());
	alSourcef(m_data->source, AL_GAIN, gain);
	alSourcef(m_data->source, AL_PITCH, m_data->instancePitch);
}

void Sound::updateSoundAttenuation()
{
	AudioController* ac = AudioController::getInstance();

	float3 sourcePos, listenerPos;
	
	alGetSource3f(m_data->source, AL_POSITION, &sourcePos.x, &sourcePos.y, &sourcePos.z);
	sourcePos.z = -sourcePos.z;

	if (!isRelative())
		listenerPos = ac->getListenerPosition();

	float distance = float3(listenerPos - sourcePos).Length();
	AttenuationModel* model = &m_data->soundAttenuation;
	float attenuationVolume = model->function(distance, model->rolloff, model->offset);

	if (model->clamp)
	{
		if (distance <= model->clampMaxEnd)
			attenuationVolume = model->clampMax;
		else if (distance >= model->clampMinStart)
			attenuationVolume = model->clampMin;
	}

	float gain = 0.0f;
	alGetSourcef(m_data->source, AL_GAIN, &gain);
	alSourcef(m_data->source, AL_GAIN, gain * attenuationVolume);
}

void Sound::updateObstruction()
{
	if (m_terrain == nullptr)
	{

	}
}

Sound::Sound(std::shared_ptr<SoundData> data)
{
	data->soundUpdate = this;
	data = data;
}

Sound::~Sound()
{
	m_data->deleteSound = true;
}

void Sound::update(double dt)
{
	// Reset Volume and Pitch
	resetValues();

	// Update sound volume based on distance from listener
	updateSoundAttenuation();
	// Update sound volume/pitch based on how much terrain is between
	// sound source and listener
	updateObstruction();
}

void Sound::play(bool loop)
{
	ALint state;
	alGetSourcei(m_data->source, AL_SOURCE_STATE, &state);

	m_data->looping = loop;

	if (state != AL_PLAYING)
		m_data->startPlaying = true;
}

void Sound::pause()
{
	m_data->startPlaying = false;
	alSourcePause(m_data->source);
}

void Sound::setTimeOffset(float time)
{
	if (m_data->streamingData)
	{
		alSourcef(m_data->source, AL_SEC_OFFSET, time);
	}
	else 
	{
		bool streamActive = m_data->streamActive, playing = m_data->startPlaying;

		/*
		** This might be a problem if a a reading thread sets streamingActive to
		** false.
		*/

		m_data->streamActive = false;
		m_data->startPlaying = false;

		/*
		** In the future, somthing more might need to be done to tell the streaming
		** thread to stop filling the buffers before emptying them.
		*/

		// Stop the music and clear the buffers
		alSourceStop(m_data->source);
		alSourcei(m_data->source, AL_BUFFER, 0);

		// Forward the file reader to the right offset
		sf::Time sfTime = sf::seconds(time);
		m_data->fileStream->seek(sfTime);

		/*
		**	Instead of loading in a new buffer here, load them in AudioController by 
		** cheking if stream is still active?
		*/

		// Load in the data from the new offset and queue the buffers
		/*unsigned int readData = 0;
		for (unsigned int i = 0; i < data->buffers.size(); i++) {
			readData = loadStream(data->fileStream, data->buffers[i], data->looping);

			if (readData > 0)
				alSourceQueueBuffers(data->source, 1, &data->buffers[i]);
			else
				break;
		}*/


		// Rewind back the read cursor to the first buffer
		alSourceRewind(m_data->source);


		m_data->streamActive = streamActive;
		m_data->startPlaying = playing;

		//if (data->playing)
		//	alSourcePlay(data->source);
	}
}

float Sound::getTimeOffset() const
{
	float time = 0.0;

	if (m_data->streamingData)
	{
		alGetSourcef(m_data->source, AL_SEC_OFFSET, &time);
	}
	else
	{
		sf::Time sfTime = m_data->fileStream->getTimeOffset();
		time = sfTime.asSeconds();
	}

	return time;
}

void Sound::setVolume(float volume)
{
	m_data->instanceVolume = volume;
}

float Sound::getVolume() const
{
	return m_data->instanceVolume;
}

void Sound::setPitch(float pitch)
{
	m_data->instancePitch = pitch;
}

float Sound::getPitch() const
{
	return m_data->instancePitch;
}

void Sound::setPosition(float3 position, bool relative)
{
	alSourcei(m_data->source, AL_SOURCE_RELATIVE, relative);
	alSource3f(m_data->source, AL_POSITION, position.x, position.y, -position.z);
}

float3 Sound::getPosition() const
{
	float3 position;

	alGetSource3f(m_data->source, AL_POSITION, &position.x, &position.y, &position.z);
	position.z = -position.z;

	return position;
}

void Sound::setSoundAttenuation(AttenuationModel model)
{
	m_data->soundAttenuation = model;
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

	m_data->soundAttenuation = model;
}

void Sound::setTerrain(std::shared_ptr<MarchingCubeHandler> terrain)
{
	m_terrain = terrain;
}

bool Sound::isPlaying() const
{
	ALint state;
	bool playing = false;

	alGetSourcei(m_data->source, AL_SOURCE_STATE, &state);

	if (state == AL_PLAYING)
		playing = true;

	return playing;
}

bool Sound::isLooping() const
{
	return m_data->looping;
}

bool Sound::isRelative() const
{
	ALint relative = 0;

	alGetSourcei(m_data->source, AL_SOURCE_RELATIVE, &relative);

	return relative;
}

