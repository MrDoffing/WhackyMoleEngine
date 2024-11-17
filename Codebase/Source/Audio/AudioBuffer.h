#pragma once
#include "AudioController.h"

struct WavData
{
	unsigned int channels = 0;
	unsigned int sampleRate = 0;
	drwav_uint64 totalPCMFrameCount = 0;
	std::vector<uint16_t> pcmData;
	drwav_uint64 getTotalSamples() { return totalPCMFrameCount * channels; }
};

class AudioBuffer
{
private:
	WavData m_data;

	std::string m_soundName;
	ALuint m_buffer = 0;

	ALenum getAlFormat(int numChannels);

public:
	AudioBuffer(WavData& data, const std::string& soundName);
	~AudioBuffer();

	void release();

	std::string getSoundName() const;
	ALuint getBuffer();
	const WavData& getRawData() const;
};