#pragma once
#include "SimpleDirectX.h"
#include "PipelineState.h"

class Scene
{
private:
public:
	VertexBuffer<float3> m_vbuffer_vertices;
	shared_ptr<PipelineInstance> m_testInstance;

	/* Restarts game scene back to original state */
	void reset();

	void init();

	Scene();
};

