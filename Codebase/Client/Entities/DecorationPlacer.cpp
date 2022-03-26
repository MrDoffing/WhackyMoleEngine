#include "pch.h"
#include "DecorationPlacer.h"
#include "MarchingCubeHandler.h"
#include "SceneManager.h"

// const variables
const std::vector<std::vector<std::string>> DecorationPlacer::s_decorationObjectNames[3] =
{
	{	// FLOOR
		{"mush_0_0.fbx","mush_0_1.fbx","mush_0_2.fbx"},
		{"mush_1_0.fbx","mush_1_1.fbx","mush_1_2.fbx"},
	},
	{	// WALL
		{"todo.fbx"}
	},
	{	// CEILING
		{"comming soon in theaters near you.fbx"}
	}
};

void DecorationPlacer::placeDecorObjects(MarchingCubeHandler* mc, int nrOfObjects, std::vector<std::shared_ptr<DecorationObject>>& outObjects, PlaceCategory category)
{
	// find placements from mc structurepoints
	const std::vector<CaveCarver::StructurePoint> structurePoints = mc->getStructurePoints();

	// define 
	float minDownAngle, maxDownAngle;
	switch (category)
	{
	case DecorationPlacer::FLOOR:
		break;
	case DecorationPlacer::WALL:
		break;
	case DecorationPlacer::CEILING:
		break;
	default:
		break;
	}

	// place objects in clusters based on points
	int clusterSize = 0;
	int clusterType = 0;
	int modelIndexInCluster = 0;
	int structureSize = structurePoints.size();
	for (int iObj = 0; iObj < nrOfObjects; iObj += clusterSize)
	{
		// get cluster size
		clusterSize = min((int)RandomFloat(3, 7), iObj - nrOfObjects);
		// get cluster type
		clusterType = rand() % s_decorationObjectNames[category].size();

		// place objects in cluster
		for (int i = 0; i < clusterSize; ++i)
		{
			float3 startPos = structurePoints[rand() % structureSize].pos;
			modelIndexInCluster = rand() % s_decorationObjectNames[category][clusterType].size();
			std::string modelName = s_decorationObjectNames[category][clusterType][modelIndexInCluster];

		}
	}
}


/**
hemta 3d fält från mc.

maskera punkter där gradient har viss lutning för categorin.




*/