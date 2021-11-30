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
		if (m_playlist[i].id == id)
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

unsigned int AudioController::loadStream(std::shared_ptr<sf::InputSoundFile> file, ALuint buffer, bool loop)
{
	std::vector<sf::Int16> soundData;
	soundData.resize(bufferSize);
	sf::Uint64 count = 0, readData = 0;

	do
	{
		readData = file->read(&soundData.data()[count], bufferSize - count);
		count += readData;

		if (loop && count < bufferSize)
			file->seek(0);

	} while (loop && count < bufferSize);


	ALenum format;
	if (file->getChannelCount() == 1)
		format = AL_FORMAT_MONO16;
	else if (file->getChannelCount() == 2)
		format = AL_FORMAT_STEREO16;
	else
	{
		ErrorLogger::logError("Unsuported sound format for file");
		return 0;
	}

	unsigned int numOfBytes = (unsigned int)soundData.size() * sizeof(sf::Int16);
	alBufferData(buffer, format, soundData.data(), numOfBytes, file->getSampleRate());

	return (unsigned int)count;
}

void AudioController::updateStream(SoundData& instance)
{
	ALenum state;
	alGetSourcei(instance.source, AL_SOURCE_STATE, &state);

	if (instance.streamActive && state == AL_STOPPED)
	{
		alSourcei(instance.source, AL_BUFFER, 0);

		unsigned int readData = 0;
		for (unsigned int i = 0; i < numOfBuffers; i++) {
			readData = loadStream(instance.fileStream, instance.buffers[i], instance.looping);

			if (readData > 0)
				alSourceQueueBuffers(instance.source, 1, &instance.buffers[i]);
			else
			{
				break;
			}
		}

		alSourceRewind(instance.source);
		alSourcePlay(instance.source);
	}
	else
	{
		ALint buffersProcessed = 0;
		alGetSourcei(instance.source, AL_BUFFERS_PROCESSED, &buffersProcessed);

		if (buffersProcessed <= 0)
			return;

		unsigned int readData = 0;
		while (buffersProcessed > 0)
		{
			ALuint buffer;
			alSourceUnqueueBuffers(instance.source, 1, &buffer);

			readData = loadStream(instance.fileStream, buffer, instance.looping);

			if (readData > 0)
				alSourceQueueBuffers(instance.source, 1, &buffer);
			else
				instance.streamActive = false;

			buffersProcessed--;
		}
	}
}

ALuint AudioController::readFile(const std::string& path)
{
	
	sf::InputSoundFile file;
	if (!file.openFromFile(path))
	{
		ErrorLogger::logError("Unable to load file: " + path);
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
		ErrorLogger::logError("Unsuported sound format for file: " + path);
		return 0;
	}

	ALuint buffer = 0;
	unsigned int numOfBytes = (unsigned int)soundData.size() * sizeof(sf::Int16);
	alGenBuffers(1, &buffer);
	alBufferData(buffer, format, soundData.data(), numOfBytes, file.getSampleRate());

	return buffer;
}

float AudioController::getVolume(SoundType type) const
{
	if (type == SoundType::Effect)
		return m_masterVolume * m_effectsVolume;
	else if (type == SoundType::Music)
		return m_masterVolume * m_musicVolume;
	else
		return m_masterVolume;
}

void AudioController::updatePlaylistVolumes()
{
	float gain = 0.0f;
	for (size_t i = 0; i < m_playlist.size(); i++)
	{
		gain = Map(getVolume(m_playlist[i].type), 0.0f, 1.0f, m_minGain, m_maxGain);
		alSourcef(m_playlist[i].source, AL_GAIN, gain);
	}
}

void AudioController::updateInstanceVolume(SoundData* instance)
{
	if (instance)
	{
		float gain = Map(getVolume(instance->type) * instance->volume, 0.0f, 1.0f, m_minGain, m_maxGain);
		alSourcef(instance->source, AL_GAIN, gain);
	}
}

void AudioController::updateAttenuation(SoundData& instance)
{
	ALint relative;
	alGetSourcei(instance.source, AL_SOURCE_RELATIVE, &relative);

	float3 sourcePos, listenerPos;

	alGetSource3f(instance.source, AL_POSITION, &sourcePos.x, &sourcePos.y, &sourcePos.z);
	sourcePos.z = -sourcePos.z;

	if (!relative)
	{
		alGetListener3f(AL_POSITION, &listenerPos.x, &listenerPos.y, &listenerPos.z);
		listenerPos.z = -listenerPos.z;
	}

	float distance = float3(listenerPos - sourcePos).Length();
	AttenuationModel* soundAttenuation = &instance.soundAttenuation;
	float attenuationVolume = soundAttenuation->function(distance, soundAttenuation->rolloff, soundAttenuation->offset);

	if (soundAttenuation->clamp)
	{
		if (distance <= soundAttenuation->clampMaxEnd)
			attenuationVolume = soundAttenuation->clampMax;
		else if (distance >= soundAttenuation->clampMinStart)
			attenuationVolume = soundAttenuation->clampMin;
	}

	float volume = instance.volume * getVolume(instance.type) * m_masterVolume * attenuationVolume;
	alSourcef(instance.source, AL_GAIN, volume);
}

SoundID AudioController::genID()
{
	return ++m_idBank;
}

std::string AudioController::convertErrorCode(ALenum errorCode)
{
	std::string errorString;

	switch (errorCode) 
	{
		case AL_NO_ERROR: errorString = "AL_NO_ERROR";
		case AL_INVALID_NAME: errorString = "AL_INVALID_NAME";
		case AL_INVALID_ENUM: errorString = "AL_INVALID_ENUM";
		case AL_INVALID_VALUE: errorString = "AL_INVALID_VALUE";
		case AL_INVALID_OPERATION: errorString = "AL_INVALID_OPERATION";
		case AL_OUT_OF_MEMORY: errorString = "AL_OUT_OF_MEMORY";
		default: errorString = "Unknown error code";
	}

	return errorString;
}

void AudioController::printAlError()
{
	ALenum error = alGetError();

	if (error != AL_NO_ERROR)
	{
		std::string errorMessage = convertErrorCode(error);
		ErrorLogger::logError("An OpenAL error have accured, error code: " + std::to_string(error) + ", " + errorMessage);
	}
}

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
}

AudioController::~AudioController()
{
	flush();

	for (unsigned int i = 0; i < m_library.size(); i++)
		alDeleteBuffers(1, &m_library[i].buffer);

	alcMakeContextCurrent(nullptr);
	alcDestroyContext(m_audioContext);
	alcCloseDevice(m_audioDevice);
}

AudioController* AudioController::getInstance()
{
	return &m_this;
}

void AudioController::imgui_properties()
{
	m_mtx.lock();
	ImGui::Combo("Distance Model", &m_selectedModel, m_modelNames, IM_ARRAYSIZE(m_modelNames));
	ImGui::SliderFloat("Rolloff", &m_rolloff, 0.0f, 1.0f);
	ImGui::SliderFloat("Offset", &m_offset, 0.0f, 10.0f);
	ImGui::Checkbox("Use clamp", &m_clamp);
	ImGui::InputFloat("Max clamp end", &m_clampMaxEnd, 0.1f, 1.0f, 2);
	ImGui::SliderFloat("Max clamp", &m_clampMax, 0.0f, 1.0f);
	ImGui::InputFloat("Min clamp start", &m_clampMinStart, 0.1f, 1.0f, 2);
	ImGui::SliderFloat("Min clamp", &m_clampMin, 0.0f, 1.0f);

	const unsigned int nrOfValues = 100;
	float step = m_plotZoom / (float)nrOfValues;
	float xval[nrOfValues], yval[nrOfValues];
	for (int i = 0; i < nrOfValues; i++)
	{
		xval[i] = i * step;
		yval[i] = m_modelFunctions[m_selectedModel](xval[i], m_rolloff, m_offset);

		if (m_clamp)
		{
			if (xval[i] <= m_clampMaxEnd)
				yval[i] = m_clampMax;
			else if (xval[i] >= m_clampMinStart)
				yval[i] = m_clampMin;
		}
	}

	ImPlot::SetNextPlotLimitsX(-0.1f, m_plotZoom, ImGuiCond_Always);
	ImPlot::SetNextPlotLimitsY(-0.1f, 1.3f, ImGuiCond_Always);
	
	if (ImPlot::BeginPlot("Final Model", "Distance", "Volume"))
	{
		ImPlot::PlotLine("line", xval, yval, nrOfValues);
		ImPlot::EndPlot();
	}

	ImGui::SliderFloat("Zoom", &m_plotZoom, 1.0f, 50.0f);
	m_mtx.unlock();
}

void AudioController::setMasterVolume(float value)
{
	m_mtx.lock();
	m_masterVolume = value;
	updatePlaylistVolumes();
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
	updatePlaylistVolumes();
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
	updatePlaylistVolumes();
	m_mtx.unlock();
}

float AudioController::getEffectsVolume() const
{
	return m_effectsVolume;
}

float AudioController::getMaxGain() const
{
	return m_maxGain;
}

float AudioController::getMinGain() const
{
	return m_minGain;
}

float3 AudioController::getListenerPosition() const
{
	float3 position;

	alGetListener3f(AL_POSITION, &position.x, &position.y, &position.z);
	position.z = -position.z;

	return position;
}

float3 AudioController::getListenerForward() const
{
	float orentation[6];
	float3 forward;

	alGetListenerfv(AL_ORIENTATION, orentation);
	forward.x = orentation[0];
	forward.y = orentation[1];
	forward.z = -orentation[2];

	return forward;
}

float3 AudioController::getListenerUp() const
{
	float orentation[6];
	float3 up;

	alGetListenerfv(AL_ORIENTATION, orentation);
	up.x = orentation[3];
	up.y = orentation[4];
	up.z = -orentation[5];

	return up;
}

void AudioController::update(double dt)
{
	m_mtx.lock();
	// Check if any errors have occurred
	printAlError();
	Profiler::start("Update listener");

	Camera& camera = Graphics::getInstance()->getActiveCamera();
	float3 position = camera.getPosition();
	float3 at = camera.getForward(), up = camera.getUp();

	/* 
	*  OpenAL uses a right handed coordinate system, so the z axis is multiplied with -1 
	*  to convert to a left handed coordinate system.
	*/
	// Update the listener
	alListener3f(AL_POSITION, position.x, position.y, -position.z);
	float data[6] = { at.x, at.y, -at.z, up.x, up.y, -up.z };
	alListenerfv(AL_ORIENTATION, data);
	Profiler::stop();

	// Delete sounds that have stopped playing and are not persistent
	ALenum state;
	Profiler::start("Clear playlist");
	for (unsigned int i = 0; i < m_playlist.size(); i++)
	{
		alGetSourcei(m_playlist[i].source, AL_SOURCE_STATE, &state);
		if (!m_playlist[i].persistent && state != AL_PLAYING)
		{
			alDeleteSources(1, &m_playlist[i].source);
			m_playlist.erase(m_playlist.begin() + i);
			--i;
		}
	}
	Profiler::stop();

	Profiler::start("Update attenuation");
	for (unsigned int i = 0; i < m_playlist.size(); i++)
	{
		alGetSourcei(m_playlist[i].source, AL_SOURCE_STATE, &state);
		if (state == AL_PLAYING)
		{
			updateAttenuation(m_playlist[i]);
		}
	}
	Profiler::stop();

	// Reset pitch
	for (unsigned int i = 0; i < m_playlist.size(); i++)
	{
		alSourcef(m_playlist[i].source, AL_PITCH, m_playlist[i].pitch);
	}

	Profiler::start("Set obstruction muffle");
	for (unsigned int i = 0; i < m_playlist.size(); i++)
	{
		alGetSourcei(m_playlist[i].source, AL_SOURCE_STATE, &state);
		if (state == AL_PLAYING && m_playlist[i].obstruction > 0.0f)
		{
			float obstruction = Clamp<float>(m_playlist[i].obstruction, 0.0f, m_maxObstructionDistance);
			float pitch = 1.0f - Map(obstruction, 0.0f, m_maxObstructionDistance, 0.0f, 1.0f - m_pitchMuffleMin);
			float volumeDecrease = 1.0f - Map(obstruction, 0.0f, 5.0f, 0.0f, 1.0f - m_volumeMuffleMin);
			float gain = 1.0f;

			alGetSourcef(m_playlist[i].source, AL_GAIN, &gain);
			gain *= volumeDecrease;

			alSourcef(m_playlist[i].source, AL_PITCH, pitch);
			alSourcef(m_playlist[i].source, AL_GAIN, gain);
		}
	}
	Profiler::stop();

	// Update the music streams
	Profiler::start("Update music streams");
	for (unsigned int i = 0; i < m_playlist.size(); i++)
	{
		if (m_playlist[i].type == SoundType::Music && m_playlist[i].streamActive)
		{
			updateStream(m_playlist[i]);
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
		alSourceStop(m_playlist[i].source);
		alSourcei(m_playlist[i].source, AL_BUFFER, 0);
		alDeleteSources(1, &m_playlist[i].source);

		if (m_playlist[i].type == SoundType::Music)
			alDeleteBuffers((ALsizei)m_playlist[i].buffers.size(), &m_playlist[i].buffers.data()[0]);
	}

	m_playlist.clear();
	m_mtx.unlock();
}

SoundID AudioController::createSound(std::string sound, bool persist, SoundType type)
{
	m_mtx.lock();
	ALuint streamingBuffers[numOfBuffers];
	std::shared_ptr<sf::InputSoundFile> fileStream = std::make_shared<sf::InputSoundFile>();
	int effectIndex = findEffect(sound);
	if (type == SoundType::Effect)
	{
		if (effectIndex == -1)
		{
			// not found in library
			if (load(sound) == false)
			{
				m_mtx.unlock();
				return NULL; // failed
			}

			effectIndex = (int)m_library.size() - 1;
		}
	}
	else 
	{
		if (effectIndex != -1)
			ErrorLogger::logWarning("Data from file " + sound + m_fileEnding + " is being streamed even though it exists in memory");

		if (!fileStream->openFromFile(m_pre_path + sound + m_fileEnding))
		{
			ErrorLogger::logError("(AudioController) failed opeing stream to sound: " + m_pre_path + sound + m_fileEnding);
			m_mtx.unlock();
			return NULL;
		}

		alGenBuffers(numOfBuffers, &streamingBuffers[0]);
		for (unsigned int i = 0; i < numOfBuffers; i++)
			loadStream(fileStream, streamingBuffers[i], true);
	}


	// create instance
	m_playlist.push_back(SoundData());
	AttenuationModel model;
	model.function = m_modelFunctions[m_selectedModel];
	model.rolloff = m_rolloff;
	model.offset = m_offset;
	model.clamp = m_clamp;
	model.clampMax = m_clampMax;
	model.clampMaxEnd = m_clampMaxEnd;
	model.clampMin = m_clampMin;
	model.clampMinStart = m_clampMinStart;
	m_playlist.back().soundAttenuation = model;

	alGenSources(1, &m_playlist.back().source);

	if (type == SoundType::Effect)
	{
		m_playlist.back().buffers.push_back(m_library[effectIndex].buffer);
		alSourcei(m_playlist.back().source, AL_BUFFER, m_library[effectIndex].buffer);
	}
	else
	{
		m_playlist.back().fileStream = fileStream;

		for (unsigned int i = 0; i < numOfBuffers; i++)
			m_playlist.back().buffers.push_back(streamingBuffers[i]);

		alSourceQueueBuffers(m_playlist.back().source, numOfBuffers, &streamingBuffers[0]);
	}

	SoundID id = genID();
	m_playlist.back().id = id;
	m_playlist.back().type = type;
	m_playlist.back().persistent = persist;

	alSourcei(m_playlist.back().source, AL_SOURCE_RELATIVE, true);
	alSourcef(m_playlist.back().source, AL_MAX_GAIN, m_maxGain);
	alSourcef(m_playlist.back().source, AL_MIN_GAIN, m_minGain);
	float gain = Map(getVolume(type), 0.0f, 1.0f, m_minGain, m_maxGain);
	alSourcef(m_playlist.back().source, AL_GAIN, gain);

	m_mtx.unlock();
	return id;
}

void AudioController::deleteSound(SoundID id)
{
	m_mtx.lock();
	int index = findID(id);
	if (index != -1)
	{
		alSourceStop(m_playlist[index].source);
		alSourcei(m_playlist[index].source, AL_BUFFER, 0);
		alDeleteSources(1, &m_playlist[index].source);

		if (m_playlist[index].type == SoundType::Music)
			alDeleteBuffers((ALsizei)m_playlist[index].buffers.size(), &m_playlist[index].buffers.data()[0]);

		m_playlist.erase(m_playlist.begin() + index);
	}
	m_mtx.unlock();
}

void AudioController::play(SoundID id, bool repeat)
{
	m_mtx.lock();
	int index = findID(id);
	if (index != -1)
	{
		ALenum state;
		alGetSourcei(m_playlist[index].source, AL_SOURCE_STATE, &state);

		if (state != AL_PLAYING)
		{
			updateAttenuation(m_playlist[index]);

			if (m_playlist[index].type == SoundType::Effect)
				alSourcei(m_playlist[index].source, AL_LOOPING, repeat);
			m_playlist[index].looping = repeat;

			if (m_playlist[index].type == SoundType::Music)
			{
				m_playlist[index].streamActive = true;
				updateStream(m_playlist[index]);
			}

			alSourcePlay(m_playlist[index].source);
		}
	}
	m_mtx.unlock();
}

void AudioController::pause(SoundID id)
{
	m_mtx.lock();
	int index = findID(id);
	if (index != -1)
	{
		m_playlist[index].streamActive = false;
		alSourcePause(m_playlist[index].source);
	}
	m_mtx.unlock();
}

void AudioController::timeOffset(SoundID id, float time)
{
	m_mtx.lock();
	int index = findID(id);
	if (index != -1)
	{
		if (m_playlist[index].type == SoundType::Effect)
			alSourcef(m_playlist[index].source, AL_SEC_OFFSET, time);
		else
		{
			ALenum state;
			alGetSourcei(m_playlist[index].source, AL_SOURCE_STATE, &state);

			// Stop the music and clear the buffers
			alSourceStop(m_playlist[index].source);
			alSourcei(m_playlist[index].source, AL_BUFFER, 0);

			// Forward the file reader to the right offset
			sf::Time sfTime = sf::seconds(time);
			m_playlist[index].fileStream->seek(sfTime);

			// Load in the data from the new offset and queue the buffers
			unsigned int readData = 0;
			for (unsigned int i = 0; i < numOfBuffers; i++) {
				readData = loadStream(m_playlist[index].fileStream, m_playlist[index].buffers[i], m_playlist[index].looping);

				if (readData > 0)
					alSourceQueueBuffers(m_playlist[index].source, 1, &m_playlist[index].buffers[i]);
				else
				{
					break;
				}
			}

			// Rewind back the read cursor to the first buffer
			alSourceRewind(m_playlist[index].source);

			if (state == AL_PLAYING)
				alSourcePlay(m_playlist[index].source);
		}
	}
	m_mtx.unlock();
}

float AudioController::getTimeOffset(SoundID id) const
{
	float time = 0.0f;

	int index = findID(id);
	if (index != -1)
	{
		if (m_playlist[index].type == SoundType::Effect)
		{
			alGetSourcef(m_playlist[index].source, AL_SEC_OFFSET, &time);
		}
		else
		{
			sf::Time sfTime = m_playlist[index].fileStream->getTimeOffset();
			time = sfTime.asSeconds();
		}
	}

	return time;
}

void AudioController::setVolume(SoundID id, float value)
{
	m_mtx.lock();
	int index = findID(id);
	if (index != -1)
	{
		m_playlist[index].volume = value;
		float gain = Map(value, 0.0f, 1.0f, m_minGain, m_maxGain);
		alSourcef(m_playlist[index].source, AL_GAIN, gain);
	}
	m_mtx.unlock();
}

void AudioController::setPitch(SoundID id, float value)
{
	m_mtx.lock();
	int index = findID(id);
	if (index != -1)
	{
		m_playlist[index].pitch = value;
		alSourcef(m_playlist[index].source, AL_PITCH, value);
	}
	m_mtx.unlock();
}

void AudioController::setPosition(SoundID id, float3 position, bool relative)
{
	m_mtx.lock();
	int index = findID(id);
	if (index != -1)
	{
		alSourcei(m_playlist[index].source, AL_SOURCE_RELATIVE, relative);
		alSource3f(m_playlist[index].source, AL_POSITION, position.x, position.y, -position.z);
	}
	m_mtx.unlock();
}

void AudioController::setAttenuation(SoundID id, AttenuationFunction attenuationModel, float rolloff, float offset, bool clamp, float maxClamp, float minClamp, float maxClampEnd, float minClampStart)
{
	m_mtx.lock();
	int index = findID(id);
	if (index != -1)
	{
		AttenuationModel model;
		model.function = attenuationModel;
		model.rolloff = rolloff;
		model.offset = offset;
		model.clamp = clamp;
		model.clampMax = maxClamp;
		model.clampMin = minClamp;
		model.clampMaxEnd = maxClampEnd;
		model.clampMinStart = minClampStart;

		m_playlist[index].soundAttenuation = model;
	}
	m_mtx.unlock();
}

void AudioController::setObstruction(SoundID id, float obstruction)
{
	int index = findID(id);
	if (index != -1)
	{
		m_playlist[index].obstruction = obstruction;
	}
}

bool AudioController::isListed(SoundID id) const
{ 
	return (findID(id) != -1); 
}

bool AudioController::isPlaying(SoundID id) const
{
	bool playing = false;

	int index = findID(id);
	if (index != -1)
	{
		ALenum state;
		alGetSourcei(m_playlist[index].source, AL_SOURCE_STATE, &state);

		if (state == AL_PLAYING)
			playing = true;
	}

	return playing;
}
