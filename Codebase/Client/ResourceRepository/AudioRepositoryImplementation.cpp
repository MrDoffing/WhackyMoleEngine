#include "pch.h"
#include "AudioRepositoryImplementation.h"

#include "ErrorLogger.h"

// DR_WAV_IMPLEMENTATION needs to be defined in a c/cpp file once.
#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"



std::string AudioRepositoryImplementation::parseSoundName(const std::string& path)
{
	std::string soundName = path;

	std::size_t pathPos = soundName.find_last_of("/");
	soundName = soundName.substr(pathPos+1);

	std::size_t fileExtentionPos = soundName.find_last_of(".");
	soundName = soundName.substr(0, fileExtentionPos);

	return soundName;
}

bool AudioRepositoryImplementation::readFile(const std::string& path, AudioBuffer*& audioBuffer)
{
	WavData audioData;
	bool success = false;

	drwav_int16* pSampleData = drwav_open_file_and_read_pcm_frames_s16(path.c_str(), &audioData.channels, &audioData.sampleRate, &audioData.totalPCMFrameCount, nullptr);
	success = pSampleData != NULL;
	if (success)
	{
		audioData.pcmData.resize(size_t(audioData.getTotalSamples()));
		std::memcpy(audioData.pcmData.data(), pSampleData, audioData.pcmData.size() * 2 /*two bytes in s16*/);

		std::string soundName = parseSoundName(path);
		audioBuffer = new AudioBuffer(audioData, soundName);
	}

	drwav_free(pSampleData, nullptr);
	return success;
}

ResourcePtr AudioRepositoryImplementation::loadResource(std::string path)
{
	//ErrorLogger::logWarning(path);

	AudioBuffer* dataPtr = nullptr;
	readFile(path, dataPtr);
	return dataPtr;
}



AudioRepositoryImplementation::AudioRepositoryImplementation() : ResourceRepository("Audio", AUDIO_PATH)
{
}
