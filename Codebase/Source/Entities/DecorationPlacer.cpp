#include "pch.h"
#include "DecorationPlacer.h"
#include "DecorationObject.h"
#include "MarchingCubeHandler.h"
#include "SceneManager.h"

// const variables
const std::vector<std::vector<std::string>> DecorationPlacer::s_decorationObjectNames[3] =
{
	{	// FLOOR
		{"Mushroom_type0_0.fbx", "Mushroom_type0_1.fbx", "Mushroom_type0_2.fbx", "Mushroom_type0_3.fbx", "Mushroom_type0_4.fbx"},	//Purple
		{"Mushroom_type1_0.fbx", "Mushroom_type1_1.fbx", "Mushroom_type1_2.fbx", "Mushroom_type1_3.fbx", "Mushroom_type1_4.fbx"},	//Pink
		{"Mushroom_type2_0.fbx", "Mushroom_type2_1.fbx", "Mushroom_type2_2.fbx", "Mushroom_type2_3.fbx", "Mushroom_type2_4.fbx"},	//Red
		{"Mushroom_type3_0.fbx", "Mushroom_type3_1.fbx", "Mushroom_type3_2.fbx", "Mushroom_type3_3.fbx", "Mushroom_type3_4.fbx"},	//Orange
		{"Mushroom_type4_0.fbx", "Mushroom_type4_1.fbx", "Mushroom_type4_2.fbx", "Mushroom_type4_3.fbx", "Mushroom_type4_4.fbx"},	//Yellow
		{"Mushroom_type5_0.fbx", "Mushroom_type5_1.fbx", "Mushroom_type5_2.fbx", "Mushroom_type5_3.fbx", "Mushroom_type5_4.fbx"},	//Green
		{"Mushroom_type6_0.fbx", "Mushroom_type6_1.fbx", "Mushroom_type6_2.fbx", "Mushroom_type6_3.fbx", "Mushroom_type6_4.fbx"},	//Cyan
		{"Mushroom_type7_0.fbx", "Mushroom_type7_1.fbx", "Mushroom_type7_2.fbx", "Mushroom_type7_3.fbx", "Mushroom_type7_4.fbx"},	//Blue
		//{"mush_0_0.fbx","mush_0_1.fbx","mush_0_2.fbx"},
		//{"mush_1_0.fbx","mush_1_1.fbx","mush_1_2.fbx"},
		//{"mossyRock_0.fbx","mossyRock_1.fbx","mossyRock_2.fbx","mossyRock_3.fbx","mossyRock_4.fbx",},
		//{"stalagtite_0.fbx","stalagtite_1.fbx","stalagtite_2.fbx",},
	},
	{	// WALL
		//{"root_0.fbx","root_1.fbx","root_2.fbx","root_3.fbx",}, 
		//{"wallMush_0_0.fbx","wallMush_0_1.fbx",},
		{"Mushroom_Wall_type0_0.fbx","Mushroom_Wall_type0_1.fbx",}, //Purple
		{"Mushroom_Wall_type1_0.fbx","Mushroom_Wall_type1_1.fbx",},	//Pink
		{"Mushroom_Wall_type2_0.fbx","Mushroom_Wall_type2_1.fbx",},	//Red
		{"Mushroom_Wall_type3_0.fbx","Mushroom_Wall_type3_1.fbx",},	//Orange
		{"Mushroom_Wall_type4_0.fbx","Mushroom_Wall_type4_1.fbx",},	//Yellow
		{"Mushroom_Wall_type5_0.fbx","Mushroom_Wall_type5_1.fbx",},	//Green
		{"Mushroom_Wall_type6_0.fbx","Mushroom_Wall_type6_1.fbx"},	//Cyan
		{"Mushroom_Wall_type7_0.fbx","Mushroom_Wall_type7_1.fbx"},	//Blue
	},
	{	// CEILING
		//{"stalagtite_0.fbx","stalagtite_1.fbx","stalagtite_2.fbx",},
		{"hangplant_0.fbx", "hangplant_1.fbx",},
		//{"root_ceil_0.fbx","root_ceil_1.fbx",},


	}
};
const std::vector<std::string> DecorationPlacer::s_decorationObjectSoundEntities[3] = {
	{	//FLOOR
		"destroyShroom", // mush_0
		"destroyShroom", // mush_1
		"destroyShroom", // mush_2
		"destroyShroom", // mush_3
		"destroyShroom", // mush_4
		"destroyShroom", // mush_5
		"destroyShroom", // mush_6
		"destroyShroom", // mush_7
	},
	{	//WALL
		"destroyShroom",	// wallMush_0
		"destroyShroom",	// wallMush_1
		"destroyShroom",	// wallMush_2
		"destroyShroom",	// wallMush_3
		"destroyShroom",	// wallMush_4
		"destroyShroom",	// wallMush_5
		"destroyShroom",	// wallMush_6
		"destroyShroom"		// wallMush_7
	},
	{	//CEILING
		"destroyPlant" // hangplant
	}
};

std::string DecorationPlacer::setColorBySimilarity(PlaceCategory type, float3 color) {
	float hue = rgb2hsv(color).x;

	auto mostSimilar = [hue](float3 colorFromArray)
		{
			float hueFromArray = rgb2hsv(colorFromArray).x;
			return min(360.0f - abs(hue - hueFromArray), abs(hue - hueFromArray));
		};

	float mostSimilarValue = 99;
	float mostSimilarIndex = 99;
	int size = (int)DecorationObject::s_decorationColors.size();
	//We only want to compare every 3 colors as the rest are complimentary
	for (int i = 0; i < DecorationObject::s_decorationColors.size(); i += 1)
	{
		float hueFromArray = rgb2hsv(DecorationObject::s_decorationColors.at(i)).x;
		float similarity = abs(hue - hueFromArray);
		if (similarity < mostSimilarValue)
		{
			mostSimilarValue = similarity;
			mostSimilarIndex = (float)i;
		}
	}

	return setColorByIndex(type, mostSimilarIndex);
}

std::string DecorationPlacer::setColorByIndex(PlaceCategory type, int colorIndex) {
	std::string modelName = "cube.fbx";
	if (type == PlaceCategory::FLOOR) {
		int random = rand() % 5;
		modelName = s_decorationObjectNames->at(PlaceCategory::FLOOR).at(colorIndex).at(random);
	}
	else if (type == PlaceCategory::WALL) {
		int random = rand() % 2;
		modelName = s_decorationObjectNames->at(PlaceCategory::WALL).at(colorIndex).at(random);
	}
	else if (type == PlaceCategory::CEILING) {
		int random = rand() % 2;
		modelName = s_decorationObjectNames->at(PlaceCategory::CEILING).at(colorIndex).at(random);
	}

	/*
	int top = colorIndex;
	int bottom = colorIndex + 1;
	int shine = colorIndex + 2;
	//colorIndex -= colorIndex % 2; // round to even
	setColor(s_mineralColors.at(top), s_mineralColors.at(bottom), s_mineralColors.at(shine));
	*/

	return modelName;
}

std::vector<DecorationObject::InitParams> DecorationPlacer::placeDecorObjects(MarchingCubeHandler& mc, int nrOfObjects)
{
	std::vector<DecorationObject::InitParams> decorationsParams;
	decorationsParams.reserve(nrOfObjects);

	// find placements from mc structurepoints
	const std::vector<CaveCarver::StructurePoint> structurePoints = mc.getStructurePoints();

	//float minDotVal, maxDotVal;
	float dotLessIsCeil = -0.6f;
	float dotGreaterIsFloor = 0.6f;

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

			if (mc.raycast(clusterPos, rayDir, rayDist, intersectPos, intersectNormal))
			{
				DecorationObject::InitParams decorationParams;
				random = rand();
				decorationParams.transform.setPosition(intersectPos);
				decorationParams.transform.turnTopTo(intersectNormal);
				decorationParams.transform.rescale(RandomFloat(0.8f, 2.0f));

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

				decorationParams.modelName = modelName;
				decorationParams.soundEntityName = soundEntityName;


				/* ugly temp hard coding incoming */
				// wall shrooms
				if (modelName.find("Mushroom_Wall") != std::string::npos)
				{
					// goal: turn forward to up without shifting top.

					decorationParams.transform.turnForwardTo(intersectNormal);

					float3 projectionOffset = intersectNormal * intersectNormal.Dot(-float3::Up);
					float3 projection = float3::Up + projectionOffset;
					decorationParams.transform.turnTopTo(projection);
					projection = float3::Lerp(projection, float3::Up, 0.5f);
					decorationParams.transform.turnTopTo(projection);
				}
				// stalagtites and stalagmites
				else if (modelName.find("stalagtite") != std::string::npos || modelName.find("stalagmite") != std::string::npos)
				{
					// project float3:Up on normal					
					float3 projection = float3::Up * intersectNormal.Dot(float3::Up);
					decorationParams.transform.turnTopTo(projection);
					decorationParams.transform.rotateByAxis(float3::Up, (float)random);
				}
				// hangplant
				else if (modelName.find("hangplant") != std::string::npos)
				{
					decorationParams.transform.turnTopTo(intersectNormal);
					decorationParams.transform.rotateByAxis(intersectNormal, RandomFloat(0, DirectX::XM_2PI));
				}

				decorationsParams.push_back(decorationParams);
				placedObjs++;
			}
			else
				failedAttempts++;
		}
	}
	if (failedAttempts >= maxAttempts) {
		LOG_WARNING("Failed placing all decorative objects!")
	}
	return decorationsParams;
}