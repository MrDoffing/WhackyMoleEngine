#pragma once
#include "SimpleTypes.h"
#include "CaveCarver.h"
class DrawableMesh;
/* The purpose of this class is to create the random field of values to base object placement with */

class MineralPlacer
{
private:

	//static void takeAverage(vec3D<float>& map);

public:
	static vec3D<float> getRandomMap(int dataSize, float amplitudes[]);
	static vec3D<float> getFiltered(vec3D<float>& low, vec3D<float>& high);
	
	static void addCavePoints(vec3D<float>& data, const std::vector<CaveCarver::StructurePoint>& points, float mapScale, int nrOfPointsToUse);

	static void drawDebug(vec3D<float>& vec, float3 pos, float3 sizes, float3 color);

	static void placeObjectsFromData(MarchingCubeHandler& mc, int nrOfObjects, std::vector<DrawableMesh>& outObjects, vec3D<float>& data);
	
};

/*
todo: använd terrängdatan för att lägga till punkter i terrängen. 
todo: Använd vec3D combo för att placera ut objekt
todo: flytta objekt i luften. ex random raycast för placering på terräng.

*/