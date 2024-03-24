#include "pch.h"
#include "AudioFileManager.h"
#include "ErrorLogger.h"

// DR_WAV_IMPLEMENTATION needs to be defined in a c/cpp file once.
#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"


int AudioFileManager::findSoundBuffer(const std::string& sound) const
{
	int index = -1;

	for (int i = 0; i < m_library.size(); i++)
	{
		if (m_library[i].name == sound)
		{
			index = i;
			break;
		}
	}

	return index;
}

ALenum AudioFileManager::getAlFormat(int numChannels)
{
	ALenum format = AL_NONE;

	switch (numChannels)
	{
	case 1:
		format = AL_FORMAT_MONO16;
		break;
	case 2:
		format = AL_FORMAT_STEREO16;
		break;
	default:
		ErrorLogger::logError("(AudioFileManager) " + std::to_string(numChannels) + " channels is an unsuported format");
		break;
	}

	return format;
}

ALuint AudioFileManager::readFile(const std::string& path)
{
	WavData audioData;
	ALuint buffer = 0;

	drwav_int16* pSampleData = drwav_open_file_and_read_pcm_frames_s16(path.c_str(), &audioData.channels, &audioData.sampleRate, &audioData.totalPCMFrameCount, nullptr);
	if (pSampleData != NULL)
	{
		audioData.pcmData.resize(size_t(audioData.getTotalSamples()));
		std::memcpy(audioData.pcmData.data(), pSampleData, audioData.pcmData.size() * 2 /*twobytes_in_s16*/);

		ALenum format = getAlFormat(audioData.channels);

		alCall(alGenBuffers, 1, &buffer);
		alCall(alBufferData, buffer, format, audioData.pcmData.data(), audioData.pcmData.size() * 2 /*two bytes per sample*/, audioData.sampleRate);
	}

	drwav_free(pSampleData, nullptr);
	return buffer;
}

int AudioFileManager::load(const std::string& sound)
{
	int bufferIndex = -1;

	std::string path = m_folderPath + sound + m_fileEnding;
	ALuint buffer = readFile(path);

	if (buffer == 0)
	{
		ErrorLogger::logError("(AudioFileManager) Failed to load audio file: " + path);
	}
	else
	{
		ErrorLogger::log("Loaded Resource(Audio): " + path);

		m_library.resize(m_library.size() + 1);
		m_library[m_library.size() - 1].buffer = buffer;
		m_library[m_library.size() - 1].name = sound;

		bufferIndex = (int)m_library.size() - 1;
	}

	return bufferIndex;
}

AudioFileManager::AudioFileManager()
{
}

AudioFileManager::~AudioFileManager()
{
}

void AudioFileManager::clearSoundLibrary()
{
	for (unsigned int i = 0; i < m_library.size(); i++)
		alCall(alDeleteBuffers, 1, &m_library[i].buffer);

	m_library.clear();
}

ALuint AudioFileManager::getSoundBuffer(const std::string& sound)
{
	ALuint buffer = 0;
	int bufferIndex = findSoundBuffer(sound);

	if (bufferIndex < 0)
	{
		bufferIndex = load(sound);
		if (bufferIndex >= 0)
		{
			buffer = m_library[bufferIndex].buffer;
		}
	}
	else
	{
		buffer = m_library[bufferIndex].buffer;
	}


	return buffer;
}