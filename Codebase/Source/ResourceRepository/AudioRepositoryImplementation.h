#pragma once
#include "ResourceRepository.h"
#include "AudioBuffer.h"

#define AUDIO_PATH "Assets/Sounds/"

/*
Singelton class.
Manages shared audio resources.
*/
class AudioRepositoryImplementation : public ResourceRepository
{
private:

	const std::string m_fileEnding = ".wav";
	/*const std::string m_SuportedFileFormats[3] = {  // Migth add suport for these later
		".wav",
		".mp3",
		".flac"
	};*/

	std::string parseSoundName(const std::string& path);
	bool readFile(const std::string& path, AudioBuffer*& audioBuffer);

public:
	ResourcePtr loadResource(std::string path) override;

	AudioRepositoryImplementation();
};

