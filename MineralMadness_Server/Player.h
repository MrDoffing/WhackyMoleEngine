#pragma once

#include <iostream>

#include "Transform.h"

/*
Takes input from the client and move the character serverside.
Collision checks.

*/

class Player
{
private:
	std::shared_ptr<Transform> m_transform;
public:
	Player();
	~Player();
};
