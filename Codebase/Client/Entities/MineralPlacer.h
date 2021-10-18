#pragma once
#include "SimpleTypes.h"
#include "CaveCarver.h"
//forward declaration
class DrawableMesh;

class MineralPlacer
{
private:
	static vec3D<float> getRandomMap(int dataSize, float amplitudes[]);
	static vec3D<float> getFiltered(vec3D<float>& low, vec3D<float>& high);

	static void addCavePoints(vec3D<float>& data, const std::vector<CaveCarver::StructurePoint>& points, float mapScale, int nrOfPointsToUse);
	static void drawDebug(vec3D<float>& vec, float3 pos, float3 sizes, float3 color);

	static void placeObjectsFromData(MarchingCubeHandler& mc, int nrOfObjects, std::vector<DrawableMesh>& outObjects, vec3D<float>& data);

public:
	// For release. Uses constant values. This one will be used when we have the balances values done. Is called once.
	static void placeMinerals(MarchingCubeHandler& mc, int nrOfObjects, std::vector<DrawableMesh>& outObjects);		

	// Only for development. Values can be shifted and placement can be reseeded with imgui. Needs to be called repeatedly like an update.
	// Warning: clears outObjects
	static void placeMineralsWithImgui(MarchingCubeHandler& mc, int nrOfObjects, std::vector<DrawableMesh>& outObjects);	
};

/*
todo: använd terrängdatan för att lägga till punkter i terrängen. 
todo: Använd vec3D combo för att placera ut objekt
todo: flytta objekt i luften. ex random raycast för placering på terräng.

*/