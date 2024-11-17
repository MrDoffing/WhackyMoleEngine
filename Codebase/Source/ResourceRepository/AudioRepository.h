#pragma once
#include "RepositoryInterfaces.h"
#include "AudioBuffer.h"

namespace AudioRepository
{
	Repository<AudioBuffer>* getInstance();
};