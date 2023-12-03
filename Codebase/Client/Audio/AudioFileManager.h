#pragma once
#include "AudioDebug.h"

class AudioFileManager
{
private:
	const std::string m_pre_path = "Assets/Sounds/";
	const std::string m_formats[2] = {
		".wav",
		".aiff"
	};

	ALenum getALFormat(int numChannels, int bitDepth);
public:
	AudioFileManager();
	~AudioFileManager();

	ALuint readFile(const std::string& sound);
};
