#include "Dynamite.h"
#pragma once
class ClusterBomb : public Dynamite
{
private:
	void explode() override;
public:
	ClusterBomb();
	~ClusterBomb();
	bool isClusterBomb() override { return true; }
};

