#pragma once
#include "SimpleDirectX.h"
#include "PipelineState.h"
#include "MarchingCubeHandler.h"

class Scene
{
public:
	MarchingCubeHandler m_mc;

public:
	/* Restarts game scene back to original state */
	void reset();

	void init();

	Scene();
};

