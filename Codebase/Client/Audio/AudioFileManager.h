#pragma once
#include "AudioDebug.h"


class AudioFileManager
{
private:
	// -- Private Structs --
	struct WavData
	{
		unsigned int channels = 0;
		unsigned int sampleRate = 0;
		drwav_uint64 totalPCMFrameCount = 0;
		std::vector<uint16_t> pcmData;
		drwav_uint64 getTotalSamples() { return totalPCMFrameCount * channels; }
	};

	/*struct SoundTemplate
	{
		ALuint buffer = 0;
		std::string name;
	};*/



	const std::string m_folderPath = "Assets/Sounds/";
	const std::string m_SuportedFileFormats[3] = {
		".wav",
		".mp3",
		".flac"
	};

	//std::vector<SoundTemplate> m_library;


	ALenum getAlFormat(int numChannels);
	//ALuint readFile(const std::string& sound);

	//ALuint readFile(const std::string& path);
	//bool load(std::string sound);

public:
	AudioFileManager();
	~AudioFileManager();

	ALuint readFile(const std::string& path);
	//bool load(std::string sound);
};
