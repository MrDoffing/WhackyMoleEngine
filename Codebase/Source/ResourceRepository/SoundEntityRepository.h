#pragma once
#include "RepositoryInterfaces.h"
#include "SoundEntityDesc.h"

namespace SoundEntityRepository {
	Repository<SoundEntityDesc>* getInstance();
}