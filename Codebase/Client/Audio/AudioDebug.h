#pragma once

#include "ErrorLogger.h"

#define alCall(function, ...) AlCall(__FILE__, __LINE__, function, __VA_ARGS__)
#define alCallReturn(function, ...) AlCallReturn(__FILE__, __LINE__, function, __VA_ARGS__)
#define alcCall(device, function, ...) AlcCall(__FILE__, __LINE__, device, function, __VA_ARGS__)
#define alcCallReturn(device, function, ...) AlcCallReturn(__FILE__, __LINE__, device, function, __VA_ARGS__)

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
std::string AlcErrorCodeToString(ALCenum errorCode);

bool AlErrorCheck(const char* filePath, int line);
bool AlcErrorCheck(const char* filePath, int line, ALCdevice* device);

template<typename alFunction, typename... Args>
bool AlCall(const char* filePath, int line, alFunction function, Args... args)
{
	function(args...);

	bool result = true;

#if DEV_MODE
	result = AlErrorCheck(filePath, line);
#endif

	return result;
}

template<typename alFunction, typename... Args>
auto AlCallReturn(const char* filePath, int line, alFunction function, Args... args)
{
	auto returnVal = function(args...);

#if DEV_MODE
	AlErrorCheck(filePath, line);
#endif

	return returnVal;
}

template<typename alFunction, typename... Args>
bool AlcCall(const char* filePath, int line, ALCdevice* device, alFunction function, Args... args)
{
	function(args...);

	bool result = true;

#if DEV_MODE
	result = AlcErrorCheck(filePath, line, device);
#endif

	return result;
}

template<typename alFunction, typename... Args>
bool AlcCallReturn(const char* filePath, int line, ALCdevice* device, alFunction function, Args... args)
{
	auto returnVal = function(args...);

#if DEV_MODE
	AlcErrorCheck(filePath, line, device);
#endif

	return returnVal;
}
