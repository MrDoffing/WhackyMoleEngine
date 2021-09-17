#pragma once
#include "SimpleDirectX.h"
#include "PipelineState.h"
#include <MarchingCube.h>
#include <GameObject.h>

class Scene
{
public:
	MarchingCube m_mc;
	GameObject m_obj;

public:
	/* Restarts game scene back to original state */
	void reset();

	void init();

	Scene();
};

