#pragma once
#include "SimpleDirectX.h"
#include "PipelineState.h"
#include "MarchingCubeHandler.h"
#include "Light.h"

class Scene
{
public:
	MarchingCubeHandler m_mc;
	std::vector<Light> m_lights;

public:
	/* Restarts game scene back to original state */
	void reset();

	void init();

	Scene();
};

