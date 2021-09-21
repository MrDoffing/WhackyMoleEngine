#pragma once
#include "SimpleDirectX.h"
#include "PipelineState.h"
#include "MarchingCube.h"
#include "Light.h"

class Scene
{
public:
	MarchingCube m_mc;
	std::vector<Light> m_lights;

public:
	/* Restarts game scene back to original state */
	void reset();

	void init();

	Scene();
};

