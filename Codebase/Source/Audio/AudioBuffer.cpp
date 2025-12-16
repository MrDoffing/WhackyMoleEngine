#include "pch.h"
#include "AudioBuffer.h"
#include "ErrorLogger.h"
#include "AudioDebug.h"


ALenum AudioBuffer::getAlFormat(int numChannels)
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
		ErrorLogger::logError("(AudioBuffer) " + std::to_string(numChannels) + " channels is an unsuported format");
		break;
	}

	return format;
}



AudioBuffer::AudioBuffer(WavData& data, const std::string& soundName)
{
	m_data = data;
	m_soundName = soundName;

	ALenum format = getAlFormat(m_data.channels);
	alCall(alGenBuffers, 1, &m_buffer);
	alCall(alBufferData, m_buffer, format, m_data.pcmData.data(), static_cast<ALsizei>(m_data.pcmData.size() * 2) /*two bytes per sample*/, m_data.sampleRate);
}

AudioBuffer::~AudioBuffer()
{
	//release();
	ErrorLogger::logWarning("AudioBuffer resource destroyed");
}



void AudioBuffer::release()
{
	//if (alCallReturn(alIsBuffer, m_buffer))
	//	alCall(alDeleteBuffers, 1, m_buffer);
}



std::string AudioBuffer::getSoundName() const
{
	return m_soundName;
}

ALuint AudioBuffer::getBuffer()
{
	return m_buffer;
}

const WavData& AudioBuffer::getRawData() const
{
	return m_data;
}
