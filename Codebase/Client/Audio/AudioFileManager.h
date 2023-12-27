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

	struct SoundBuffer
	{
		ALuint buffer = 0;
		std::string name;
	};


	// -- Private Variables --
	const std::string m_folderPath = "Assets/Sounds/";
	const std::string m_fileEnding = ".wav";
	/*const std::string m_SuportedFileFormats[3] = {  // Migth add suport for these later
		".wav",
		".mp3",
		".flac"
	};*/

	std::vector<SoundBuffer> m_library;


	// -- Private Functions --
	int findSoundBuffer(const std::string& sound) const;
	ALenum getAlFormat(int numChannels);
	ALuint readFile(const std::string& path);
	int load(const std::string& sound);

public:
	AudioFileManager();
	~AudioFileManager();

	void clearSoundLibrary();
	ALuint getSoundBuffer(const std::string& sound);
};
