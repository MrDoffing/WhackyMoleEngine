#pragma once
#include "PipelineState.h"
#include "CullingTrees.h"

template <typename STRUCT>
class DrawableOctree : public Octree<STRUCT>, public RenderBase
{
public:
	float4x4 m_matrix_renderingOrientation;
};

