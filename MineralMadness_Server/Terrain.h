#pragma once

#include <iostream>
#include <vector>

#include "Mineral.h"

/*
Handles generation and destruction of terrain.

Cubemarching.

Collision checks. (Or only in Player/Bomb ?)
*/

class Terrain
{
private:
	std::vector<std::shared_ptr<Mineral>> m_minerals;
public:
	Terrain();
	~Terrain();
};