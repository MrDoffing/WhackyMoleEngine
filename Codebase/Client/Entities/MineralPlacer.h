#pragma once
#include "SimpleTypes.h"
#include "CaveCarver.h"
#include "Mineral.h"
//forward declaration

class MineralPlacer
{
private:
	const static std::vector<std::vector<std::string>> s_mineralSets;
	const static std::vector<std::string> s_mineralParticles;
public:
	const static std::vector<float3> s_colors;	// Minerals take a random color form here. Fill with suitable colors


private:
	static vec3D<float> getRandomMap(int dataSize, float amplitudes[]);
	static vec3D<float> getFiltered(vec3D<float>& low, vec3D<float>& high);

	static void addCavePoints(vec3D<float>& data, const std::vector<CaveCarver::StructurePoint>& points, float mapScale, int nrOfPointsToUse);
	static void drawDebug(vec3D<float>& vec, float3 pos, float3 sizes, float3 color);

	static void placeObjectsFromData(MarchingCubeHandler& mc, int nrOfObjects, std::vector<std::shared_ptr<Mineral>>& outObjects, vec3D<float>& data);

public:
	// For release. Uses constant values. This one will be used when we have the balances values done. Is called once.
	static void placeMinerals(MarchingCubeHandler& mc, int nrOfObjects, std::vector<std::shared_ptr<Mineral>>& outObjects);

	// Function fills outobjects with minerals. First one is hotspot
	static void placeHotspot(MarchingCubeHandler& mc, std::vector<std::shared_ptr<Mineral>>& outObjects);

	// Only for development. Values can be shifted and placement can be reseeded with imgui. Needs to be called repeatedly like an update.
	// Warning: clears outObjects
	static void placeMineralsWithImgui(MarchingCubeHandler& mc, int nrOfObjects, std::vector<std::shared_ptr<Mineral>>& outObjects);
};

