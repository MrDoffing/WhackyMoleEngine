#include "pch.h"
#include "AudioErrorLogger.h"


AudioErrorLogger AudioErrorLogger::m_this;

//std::string AudioErrorLogger::AlErrorCodeToString(ALenum errorCode)
//{
//	switch (errorCode)
//	{
//	case AL_NO_ERROR: return "AL_NO_ERROR";
//	case AL_INVALID_NAME: return"AL_INVALID_NAME";
//	case AL_INVALID_ENUM: return"AL_INVALID_ENUM";
//	case AL_INVALID_VALUE: return"AL_INVALID_VALUE";
//	case AL_INVALID_OPERATION: return"AL_INVALID_OPERATION";
//	case AL_OUT_OF_MEMORY: return"AL_OUT_OF_MEMORY";
//	default: return "Unknown error code";
//	}
//}



AudioErrorLogger::AudioErrorLogger()
{
}



AudioErrorLogger* AudioErrorLogger::getInstance()
{
	return &m_this;
}



//bool AudioErrorLogger::CheckAlResult(const char* file, const char* func, int line)
//{
//	ALenum AlCode = AL_NO_ERROR;
//
//#if DEV_MODE
//	AlCode = alGetError();
//
//	if (AlCode != AL_NO_ERROR)
//	{
//		std::string errorMessage = AlErrorCodeToString(AlCode);
//		// log the error message
//	}
//#endif
//
//	return (bool)AlCode;
//}

std::string AlErrorCodeToString(ALenum errorCode)
{
	switch (errorCode)
	{
		case AL_NO_ERROR: return "AL_NO_ERROR";
		case AL_INVALID_NAME: return"AL_INVALID_NAME";
		case AL_INVALID_ENUM: return"AL_INVALID_ENUM";
		case AL_INVALID_VALUE: return"AL_INVALID_VALUE";
		case AL_INVALID_OPERATION: return"AL_INVALID_OPERATION";
		case AL_OUT_OF_MEMORY: return"AL_OUT_OF_MEMORY";
		default: return "Unknown error code";
	}
}
