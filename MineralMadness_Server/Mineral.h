#pragma once

#include <iostream>

#include "Transform.h"

/*
Contains information about the crystals

Different types, colors, value...
*/

class Mineral
{
private:
	Mineral();
	~Mineral();

	std::shared_ptr<Transform> m_transform;
public:

};