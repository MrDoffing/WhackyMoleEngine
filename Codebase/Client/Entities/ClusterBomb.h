#include "Dynamite.h"
#pragma once
class ClusterBomb : public Dynamite
{
private:
	void explode() override;
public:
	ClusterBomb(float blastForce = 70.0f, float blastRadius = 1.0f, int blastDamage = 50);
	~ClusterBomb();
	bool isClusterBomb() override { return true; }
};

