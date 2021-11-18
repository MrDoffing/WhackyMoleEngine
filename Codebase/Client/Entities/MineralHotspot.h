#pragma once
#include "Mineral.h"
//forward declaration

class MineralHotspot : public Mineral
{
private:
	void _draw(const float4x4& matrix) override;
	
public:
	MineralHotspot();
	~MineralHotspot();
	void setHitbox() override;
	void initLight() override;
};