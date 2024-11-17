#include "pch.h"
#include "AudioDebug.h"


AudioLogger AudioLogger::m_this;



AudioLogger::AudioLogger()
{
}



AudioLogger* AudioLogger::getInstance()
{
	return &m_this;
}



void AudioLogger::imGuiProperties()
{
	ImGui::ListBoxHeader("", ImVec2(600, 300));
	for (unsigned int i = 0u; i < m_logs.size(); i++)
	{
		ImGui::Text(m_logs[i].c_str());
	}
	ImGui::ListBoxFooter();

	if (ImGui::Button("Clear logs"))
	{
		m_logs.clear();
	}
}

void AudioLogger::log(const std::string& log)
{
	if (m_logs.size() >= 30)
		m_logs.erase(m_logs.begin());

	m_logs.push_back(log);
}



std::string AlErrorCodeToString(ALenum errorCode)
{
	switch (errorCode)
	{
		case AL_NO_ERROR: return "AL_NO_ERROR";
		case AL_INVALID_NAME: return "AL_INVALID_NAME";
		case AL_INVALID_ENUM: return "AL_INVALID_ENUM";
		case AL_INVALID_VALUE: return "AL_INVALID_VALUE";
		case AL_INVALID_OPERATION: return "AL_INVALID_OPERATION";
		case AL_OUT_OF_MEMORY: return "AL_OUT_OF_MEMORY";
		default: return "UNKOWN AL ERROR CODE";
	}
}

std::string AlcErrorCodeToString(ALCenum errorCode)
{
	switch (errorCode)
	{
		case ALC_NO_ERROR: return "ALC_NO_ERROR";
		case ALC_INVALID_DEVICE: return "ALC_INVALID_DEVICE";
		case ALC_INVALID_CONTEXT: return "ALC_INVALID_CONTEXT";
		case ALC_INVALID_ENUM: return "ALC_INVALID_ENUM";
		case ALC_INVALID_VALUE: return "ALC_INVALID_VALUE";
		case ALC_OUT_OF_MEMORY: return "ALC_OUT_OF_MEMORY";
		default: return "UNKOWN ALC ERROR CODE";
	}
}

bool AlErrorCheck(const char* filePath, int line)
{
	ALenum AlCode = AL_NO_ERROR;
	AlCode = alGetError();

	if (AlCode != AL_NO_ERROR)
	{
		std::string errorMessage = AlErrorCodeToString(AlCode);

		std::string file = filePath;
		size_t index = file.find_last_of('\\');

		if (index != std::string::npos)
		{
			file = file.substr(index + 1, file.size());
		}

		// log the error message
		AudioLogger::getInstance()->log("AL error occurred: " + errorMessage + ", in file: " + file + ", line: " + std::to_string(line));
	}

	return (bool)AlCode;
}

bool AlcErrorCheck(const char* filePath, int line, ALCdevice* device)
{
	ALCenum AlcCode = ALC_NO_ERROR;
	AlcCode = alcGetError(device);

	if (AlcCode != ALC_NO_ERROR)
	{
		std::string errorMessage = AlcErrorCodeToString(AlcCode);

		std::string file = filePath;
		size_t index = file.find_last_of('\\');

		if (index != std::string::npos)
		{
			file = file.substr(index + 1, file.size());
		}

		// log the error message
		AudioLogger::getInstance()->log("ALC error occurred: " + errorMessage + ", in file: " + file + ", line: " + std::to_string(line));
	}

	return (bool)AlcCode;
}
