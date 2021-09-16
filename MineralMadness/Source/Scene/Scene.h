#pragma once
#include "SimpleDirectX.h"
#include "PipelineState.h"
#include <MarchingCube.h>

class Scene
{
public:
	MarchingCube m_mc;

public:
	/* Restarts game scene back to original state */
	void reset();

	void init();

	Scene();
};

