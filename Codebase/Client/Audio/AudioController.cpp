#include "pch.h"
#include "AudioController.h"
#include "ErrorLogger.h"

AudioController AudioController::m_this;

int AudioController::findID(SoundID id)
{
	for (int i = 0; i < m_playlist.size(); i++)
	{
		if (m_playlist[i].id == id)
			return i;
	}
	return -1;
}

int AudioController::findEffect(std::string sound)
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
	sf::Int16 samples[chunkSize];
	sf::Uint64 count = 0;
	do
	{
		count = file.read(samples, chunkSize);

		for (unsigned int i = 0; i < count; i++)
			soundData.push_back(samples[i]);

	} while (count > 0);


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
		//m_playlist[i].instance->SetVolume(getVolume(m_playlist[i].type));
		gain = Map(getVolume(m_playlist[i].type), 0.0f, 1.0f, minGain, maxGain);
		alSourcef(m_playlist[i].source, AL_GAIN, gain);
	}
}

void AudioController::updateInstanceVolume(SoundInstance* instance)
{
	if (instance)
	{
		//instance->instance->SetVolume(getVolume(instance->type) * instance->volume);
		float gain = Map(getVolume(instance->type) * instance->volume, 0.0f, 1.0f, minGain, maxGain);
		alSourcef(instance->source, AL_GAIN, gain);
	}
}

SoundID AudioController::genID()
{
	return ++m_idBank;
}

AudioController::AudioController()
{

	//// Needed to be able to load textures and possibly other things.
	//HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	//if (FAILED(hr))
	//{
	//	//ErrorLogger::messageBox(hr, "Failed to run CoInitalize(NULL) in AudioHandler");
	//	ErrorLogger::logError("Failed to run CoInitalize(NULL) in AudioHandler", hr);
	//	return;
	//}

	///*AUDIO_ENGINE_FLAGS eflags = AudioEngine_EnvironmentalReverb | AudioEngine_ReverbUseFilters;
	//m_audioEngine = std::make_unique<AudioEngine>(eflags);
	//m_audioEngine->SetReverb(Reverb_ConcertHall);*/

	//DirectX::AUDIO_ENGINE_FLAGS eflags = DirectX::AudioEngine_Default;
	//m_audioEngine = std::make_unique<DirectX::AudioEngine>(eflags);

	m_audioDevice = alcOpenDevice(nullptr);
	if (!m_audioContext)
	{
		// Handle error
		//ErrorLogger::logError("Failed to open sound device");
	}

	m_audioContext = alcCreateContext(m_audioDevice, nullptr);
	if (!m_audioContext)
	{
		// Handle error
		//ErrorLogger::logError("Failed to create sound context");
	}

	if (!alcMakeContextCurrent(m_audioContext))
	{
		// Handle error
		//ErrorLogger::logError("Failed to set sound context as current");
	}

}

AudioController::~AudioController()
{
	alcMakeContextCurrent(nullptr);
	alcDestroyContext(m_audioContext);
	alcCloseDevice(m_audioDevice);
}

AudioController* AudioController::getInstance()
{
	return &m_this;
}

void AudioController::setMasterVolume(float value)
{
	m_masterVolume = value;
	updatePlaylistVolumes();
}

float AudioController::getMasterVolume() const
{
	return m_masterVolume;
}

void AudioController::setMusicVolume(float value)
{
	m_musicVolume = value;
	updatePlaylistVolumes();
}

float AudioController::getMusicVolume() const
{
	return m_musicVolume;
}

void AudioController::setEffectsVolume(float value)
{
	m_effectsVolume = value;
	updatePlaylistVolumes();
}

float AudioController::getEffectsVolume() const
{
	return m_effectsVolume;
}

void AudioController::update(double dt)
{
	for (unsigned int i = 0; i < m_playlist.size(); i++)
	{
		//ALfloat pitch = 0.0f;
		//alGetSourcef(m_playlist[i].source, AL_PITCH, &pitch);
		//std::cout << "Pitch out: " << pitch << std::endl;

		/*ALfloat gain = 0.0f, max_gain = 0.0f, min_gain = 0.0f;
		alGetSourcef(m_playlist[i].source, AL_MAX_GAIN, &max_gain);
		alGetSourcef(m_playlist[i].source, AL_MIN_GAIN, &min_gain);
		alGetSourcef(m_playlist[i].source, AL_GAIN, &gain);
		std::cout << "Gain: " << gain << "\tMax Gain: " << max_gain << "\tMin Gain: " << min_gain << std::endl;*/


		ALenum state;
		alGetSourcei(m_playlist[i].source, AL_SOURCE_STATE, &state);
		if (state != AL_PLAYING)
		{
			alDeleteSources(1, &m_playlist[i].source);
			m_playlist.erase(m_playlist.begin() + i);
		}
	}

	//m_audioEngine->Update();

	//// Remove paused and stopped instances
	//for (size_t i = 0; i < m_playlist.size(); i++)
	//{
	//	if (m_playlist[i].instance->GetState() == DirectX::SoundState::PAUSED ||
	//		m_playlist[i].instance->GetState() == DirectX::SoundState::STOPPED)
	//	{
	//		m_playlist.erase(m_playlist.begin() + i);
	//		i--;
	//	}
	//}

	// Handle events
	for (size_t i = 0; i < m_events.size(); i++)
	{
		if (m_events[i]->update(dt))
		{
			m_events.erase(m_events.begin() + i);
			i--;
		}
	}
}

void AudioController::flush()
{
	m_playlist.clear();
	//m_audioEngine->Reset();
}

SoundID AudioController::play(std::string sound, bool relative, bool repeat, AudioController::SoundType type)
{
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

	//m_playlist.back().instance = m_library[effectIndex].effect->CreateInstance();
	alGenSources(1, &m_playlist.back().source);
	alSourcei(m_playlist.back().source, AL_BUFFER, m_library[effectIndex].buffer);
	alSourcei(m_playlist.back().source, AL_SOURCE_RELATIVE, relative);

	SoundID id = genID();
	m_playlist.back().id = id;
	m_playlist.back().type = type;
	//start instance

	//m_playlist.back().instance->SetVolume(getVolume(type));
	//m_playlist.back().instance->Play(repeat);
	alSourcef(m_playlist.back().source, AL_MAX_GAIN, maxGain);
	alSourcef(m_playlist.back().source, AL_MIN_GAIN, minGain);
	float gain = Map(getVolume(type), 0.0f, 1.0f, minGain, maxGain);
	alSourcef(m_playlist.back().source, AL_GAIN, gain);
	alSourcei(m_playlist.back().source, AL_LOOPING, repeat);

	alSourcePlay(m_playlist.back().source);

	return id;
}

//SoundID AudioController::play3D(string sound, AudioController::SoundType type, bool repeat) {
//	int effectIndex = findEffect(sound);
//	if (effectIndex == -1) {
//		// not found
//		if (load(sound) == false) {
//			// failed to load
//			ErrorLogger::logError("(AudioController) failed loading sound: " + sound);
//			return NULL;
//		}
//		effectIndex = m_library.size() - 1;
//	}
//
//	// create instance
//	m_playlist.push_back(SoundInstance());
//	m_playlist.back().instance = m_library[effectIndex].effect->CreateInstance(
//		SoundEffectInstance_Use3D | SoundEffectInstance_ReverbUseFilters);
//	SoundID id = genID();
//	m_playlist.back().id = id;
//	m_playlist.back().type = type;
//	m_playlist.back().use3D = true;
//	// start instance
//	m_playlist.back().instance->SetVolume(m_masterVolume);
//	m_playlist.back().instance->Play(repeat);
//
//	return id;
//}

//void AudioController::scaleVolumeByDistance(SoundID id, float distance, float min, float max)
//{
//	int index = findID(id);
//	if (index != -1)
//	{
//		float scale = 1 - Clamp<float>((distance - min) / (max - min), 0, 1);
//		m_playlist[index].volume = powf(scale, 2);
//		//m_playlist[index].instance->SetVolume(getVolume(m_playlist[index].type) * m_playlist[index].volume);
//
//		alSourcef(m_playlist[index].source, AL_GAIN, getVolume(m_playlist[index].type) * m_playlist[index].volume);
//	}
//}

void AudioController::setVolume(SoundID id, float value)
{
	int index = findID(id);
	if (index != -1)
	{
		m_playlist[index].volume = value;
		//m_playlist[index].instance->SetVolume(value);
		float gain = Map(value, 0.0f, 1.0f, minGain, maxGain);
		alSourcef(m_playlist[index].source, AL_GAIN, gain);
	}
}

void AudioController::setPitch(SoundID id, float value)
{
	float newPitch = (1 + value);
	//std::cout << "Orgnl in : " << value << std::endl;
	//std::cout << "Pitch in : " << newPitch << std::endl;

	int index = findID(id);
	if (index != -1)
	{
		alSourcef(m_playlist[index].source, AL_PITCH, Clamp<float>(newPitch, 0.5f, 2.0f));
		//m_playlist[index].instance->SetPitch(Clamp<float>(value, -1, 1));

		float pitch = 0.0f;
		alGetSourcef(m_playlist[index].source, AL_PITCH, &pitch);
		//std::cout << "Pitch out: " << pitch << std::endl;
	}
}

void AudioController::setPosition(SoundID id, float3 position)
{
	int index = findID(id);
	if (index != -1)
	{
		alSource3f(m_playlist[index].source, AL_POSITION, position.x, position.y, -position.z);
	}
}

void AudioController::setListenerPosition(float3 position)
{
	alListener3f(AL_POSITION, position.x, position.y, -position.z);
}

void AudioController::setListenerOrientation(float3 up, float3 at)
{
	float data[6] = { at.x, at.y, -at.z, up.x, up.y, -up.z };
	alListenerfv(AL_ORIENTATION, data);
}

//void AudioController::setPan(SoundID id, float value)
//{
//	int index = findID(id);
//	if (index != -1)
//		m_playlist[index].instance->SetPan(value);
//}

void AudioController::fadeOut(SoundID id, double time)
{
	m_events.push_back(std::make_shared<EventFadeOut>(id, time));
}

void AudioController::fadeIn(SoundID id, double time)
{
	m_events.push_back(std::make_shared<EventFadeIn>(id, time));
}

void AudioController::stop(SoundID id)
{
	int index = findID(id);
	if (index != -1)
	{
		//m_playlist[index].instance->Stop();
		alDeleteSources(1, &m_playlist[index].source);
		m_playlist.erase(m_playlist.begin() + index);
	}
}

bool AudioController::isListed(SoundID id) { return (findID(id) != -1); }
