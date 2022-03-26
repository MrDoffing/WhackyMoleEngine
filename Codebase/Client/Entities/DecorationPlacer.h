#pragma once

// forward declaration
class MarchingCubeHandler;
class DecorationObject;

class DecorationPlacer
{
private:
	const static std::vector<std::vector<std::string>> s_decorationObjectNames[3];	// all decoration object names, grouped in clusters


public:
	enum PlaceCategory{FLOOR, WALL, CEILING};

	void placeDecorObjects(MarchingCubeHandler* mc, int nrOfObjects, std::vector<std::shared_ptr<DecorationObject>>& outObjects, PlaceCategory category);
};

