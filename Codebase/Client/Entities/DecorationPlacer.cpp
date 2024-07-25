#include "pch.h"
#include "DecorationPlacer.h"
#include "DecorationObject.h"
#include "MarchingCubeHandler.h"
#include "SceneManager.h"

// const variables
const std::vector<std::vector<std::string>> DecorationPlacer::s_decorationObjectNames[3] =
{
	{	// FLOOR
		{"mush_0_0.fbx","mush_0_1.fbx","mush_0_2.fbx"},
		{"mush_1_0.fbx","mush_1_1.fbx","mush_1_2.fbx"},
		//{"mossyRock_0.fbx","mossyRock_1.fbx","mossyRock_2.fbx","mossyRock_3.fbx","mossyRock_4.fbx",},
		//{"stalagtite_0.fbx","stalagtite_1.fbx","stalagtite_2.fbx",},
	},
	{	// WALL
		//{"root_0.fbx","root_1.fbx","root_2.fbx","root_3.fbx",}, 
		{"wallMush_0_0.fbx","wallMush_0_1.fbx",},
	},
	{	// CEILING
		//{"stalagtite_0.fbx","stalagtite_1.fbx","stalagtite_2.fbx",},
		{"hangplant_0.fbx", "hangplant_1.fbx",},
		//{"root_ceil_0.fbx","root_ceil_1.fbx",},


	}
};
const std::vector<std::string> DecorationPlacer::s_decorationObjectSoundEntities[3] = {
	{
		"destroyShroom", // mush_0
		"destroyShroom", // mush_1
	},
	{
		"destroyShroom" // wallMush_0
	},
	{
		"destroyPlant" // hangplant
	}
};

void DecorationPlacer::placeDecorObjects(MarchingCubeHandler* mc, int nrOfObjects, std::vector<std::shared_ptr<DecorationObject>>& outObjects)
{
	// find placements from mc structurepoints
	const std::vector<CaveCarver::StructurePoint> structurePoints = mc->getStructurePoints();


	//float minDotVal, maxDotVal;
	float dotLessIsCeil = -0.6f;
	float dotGreaterIsFloor = 0.6f;

	//switch (category)
	//{
	//case DecorationPlacer::FLOOR:
	//	maxDotVal = 1.f;
	//	minDotVal = 0.6f;
	//	break;
	//case DecorationPlacer::WALL:
	//	maxDotVal = 0.6f;
	//	minDotVal = -0.6f;
	//	break;
	//case DecorationPlacer::CEILING:
	//	break;
	//	maxDotVal = -0.6f;
	//	minDotVal = -1.f;
	//default:
	//	std::cout << "wrong category input to DecorationPlacer::placeDecorObjects" << std::endl;
	//	break;
	//}

	// place objects in clusters based on points
	int clusterSize = 0;
	int clusterType = 0;
	int modelIndexInCluster = 0;
	int category = 0;
	int structureSize = (int)structurePoints.size();
	int random = rand();

	float3 intersectPos, intersectNormal;
	float rayDist;
	int placedObjs = 0;

	size_t maxAttempts = nrOfObjects * 10;
	size_t failedAttempts = 0;
	while (placedObjs < nrOfObjects && failedAttempts < maxAttempts)
	{
		// get cluster size
		clusterSize = min((int)RandomFloat(3, 5), nrOfObjects - placedObjs);
		// get cluster type
		int clusterTypeSeed = random;
		//clusterType = random % s_decorationObjectNames[0].size();
		float3 clusterPos = structurePoints[random % structureSize].pos;
		float3 clusterDir = RandomFloat3(-1.f, 1.f);

		// place objects in cluster
		for (int i = 0; i < clusterSize; ++i)
		{
			// raycast to surface

			float3 rayDir = clusterDir + RandomFloat3(-1.f, 1.f);
			if (rayDir.LengthSquared() < 0.001f)	// ensure it's not somehow zero 
				rayDir = float3::Down;
			else
				rayDir.Normalize();
			rayDist = 10.f;

			if (mc->raycast(clusterPos, rayDir, rayDist, intersectPos, intersectNormal))
			{
				random = rand();
				outObjects[placedObjs].get()->setPosition(intersectPos);
				outObjects[placedObjs].get()->turnTopTo(intersectNormal);
				outObjects[placedObjs].get()->rescale(RandomFloat(0.8f, 2.0f));

				float dot = float3::Up.Dot(intersectNormal);
				if (dot > dotGreaterIsFloor)	// floor
				{
					category = FLOOR;
				}
				else if (dot < dotLessIsCeil)	// ceiling
				{
					category = CEILING;

				}
				else							// wall
				{
					category = WALL;

				}
				clusterType = clusterTypeSeed % s_decorationObjectNames[category].size();
				modelIndexInCluster = random % s_decorationObjectNames[category][clusterType].size();
				std::string modelName = s_decorationObjectNames[category][clusterType][modelIndexInCluster];
				std::string soundEntityName = s_decorationObjectSoundEntities[category][clusterType];

				outObjects[placedObjs].get()->setModelName(modelName);
				outObjects[placedObjs].get()->setDestructionSoundName(soundEntityName);


				/* ugly temp hard coding incoming */
				// wall shrooms
				if (modelName.find("wallMush") != std::string::npos)
				{
					// goal: turn forward to up without shifting top.

					outObjects[placedObjs].get()->turnForwardTo(intersectNormal);

					float3 projectionOffset = intersectNormal * intersectNormal.Dot(-float3::Up);
					float3 projection = float3::Up + projectionOffset;
					outObjects[placedObjs].get()->turnTopTo(projection);
					projection = float3::Lerp(projection, float3::Up, 0.5f);
					outObjects[placedObjs].get()->turnTopTo(projection);
				}
				// stalagtites and stalagmites
				else if (modelName.find("stalagtite") != std::string::npos || modelName.find("stalagmite") != std::string::npos)
				{
					// project float3:Up on normal					
					float3 projection = float3::Up * intersectNormal.Dot(float3::Up);
					outObjects[placedObjs].get()->turnTopTo(projection);
					outObjects[placedObjs].get()->rotateByAxis(float3::Up, (float)random);
				}
				// hangplant
				else if (modelName.find("hangplant") != std::string::npos)
				{
					outObjects[placedObjs].get()->turnTopTo(intersectNormal);
					outObjects[placedObjs].get()->rotateByAxis(intersectNormal, RandomFloat(0, DirectX::XM_2PI));
				}

				placedObjs++;
			}
			else
				failedAttempts++;
		}
	}
	if (failedAttempts >= maxAttempts) {
		LOG_WARNING("Failed placing all decorative objects!")
	}
}
