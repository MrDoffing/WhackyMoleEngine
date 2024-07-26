#pragma once
#include "DecorationObject.h"

// forward declaration
class MarchingCubeHandler;

class DecorationPlacer
{
private:
	const static std::vector<std::vector<std::string>> s_decorationObjectNames[3];	// all decoration object names, grouped in clusters
	const static std::vector<std::string> s_decorationObjectSoundEntities[3];


public:
	enum PlaceCategory{FLOOR, WALL, CEILING};

	static void placeDecorObjects(MarchingCubeHandler* mc, int nrOfObjects, std::vector<std::shared_ptr<DecorationObject>>& outObjects);
};

