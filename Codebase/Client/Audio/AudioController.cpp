#include "pch.h"
#include "AudioController.h"
#include "ErrorLogger.h"
#include "Graphics.h"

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

void AudioController::updateInstanceVolume(SoundInstance* instance)
{
	if (instance)
	{
		float gain = Map(getVolume(instance->type) * instance->volume, 0.0f, 1.0f, m_minGain, m_maxGain);
		alSourcef(instance->source, AL_GAIN, gain);
	}
}

void AudioController::updateAttenuation(SoundInstance& instance)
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
	float attenuationVolume = instance.attenuationModel(distance, instance.rolloff, instance.offset);

	if (instance.clamp)
	{
		if (distance <= instance.clampMaxEnd)
			attenuationVolume = instance.clampMax;
		else if (distance >= instance.clampMinStart)
			attenuationVolume = instance.clampMin;
	}

	float volume = instance.volume * getVolume(instance.type) * m_masterVolume * attenuationVolume;
	alSourcef(instance.source, AL_GAIN, volume);
}

SoundID AudioController::genID()
{
	return ++m_idBank;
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

void AudioController::update(double dt)
{
	m_mtx.lock();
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


	// Delete sounds that have stopped playing and are not persistent
	ALenum state;
	for (unsigned int i = 0; i < m_playlist.size(); i++)
	{
		alGetSourcei(m_playlist[i].source, AL_SOURCE_STATE, &state);
		if (state == AL_PLAYING)
		{
			updateAttenuation(m_playlist[i]);
		}
		else if (!m_playlist[i].persistent && state != AL_PLAYING)
		{
			alDeleteSources(1, &m_playlist[i].source);
			m_playlist.erase(m_playlist.begin() + i);
			--i;
		}
	}


	// Handle events
	for (size_t i = 0; i < m_events.size(); i++)
	{
		if (m_events[i]->update(dt))
		{
			m_events.erase(m_events.begin() + i);
			i--;
		}
	}
	m_mtx.unlock();
}

void AudioController::flush()
{
	m_mtx.lock();
	for (int i = 0; i < m_playlist.size(); i++)
		alDeleteSources(1, &m_playlist[i].source);

	m_playlist.clear();
	m_mtx.unlock();
}

SoundID AudioController::createSound(std::string sound, bool persist, AudioController::SoundType type)
{
	m_mtx.lock();
	int effectIndex = findEffect(sound);
	if (effectIndex == -1)
	{
		// not found in library
		if (load(sound) == false)
			return NULL; // failed

		effectIndex = (int)m_library.size() - 1;
	}

	// create instance
	m_playlist.push_back(SoundInstance());
	m_playlist.back().attenuationModel = m_modelFunctions[m_selectedModel];
	m_playlist.back().rolloff = m_rolloff;
	m_playlist.back().offset = m_offset;
	m_playlist.back().clamp = m_clamp;
	m_playlist.back().clampMax = m_clampMax;
	m_playlist.back().clampMaxEnd = m_clampMaxEnd;
	m_playlist.back().clampMin = m_clampMin;
	m_playlist.back().clampMinStart = m_clampMinStart;

	alGenSources(1, &m_playlist.back().source);
	alSourcei(m_playlist.back().source, AL_BUFFER, m_library[effectIndex].buffer);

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
		alDeleteSources(1, &m_playlist[index].source);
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
		updateAttenuation(m_playlist[index]);
		alSourcei(m_playlist[index].source, AL_LOOPING, repeat);
		alSourcePlay(m_playlist[index].source);
	}
	m_mtx.unlock();
}

void AudioController::pause(SoundID id)
{
	m_mtx.lock();
	int index = findID(id);
	if (index != -1)
	{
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
		alSourcef(m_playlist[index].source, AL_SEC_OFFSET, time);
	}
	m_mtx.unlock();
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

void AudioController::setAttenuation(SoundID id, atnFuncPtr attenuationModel, float rolloff, float offset, bool clamp, float maxClamp, float minClamp, float maxClampEnd, float minClampStart)
{
	m_mtx.lock();
	int index = findID(id);
	if (index != -1)
	{
		m_playlist[index].attenuationModel = attenuationModel;
		m_playlist[index].rolloff = rolloff;
		m_playlist[index].offset = offset;
		m_playlist[index].clamp = clamp;
		m_playlist[index].clampMax = maxClamp;
		m_playlist[index].clampMin = minClamp;
		m_playlist[index].clampMaxEnd = maxClampEnd;
		m_playlist[index].clampMinStart = minClampStart;
	}
	m_mtx.unlock();
}

void AudioController::fadeOut(SoundID id, double time)
{
	m_mtx.lock();
	m_events.push_back(std::make_shared<EventFadeOut>(id, time));
	m_mtx.unlock();
}

void AudioController::fadeIn(SoundID id, double time)
{
	m_mtx.lock();
	m_events.push_back(std::make_shared<EventFadeIn>(id, time));
	m_mtx.unlock();
}

bool AudioController::isListed(SoundID id) const { return (findID(id) != -1); }

bool AudioController::isPlaying(SoundID id)
{
	m_mtx.lock();
	bool playing = false;

	int index = findID(id);
	if (index != -1)
	{
		ALenum state;
		alGetSourcei(m_playlist[index].source, AL_SOURCE_STATE, &state);

		if (state == AL_PLAYING)
			playing = true;
	}

	m_mtx.unlock();
	return playing;
}
