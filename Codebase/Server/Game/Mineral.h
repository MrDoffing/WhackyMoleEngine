#pragma once

#include "Transform.h"

/*
Contains information about the crystals

Different types, colors, value...
*/

class Mineral
{
private:
	std::shared_ptr<Transform> m_transform;
public:
	Mineral();
	~Mineral();
};