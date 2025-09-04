#pragma once
#include "DecorationObject.h"

// forward declaration
class MarchingCubeHandler;

class DecorationPlacer
{
public:
	enum PlaceCategory { FLOOR, WALL, CEILING };
private:
	const static std::vector<std::vector<std::string>> s_decorationObjectNames[3];	// all decoration object names, grouped in clusters
	const static std::vector<std::string> s_decorationObjectSoundEntities[3];
	std::string setColorBySimilarity(PlaceCategory type, float3 color);
	std::string setColorByIndex(PlaceCategory type, int colorIndex);
public:
	static std::vector<DecorationObject::InitParams> placeDecorObjects(MarchingCubeHandler& mc, int nrOfObjects);
};

