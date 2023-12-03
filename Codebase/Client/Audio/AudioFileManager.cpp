#include "pch.h"
#include "AudioFileManager.h"
#include "ErrorLogger.h"

// DR_WAV_IMPLEMENTATION needs to be defined in a c/cpp file once.
#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"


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

AudioFileManager::AudioFileManager()
{
}

AudioFileManager::~AudioFileManager()
{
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

//bool AudioFileManager::load(std::string sound)
//{
//	bool audioLoaded = false;
//
//	std::string path = m_folderPath + sound + m_fileEnding;
//	ALuint buffer = readFile(path);
//
//	if (buffer == 0)
//	{
//		ErrorLogger::logError("(AudioFileManager) Failed to load audio file: " + path);
//	}
//	else
//	{
//		ErrorLogger::log("Loaded Resource(Audio): " + path);
//		m_library.resize(m_library.size() + 1);
//		m_library[m_library.size() - 1].buffer = buffer;
//		m_library[m_library.size() - 1].name = sound;
//		audioLoaded = true;
//	}
//	
//	return audioLoaded;
//}