#include "pch.h"
#include "AudioFileManager.h"
#include "ErrorLogger.h"

#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"


ALenum AudioFileManager::getALFormat(int numChannels, int bitDepth)
{
	ALenum format;

	if (numChannels == 1)
	{
		//ErrorLogger::log("(AudioFileManager) One channel "/* + path*/);

		if (bitDepth == 8)
			format = AL_FORMAT_MONO8;
		else
			format = AL_FORMAT_MONO16;

		//format = AL_FORMAT_MONO16;
	}
	else if (numChannels == 2)
	{
		//ErrorLogger::log("(AudioFileManager) Two channels "/* + path*/);

		if (bitDepth == 8)
			format = AL_FORMAT_STEREO8;
		else
			format = AL_FORMAT_STEREO16;

		//format = AL_FORMAT_STEREO16;
	}
	else
	{
		ErrorLogger::logError("(AudioFileManager) Unsuported sound format for file: "/* + path*/);
	}

	return format;
}

AudioFileManager::AudioFileManager()
{
}

AudioFileManager::~AudioFileManager()
{
}


ALuint AudioFileManager::readFile(const std::string& sound)
{
	//std::string path = m_pre_path + sound + m_formats[0];		// Change later
	std::string path = sound;									// Change later

	//AudioFile<double> audioFile;
	//audioFile.shouldLogErrorsToConsole(false);
	ALuint buffer = 0;
	
	//if (audioFile.load(path))
	//{
	//	ALenum format;

	//	audioFile.printSummary();

	//	if (audioFile.isMono())
	//	{
	//		format = AL_FORMAT_MONO16;
	//	}
	//	else if (audioFile.isStereo())
	//	{
	//		format = AL_FORMAT_STEREO16;
	//	}
	//	else
	//	{
	//		ErrorLogger::logError("(AudioFileManager) Unsuported sound format for file: " + path);
	//		return buffer;
	//	}
	//	
	//	std::vector<double> rawData;
	//	getRawData(audioFile, rawData);

	//	unsigned int numOfBytes = (unsigned int)(rawData.size()) * sizeof(double);
	//	//unsigned int numOfBytes = (unsigned int)(audioFile.getNumSamplesPerChannel() * audioFile.getNumChannels()) * sizeof(int);
	//	//unsigned int numOfBytes = (unsigned int)(audioFile.getNumSamplesPerChannel()) * 2;

	//	alCall(alGenBuffers, 1, &buffer);
	//	alCall(alBufferData, buffer, format, rawData.data(), numOfBytes, audioFile.getSampleRate());
	//}
	//else
	//{
	//	ErrorLogger::logError("(AudioFileManager) Unable to load file: " + path);
	//	return 0;
	//}

	return buffer;
}
