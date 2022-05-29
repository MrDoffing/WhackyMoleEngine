#pragma once

#include "ErrorLogger.h"

//#define CHECK_HRESULT AudioErrorLogger::getInstance()->CheckAlResult(__FILE__, __func__, __LINE__)

#define alCall(function, ...) alCallImpl(__FILE__, __LINE__, function, __VA_ARGS__)

class AudioErrorLogger
{
private:
	static AudioErrorLogger m_this;

	//std::string AlErrorCodeToString(ALenum errorCode);
	AudioErrorLogger();
public:

	static AudioErrorLogger* getInstance();

	//bool CheckAlResult(const char* file, const char* func, int line);
};

std::string AlErrorCodeToString(ALenum errorCode);

template<typename alFunction, typename... Args>
bool alCallImpl(const char* file, int line, alFunction function, Args... args)
{
	function(args...);

	ALenum AlCode = AL_NO_ERROR;

#if DEV_MODE
	AlCode = alGetError();

	if (AlCode != AL_NO_ERROR)
	{
		std::string errorMessage = AlErrorCodeToString(AlCode);

		// log the error message
		ErrorLogger::logWarning("AL error acurred: " + errorMessage + ", in file: " + file + ", line: " + std::to_string(line));
		//std::cout << "AL error acurred: " << errorMessage << ", in file: " << file << ", line: " << line << std::endl;
	}
#endif

	return (bool)AlCode;
}

