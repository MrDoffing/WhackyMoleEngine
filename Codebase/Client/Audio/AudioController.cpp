#include "pch.h"
#include "AudioController.h"
#include "ErrorLogger.h"
#include "Graphics.h"
#include "Profiler.h"

AudioController AudioController::m_this;

int AudioController::findID(SoundID id) const
{
	for (int i = 0; i < m_playlist.size(); i++)
	{
		if (m_playlist[i]->id == id)
			return i;
	}
	return -1;
}

int AudioController::findEffect(std::string sound) const
{
	for (int i = 0; i < m_library.size(); i++)
	{
		if (m_library[i].name == sound)
			return i;
	}
	return -1;
}

void AudioController::deleteSoundData(unsigned int index)
{
	if (index >= m_playlist.size())
		ErrorLogger::logWarning("(AudioController) deleteSoundData recived invalid index");
	else
	{
		//alSourceStop(m_playlist[index]->source);
		alCall(alSourceStop, m_playlist[index]->source);

		//alSource3i(m_playlist[index]->source, AL_AUXILIARY_SEND_FILTER, 1, 0, NULL);
		alCall(alSource3i, m_playlist[index]->source, AL_AUXILIARY_SEND_FILTER, 1, 0, NULL);

		//alSourcei(m_playlist[index]->source, AL_BUFFER, 0);
		alCall(alSourcei, m_playlist[index]->source, AL_BUFFER, 0);
		//alDeleteSources(1, &m_playlist[index]->source);
		alCall(alDeleteSources, 1, &m_playlist[index]->source);

		if (m_playlist[index]->streamingData == true)
			//alDeleteBuffers((ALsizei)m_playlist[index]->buffers.size(), &m_playlist[index]->buffers.data()[0]);
			alCall(alDeleteBuffers, (ALsizei)m_playlist[index]->buffers.size(), &m_playlist[index]->buffers.data()[0]);

		m_playlist.erase(m_playlist.begin() + index);
	}
}

bool AudioController::load(std::string sound)
{
	bool audioLoaded = false;

	if (m_audioDevice != nullptr && alcGetCurrentContext() != nullptr)
	{
		std::string path = m_pre_path + sound + m_fileEnding;
		ALuint buffer = readFile(path);

		if (buffer == 0)
		{
			//failed loading
			ErrorLogger::logError("(AudioController) failed loading sound: " + path);
		}
		else
		{
			m_library.resize(m_library.size() + 1);
			m_library[m_library.size() - 1].buffer = buffer;
			m_library[m_library.size() - 1].name = sound;
			audioLoaded = true;
		}
	}
	return audioLoaded;
}

unsigned int AudioController::loadStream(sf::InputSoundFile& file, ALuint buffer, bool loop)
{
	std::vector<sf::Int16> soundData;
	soundData.resize(bufferSize);
	sf::Uint64 count = 0, readData = 0;

	do
	{
		readData = file.read(&soundData.data()[count], bufferSize - count);
		count += readData;

		if (loop && count < bufferSize)
			file.seek(0);

	} while (loop && count < bufferSize);


	ALenum format;
	if (file.getChannelCount() == 1)
		format = AL_FORMAT_MONO16;
	else if (file.getChannelCount() == 2)
		format = AL_FORMAT_STEREO16;
	else
	{
		ErrorLogger::logError("(AudioController) Unsuported sound format for file");
		return 0;
	}

	unsigned int numOfBytes = (unsigned int)soundData.size() * sizeof(sf::Int16);
	//alBufferData(buffer, format, soundData.data(), numOfBytes, file.getSampleRate());
	alCall(alBufferData, buffer, format, soundData.data(), numOfBytes, file.getSampleRate());

	return (unsigned int)count;
}

void AudioController::updateStream(std::shared_ptr<SoundData> soundData)
{
	ALenum state;
	//alGetSourcei(soundData->source, AL_SOURCE_STATE, &state);
	alCall(alGetSourcei, soundData->source, AL_SOURCE_STATE, &state);

	if (soundData->streamActive && state == AL_STOPPED) // Sound stream completely ran out of data, refill it
	{
		// Clear buffers
		//alSourcei(soundData->source, AL_BUFFER, 0);
		alCall(alSourcei, soundData->source, AL_BUFFER, 0);

		// Refill buffers
		unsigned int readData = 0;
		for (unsigned int i = 0; i < numOfBuffers; i++) {
			readData = loadStream(soundData->fileStream, soundData->buffers[i], soundData->looping);

			if (readData > 0)
				//alSourceQueueBuffers(soundData->source, 1, &soundData->buffers[i]);
				alCall(alSourceQueueBuffers, soundData->source, 1, &soundData->buffers[i]);
			else
			{
				break;
			}
		}

		// Start playing again
		//alSourceRewind(soundData->source);
		alCall(alSourceRewind, soundData->source);
		//alSourcePlay(soundData->source);
		alCall(alSourcePlay, soundData->source);
	}
	else
	{
		// Check how many buffers have been used 
		ALint buffersProcessed = 0;
		//alGetSourcei(soundData->source, AL_BUFFERS_PROCESSED, &buffersProcessed);
		alCall(alGetSourcei, soundData->source, AL_BUFFERS_PROCESSED, &buffersProcessed);

		if (buffersProcessed <= 0)	// No buffers have been used up. No work need to be done
			return;

		// Refill the used buffers with new data
		unsigned int readData = 0;
		while (buffersProcessed > 0)
		{
			ALuint buffer;
			//alSourceUnqueueBuffers(soundData->source, 1, &buffer);
			alCall(alSourceUnqueueBuffers, soundData->source, 1, &buffer);

			readData = loadStream(soundData->fileStream, buffer, soundData->looping);

			if (readData > 0)
				//alSourceQueueBuffers(soundData->source, 1, &buffer);
				alCall(alSourceQueueBuffers, soundData->source, 1, &buffer);
			else
				soundData->streamActive = false;

			buffersProcessed--;
		}
	}
}

ALuint AudioController::readFile(const std::string& path)
{

	sf::InputSoundFile file;
	if (!file.openFromFile(path))
	{
		ErrorLogger::logError("(AudioController) Unable to load file: " + path);
		return 0;
	}

	const sf::Uint64 chunkSize = 1024;
	std::vector<sf::Int16> soundData;
	sf::Uint64 count = 0, readData = 0;
	do
	{
		soundData.resize(readData + chunkSize);

		count = file.read(&soundData.data()[readData], chunkSize);
		readData += count;

	} while (count == chunkSize);

	soundData.resize(readData);

	ALenum format;
	if (file.getChannelCount() == 1)
		format = AL_FORMAT_MONO16;
	else if (file.getChannelCount() == 2)
		format = AL_FORMAT_STEREO16;
	else
	{
		ErrorLogger::logError("(AudioController) Unsuported sound format for file: " + path);
		return 0;
	}

	ALuint buffer = 0;
	unsigned int numOfBytes = (unsigned int)soundData.size() * sizeof(sf::Int16);
	//alGenBuffers(1, &buffer);
	alCall(alGenBuffers, 1, &buffer);
	//alBufferData(buffer, format, soundData.data(), numOfBytes, file.getSampleRate());
	alCall(alBufferData, buffer, format, soundData.data(), numOfBytes, file.getSampleRate());

	return buffer;
}

void AudioController::resetModifiedValues(std::shared_ptr<SoundData> data)
{
	float volume = data->instanceVolume * m_masterVolume;

	if (data->type == SoundType::Effect)
		volume *= m_effectsVolume;
	else
		volume *= m_musicVolume;

	data->volume = volume;
	data->pitch = data->instancePitch;
}

void AudioController::setSoundAttenuation(std::shared_ptr<SoundData> data)
{
	// Measure the distance between the sound source position and the listeners position
	float3 sourcePos, listenerPos;
	//alGetSource3f(data->source, AL_POSITION, &sourcePos.x, &sourcePos.y, &sourcePos.z);
	alCall(alGetSource3f, data->source, AL_POSITION, &sourcePos.x, &sourcePos.y, &sourcePos.z);
	sourcePos.z = -sourcePos.z;

	ALint relative = 0;
	//alGetSourcei(data->source, AL_SOURCE_RELATIVE, &relative);
	alCall(alGetSourcei, data->source, AL_SOURCE_RELATIVE, &relative);

	if (!relative)
		listenerPos = getListenerPosition();

	float distance = float3(listenerPos - sourcePos).Length();

	// Use the attenuation model to calculate how the volume should be adjusted based on the distance
	AttenuationModel* model = &data->soundAttenuation;
	float attenuationVolume = model->function(distance, model->rolloff, model->offset);

	if (model->clamp)
	{
		if (distance <= model->clampMaxEnd)
			attenuationVolume = model->clampMax;
		else if (distance >= model->clampMinStart)
			attenuationVolume = model->clampMin;
	}

	data->volume *= attenuationVolume;
}

void AudioController::setMuffle(std::shared_ptr<SoundData> data)
{
	float obstruction = Clamp<float>(data->obstruction, 0.0f, m_maxObstructionDistance);
	float pitch = 1.0f - Map(obstruction, 0.0f, m_maxObstructionDistance, 0.0f, 1.0f - data->minObstructionPitch);
	float volumeDecrease = 1.0f - Map(obstruction, 0.0f, m_maxObstructionDistance, 0.0f, 1.0f - data->minObstructionPitch);

	data->volume *= volumeDecrease;
	data->pitch *= pitch;
}

SoundID AudioController::genID()
{
	return ++m_idBank;
}

//std::string AudioController::convertErrorCode(ALenum errorCode)
//{
//	switch (errorCode)
//	{
//	case AL_NO_ERROR: return "AL_NO_ERROR";
//	case AL_INVALID_NAME: return"AL_INVALID_NAME";
//	case AL_INVALID_ENUM: return"AL_INVALID_ENUM";
//	case AL_INVALID_VALUE: return"AL_INVALID_VALUE";
//	case AL_INVALID_OPERATION: return"AL_INVALID_OPERATION";
//	case AL_OUT_OF_MEMORY: return"AL_OUT_OF_MEMORY";
//	default: return "Unknown error code";
//	}
//}
//
//void AudioController::printAlError()
//{
//	ALenum error = alGetError();
//
//	if (error != AL_NO_ERROR)
//	{
//		std::string errorMessage = convertErrorCode(error);
//		ErrorLogger::logError("(AudioController) An OpenAL error have accured, error code: " + std::to_string(error) + ", " + errorMessage);
//	}
//}

AudioController::AudioController()
{
	m_audioDevice = alcOpenDevice(nullptr);
	if (!m_audioDevice)
	{
		// Handle error
	}

	m_audioContext = alcCreateContext(m_audioDevice, nullptr);
	if (!m_audioContext)
	{
		// Handle error
	}

	if (!alcMakeContextCurrent(m_audioContext))
	{
		// Handle error
	}

	alDistanceModel(AL_NONE);

	LPALGENEFFECTS alGenEffects = (LPALGENEFFECTS)alGetProcAddress("alGenEffects");
	LPALGENAUXILIARYEFFECTSLOTS alGenAuxiliaryEffectSlots = (LPALGENAUXILIARYEFFECTSLOTS)alGetProcAddress("alGenAuxiliaryEffectSlots");

	alGenAuxiliaryEffectSlots(1, &m_effectSlot);
	alGenEffects(1, &m_effect);
	alGetError();

}

AudioController::~AudioController()
{
	flush();

	//LPALDELETEAUXILIARYEFFECTSLOTS alDeleteAuxiliaryEffectSlots = (LPALDELETEAUXILIARYEFFECTSLOTS)alGetProcAddress("alDeleteAuxiliaryEffectSlots");
	LPALDELETEAUXILIARYEFFECTSLOTS alDeleteAuxiliaryEffectSlots = (LPALDELETEAUXILIARYEFFECTSLOTS)alCallReturn(alGetProcAddress, "alDeleteAuxiliaryEffectSlots");
	//LPALAUXILIARYEFFECTSLOTI alAuxiliaryEffectSloti = (LPALAUXILIARYEFFECTSLOTI)alGetProcAddress("alAuxiliaryEffectSloti");
	LPALAUXILIARYEFFECTSLOTI alAuxiliaryEffectSloti = (LPALAUXILIARYEFFECTSLOTI)alCallReturn(alGetProcAddress, "alAuxiliaryEffectSloti");
	//LPALDELETEEFFECTS alDeleteEffects = (LPALDELETEEFFECTS)alGetProcAddress("alDeleteEffects");
	LPALDELETEEFFECTS alDeleteEffects = (LPALDELETEEFFECTS)alCallReturn(alGetProcAddress, "alDeleteEffects");

	//alAuxiliaryEffectSloti(m_effectSlot, AL_EFFECTSLOT_EFFECT, NULL);
	alCall(alAuxiliaryEffectSloti, m_effectSlot, AL_EFFECTSLOT_EFFECT, NULL);
	//alDeleteEffects(1, &m_effect);
	alCall(alDeleteEffects, 1, &m_effect);
	//alDeleteAuxiliaryEffectSlots(1, &m_effectSlot);
	alCall(alDeleteAuxiliaryEffectSlots, 1, &m_effectSlot);

	for (unsigned int i = 0; i < m_library.size(); i++)
		//alDeleteBuffers(1, &m_library[i].buffer);
		alCall(alDeleteBuffers, 1, &m_library[i].buffer);

	//alcMakeContextCurrent(nullptr);
	alcCall(m_audioDevice, alcMakeContextCurrent, nullptr);
	//alcDestroyContext(m_audioContext);
	alcCall(m_audioDevice, alcDestroyContext, m_audioContext);
	alcCloseDevice(m_audioDevice);
}

AudioController* AudioController::getInstance()
{
	return &m_this;
}

void AudioController::setMasterVolume(float value)
{
	m_mtx.lock();
	m_masterVolume = value;
	m_mtx.unlock();
}

float AudioController::getMasterVolume() const
{
	return m_masterVolume;
}

void AudioController::setMusicVolume(float value)
{
	m_mtx.lock();
	m_musicVolume = value;
	m_mtx.unlock();
}

float AudioController::getMusicVolume() const
{
	return m_musicVolume;
}

void AudioController::setEffectsVolume(float value)
{
	m_mtx.lock();
	m_effectsVolume = value;
	m_mtx.unlock();
}

float AudioController::getEffectsVolume() const
{
	return m_effectsVolume;
}

float3 AudioController::getListenerPosition() const
{
	float3 position;

	//alGetListener3f(AL_POSITION, &position.x, &position.y, &position.z);
	alCall(alGetListener3f, AL_POSITION, &position.x, &position.y, &position.z);
	position.z = -position.z;

	return position;
}

float3 AudioController::getListenerForward() const
{
	float orentation[6];
	float3 forward;

	//alGetListenerfv(AL_ORIENTATION, orentation);
	alCall(alGetListenerfv, AL_ORIENTATION, orentation);
	forward.x = orentation[0];
	forward.y = orentation[1];
	forward.z = -orentation[2];

	return forward;
}

float3 AudioController::getListenerUp() const
{
	float orentation[6];
	float3 up;

	//alGetListenerfv(AL_ORIENTATION, orentation);
	alCall(alGetListenerfv, AL_ORIENTATION, orentation);
	up.x = orentation[3];
	up.y = orentation[4];
	up.z = -orentation[5];

	return up;
}

void AudioController::update(double dt)
{
	m_mtx.lock();

	Profiler::start("Update listener");
	Camera& camera = Graphics::getInstance()->getActiveCamera();
	float3 position = camera.getPosition();
	float3 at = camera.getForward(), up = camera.getUp();

	// Update the listener
	
	//alListener3f(AL_POSITION, position.x, position.y, -position.z);
	alCall(alListener3f, AL_POSITION, position.x, position.y, -position.z);

	float data[6] = { at.x, at.y, -at.z, up.x, up.y, -up.z };


	//alListenerfv(AL_ORIENTATION, data);
	alCall(alListenerfv, AL_ORIENTATION, data);

	Profiler::stop();

	Profiler::start("Clear playlist");
	// Delete sounds that have stopped playing and are not connected to a Sound object
	ALenum state;
	for (unsigned int i = 0; i < m_playlist.size(); i++)
	{
		//alGetSourcei(m_playlist[i]->source, AL_SOURCE_STATE, &state);
		alCall(alGetSourcei, m_playlist[i]->source, AL_SOURCE_STATE, &state);

		if (!m_playlist[i]->connectedToSound && state != AL_PLAYING && !m_playlist[i]->startPlaying)
		{
			deleteSoundData(i);
			i--;
		}
	}
	Profiler::stop();

	Profiler::start("Calculate Environmental Sound");
	// Updates variables in the sounds based on the terrain 
	if (m_effectMixer != nullptr)
		m_effectMixer->update(dt, m_playlist);
	Profiler::stop();

	Profiler::start("Update Sounds");
	for (unsigned int i = 0; i < m_playlist.size(); i++)
	{
		
		//alGetSourcei(m_playlist[i]->source, AL_SOURCE_STATE, &state);
		alCall(alGetSourcei, m_playlist[i]->source, AL_SOURCE_STATE, &state);


		// Only update sounds that are actually playing
		if (state == AL_PLAYING || m_playlist[i]->startPlaying)
		{
			// Reset the effects applied on the sound data from the previous frame
			resetModifiedValues(m_playlist[i]);

			if (m_playlist[i]->effectsEnabled)
			{
				// Sets volume based on distance from the sound to the listener
				setSoundAttenuation(m_playlist[i]);

				// Muffles the sound based on how much wall is between the sound
				// and the listener
				if (m_playlist[i]->obstruction > 0.0f)
					setMuffle(m_playlist[i]);
			}
		}
	}

	// Handle sound events
	for (unsigned int i = 0; i < m_eventQueue.size(); i++)
	{
		if (m_eventQueue[i]->update(dt))
		{
			m_eventQueue.erase(m_eventQueue.begin() + i);
			i--;
		}
	}

	// Update volume and pitch based on the result from attenuation, muffle 
	// and sound events.
	for (unsigned int i = 0; i < m_playlist.size(); i++)
	{
		float gain = Map(m_playlist[i]->volume, 0.0f, 1.0f, m_minGain, m_maxGain);
		//alSourcef(m_playlist[i]->source, AL_GAIN, gain);
		alCall(alSourcef, m_playlist[i]->source, AL_GAIN, gain);
		//alSourcef(m_playlist[i]->source, AL_PITCH, m_playlist[i]->pitch);
		alCall(alSourcef, m_playlist[i]->source, AL_PITCH, m_playlist[i]->pitch);
	}

	Profiler::stop();

	Profiler::start("Update music streams");
	// Update the music streams
	for (unsigned int i = 0; i < m_playlist.size(); i++)
	{
		if (m_playlist[i]->streamingData && m_playlist[i]->streamActive)
		{
			updateStream(m_playlist[i]);
		}
	}
	Profiler::stop();

	Profiler::start("Start playing sounds");
	for (unsigned int i = 0; i < m_playlist.size(); i++)
	{
		if (m_playlist[i]->startPlaying)
		{
			if (m_playlist[i]->streamingData)
			{
				m_playlist[i]->streamActive = true;
			}
			else if (m_playlist[i]->looping)
			{
				//alSourcei(m_playlist[i]->source, AL_LOOPING, true);
				alCall(alSourcei, m_playlist[i]->source, AL_LOOPING, true);
			}

			//alSourcePlay(m_playlist[i]->source);
			alCall(alSourcePlay, m_playlist[i]->source);
			m_playlist[i]->startPlaying = false;
		}
	}
	Profiler::stop();

	m_mtx.unlock();
}

void AudioController::flush()
{
	m_mtx.lock();

	for (int i = 0; i < m_playlist.size(); i++)
	{
		deleteSoundData(i);
		i--;
	}
	m_playlist.clear();

	m_mtx.unlock();
}

void AudioController::flushSounds()
{
	m_mtx.lock();

	for (int i = 0; i < m_playlist.size(); i++)
	{
		if (m_playlist[i]->type == SoundType::Effect)
		{
			deleteSoundData(i);
			i--;
		}
	}

	m_mtx.unlock();
}

std::weak_ptr<SoundData> AudioController::createSoundData(std::string sound, SoundType type, bool streamAudio)
{
	m_mtx.lock();

	std::shared_ptr<SoundData> soundData = std::make_shared<SoundData>();

	int effectIndex = findEffect(sound);
	if (streamAudio)
	{
		soundData->streamingData = true;

		if (effectIndex != -1)
			ErrorLogger::logWarning("(AudioController) Data from file " + sound + m_fileEnding + " is being streamed even though it exists in memory");

		if (!soundData->fileStream.openFromFile(m_pre_path + sound + m_fileEnding))
		{
			ErrorLogger::logError("(AudioController) failed opeing stream to sound: " + m_pre_path + sound + m_fileEnding);
			m_mtx.unlock();
			return soundData;
		}

		ALuint streamingBuffers[numOfBuffers];
		//alGenBuffers(numOfBuffers, &streamingBuffers[0]);
		alCall(alGenBuffers, numOfBuffers, &streamingBuffers[0]);
		for (unsigned int i = 0; i < numOfBuffers; i++)
		{
			loadStream(soundData->fileStream, streamingBuffers[i], true);
			soundData->buffers.push_back(streamingBuffers[i]);
		}

		//alGenSources(1, &soundData->source);
		alCall(alGenSources, 1, &soundData->source);
		//alSourceQueueBuffers(soundData->source, numOfBuffers, &streamingBuffers[0]);
		alCall(alSourceQueueBuffers, soundData->source, numOfBuffers, &streamingBuffers[0]);
	}
	else
	{
		if (effectIndex == -1)
		{
			// not found in library
			if (load(sound) == false)
			{
				m_mtx.unlock();
				return soundData; // failed
			}

			effectIndex = (int)m_library.size() - 1;
		}

		//alGenSources(1, &soundData->source);
		alCall(alGenSources, 1, &soundData->source);
		soundData->buffers.push_back(m_library[effectIndex].buffer);
		//alSourcei(soundData->source, AL_BUFFER, m_library[effectIndex].buffer);
		alCall(alSourcei, soundData->source, AL_BUFFER, m_library[effectIndex].buffer);
	}

	soundData->id = genID();
	soundData->type = type;

	//alSourcei(soundData->source, AL_SOURCE_RELATIVE, true);
	alCall(alSourcei, soundData->source, AL_SOURCE_RELATIVE, true);
	//alSourcef(soundData->source, AL_MAX_GAIN, m_maxGain);
	alCall(alSourcef, soundData->source, AL_MAX_GAIN, m_maxGain);
	//alSourcef(soundData->source, AL_MIN_GAIN, m_minGain);
	alCall(alSourcef, soundData->source, AL_MIN_GAIN, m_minGain);
	float volume = m_masterVolume;
	if (soundData->type == SoundType::Effect)
		volume *= m_effectsVolume;
	else
		volume *= m_musicVolume;

	float gain = Map(volume, 0.0f, 1.0f, m_minGain, m_maxGain);
	//alSourcef(soundData->source, AL_GAIN, gain);
	alCall(alSourcef, soundData->source, AL_GAIN, gain);
	m_playlist.push_back(soundData);

	m_mtx.unlock();
	return soundData;
}

void AudioController::pushSoundEvent(std::shared_ptr<SoundEvent> soundEvent)
{
	m_mtx.lock();
	m_eventQueue.push_back(soundEvent);
	m_mtx.unlock();
}

void AudioController::setEffectMixer(EffectMixer* effectMixer)
{
	m_mtx.lock();
	m_effectMixer = effectMixer;
	if (m_effectMixer != nullptr)
		m_effectMixer->init(m_audioDevice, m_effectSlot, m_effect);
	m_mtx.unlock();
}

void AudioController::quickPlay(std::string sound, float volume, float pitch)
{
	m_mtx.lock();

	std::shared_ptr<SoundData> soundData = std::make_shared<SoundData>();

	int effectIndex = findEffect(sound);
	if (effectIndex == -1)
	{
		// not found in library
		if (load(sound) == false)
		{
			m_mtx.unlock();
			return; // failed
		}

		effectIndex = (int)m_library.size() - 1;
	}

	//alGenSources(1, &soundData->source);
	alCall(alGenSources, 1, &soundData->source);
	soundData->buffers.push_back(m_library[effectIndex].buffer);
	//alSourcei(soundData->source, AL_BUFFER, m_library[effectIndex].buffer);
	alCall(alSourcei, soundData->source, AL_BUFFER, m_library[effectIndex].buffer);

	soundData->id = genID();
	soundData->startPlaying = true;
	soundData->instanceVolume = volume;
	soundData->instancePitch = pitch;
	soundData->effectsEnabled = false;

	//alSourcei(soundData->source, AL_SOURCE_RELATIVE, true);
	alCall(alSourcei, soundData->source, AL_SOURCE_RELATIVE, true);
	//alSourcef(soundData->source, AL_MAX_GAIN, m_maxGain);
	alCall(alSourcef, soundData->source, AL_MAX_GAIN, m_maxGain);
	//alSourcef(soundData->source, AL_MIN_GAIN, m_minGain);
	alCall(alSourcef, soundData->source, AL_MIN_GAIN, m_minGain);
	m_playlist.push_back(soundData);

	m_mtx.unlock();
}

void AudioController::quickPlay3D(std::string sound, float3 position, float volume, float pitch)
{
	m_mtx.lock();

	std::shared_ptr<SoundData> soundData = std::make_shared<SoundData>();

	int effectIndex = findEffect(sound);
	if (effectIndex == -1)
	{
		// not found in library
		if (load(sound) == false)
		{
			m_mtx.unlock();
			return; // failed
		}

		effectIndex = (int)m_library.size() - 1;
	}

	//alGenSources(1, &soundData->source);
	alCall(alGenSources, 1, &soundData->source);
	soundData->buffers.push_back(m_library[effectIndex].buffer);
	//alSourcei(soundData->source, AL_BUFFER, m_library[effectIndex].buffer);
	alCall(alSourcei, soundData->source, AL_BUFFER, m_library[effectIndex].buffer);


	soundData->id = genID();
	soundData->startPlaying = true;
	soundData->instanceVolume = volume;
	soundData->instancePitch = pitch;

	//alSourcei(soundData->source, AL_SOURCE_RELATIVE, false);
	alCall(alSourcei, soundData->source, AL_SOURCE_RELATIVE, false);
	//alSource3f(soundData->source, AL_POSITION, position.x, position.y, -position.z);
	alCall(alSource3f, soundData->source, AL_POSITION, position.x, position.y, -position.z);
	//alSourcef(soundData->source, AL_MAX_GAIN, m_maxGain);
	alCall(alSourcef, soundData->source, AL_MAX_GAIN, m_maxGain);
	//alSourcef(soundData->source, AL_MIN_GAIN, m_minGain);
	alCall(alSourcef, soundData->source, AL_MIN_GAIN, m_minGain);
	m_playlist.push_back(soundData);

	m_mtx.unlock();
}

