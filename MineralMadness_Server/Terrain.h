#pragma once

#include <iostream>

#include "Mineral.h"

class Terrain
{
private:
	Terrain();
	~Terrain();

	std::vector<std::shared_ptr<Mineral>> m_minerals;
public:

};