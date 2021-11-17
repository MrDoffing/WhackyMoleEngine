#include "pch.h"
#include "MineralHotspot.h"

MineralHotspot::MineralHotspot()
{
	setMaxHealth(120);
	setHealth(getMaxHealth());
	scaleLightIntensity(20);
}

MineralHotspot::~MineralHotspot()
{
}

void MineralHotspot::_draw(const float4x4& matrix)
{
	Mineral::_draw(matrix);

	// todo:: draw icon
}
