#pragma once
#include "SimpleTypes.h"
#include "CaveCarver.h"
#include "Mineral.h"
#include "MineralHotspot.h"
//forward declaration

class Scene; // included in cpp

#define HOTSPOT_MINERAL_CAPACITY 20

class MineralPlacer
{
public:
	struct MineralInitializer {
		Transformation transform;
		size_t setIndex = 0;
		float damage = 0.f;
		float3 mineralColor;
		float3 lightColor;
	};

private:
	static vec3D<float> getRandomMap(int dataSize, float amplitudes[]);
	static vec3D<float> getFiltered(vec3D<float>& low, vec3D<float>& high);

	static void addCavePoints(vec3D<float>& data, const std::vector<CaveCarver::StructurePoint>& points, float mapScale, int nrOfPointsToUse);
	static void drawDebug(vec3D<float>& vec, float3 pos, float3 sizes, float3 color);

	static std::vector<MineralInitializer> placeObjectsFromData(MarchingCubeHandler& mc, int nrOfObjects, vec3D<float>& data);

public:
	// For release. Uses constant values. This one will be used when we have the balances values done. Is called once.
	static std::vector<MineralInitializer> placeMinerals(MarchingCubeHandler& mc, int nrOfObjects);

	// Function fills outobjects with minerals. First one is hotspot
	static MineralHotspot* placeHotspot(Scene& scene);

	// Only for development. Values can be shifted and placement can be reseeded with imgui. Needs to be called repeatedly like an update.
	// Warning: clears outObjects
	// Note: Doesnt work anymore. Needs to be updated.
	//static void placeMineralsWithImgui(MarchingCubeHandler& mc, int nrOfObjects, std::vector<Mineral*>& outObjects);
};

