#pragma once

#include <iostream>

#include "Transform.h"

/*
Bomb projectile simulation.

Collision checks.
*/

class Bomb
{
private:
	std::shared_ptr<Transform> m_transform;
public:
	Bomb();
	~Bomb();
};
