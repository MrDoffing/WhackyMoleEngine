#include "pch.h"
#include "MineralPlacer.h"
#include "Graphics.h"
//#include "DrawableMesh.h"
#include "MarchingCubeHandler.h"
#include "Physics.h"

const std::vector<std::vector<std::string>> MineralPlacer::s_mineralSets = {
		   {"Mineral_type0_0.fbx","Mineral_type0_1.fbx", "Mineral_type0_2.fbx"},
		   {"Mineral_type1_0.fbx","Mineral_type1_1.fbx", "Mineral_type1_2.fbx"},
		   {"Mineral_type2_0.fbx","Mineral_type2_1.fbx", "Mineral_type2_2.fbx"},
		   {"Mineral_type3_0.fbx","Mineral_type3_1.fbx", "Mineral_type3_2.fbx"}
};
const std::vector<std::string> MineralPlacer::s_mineralParticles = {
	   "Mineral_type0_particle.fbx",
	   "Mineral_type1_particle.fbx",
	   "Mineral_type2_particle.fbx",
	   "Mineral_type3_particle.fbx"
};
const std::vector<float3> MineralPlacer::s_colors = {
	// Pink
	float3(0.76f, 0.14f, 0.33f),
	float3(0.94f, 0.31f, 0.47f),

	// Purple
	float3(0.56f, 0.37f, 0.66f),
	float3(0.66f, 0.52f, 0.95f),

	// Blue
	float3(0.30f, 0.61f, 0.90f),
	float3(0.56f, 0.83f, 1.00f),

	// Cyan
	float3(0.04f, 0.69f, 0.61f),
	float3(0.19f, 0.88f, 0.73f),

	// Green
	float3(0.57f, 0.86f, 0.41f),
	float3(0.80f, 0.87f, 0.42f),

	// Red 
	float3(0.68f, 0.14f, 0.20f),
	float3(0.91f, 0.23f, 0.23f),

	////Orange
	float3(0.98f, 0.42f, 0.11f),
	float3(0.98f, 0.76f, 0.17f),

	//White
	float3(1.00f, 1.00f, 1.00f),
};

vec3D<float> takeAverage(vec3D<float>& map)
{
	int3 sizes = getVec3DSizes(map);
	int3 copySizes = sizes - 1;
	vec3D<float> copy = makeVec3D<float>(copySizes, 0);
	for (size_t x = 0; x < sizes.x; x++)
	{
		for (size_t y = 0; y < sizes.y; y++)
		{
			for (size_t z = 0; z < sizes.z; z++)
			{
				copy[x][y][z] = map[x][y][z] * 3 + map[x + 1][y][z] + map[x][y + 1][z] + map[x][y][z + 1] + map[x + 1][y + 1][z] + map[x + 1][y][z + 1] + map[x][y + 1][z + 1] + map[x + 1][y + 1][z + 1] * 0.5f;
				copy[x][y][z] /= 9.5f;
			}
		}
	}
	return copy;
}

void function1(vec3D<float>& map)
{
	int3 sizes = getVec3DSizes(map);
	for (size_t x = 0; x < sizes.x; x++)
	{
		for (size_t y = 0; y < sizes.y; y++)
		{
			for (size_t z = 0; z < sizes.z; z++)
			{
				// manipulate value
				float val = map[x][y][z];
				float mod = fmodf(val, 1);
				val = val - sinf(mod * 3.14f);

				map[x][y][z] = val;
			}
		}
	}
}

vec3D<float> noise(float freq, int size)
{
	vec3D<float> map = makeVec3D<float>(size, 0);
	float stepSize = 0.01f;
	float phaseX = RandomFloat(0, 2 * (float)M_PI);
	float phaseY = RandomFloat(0, 2 * (float)M_PI);
	float phaseZ = RandomFloat(0, 2 * (float)M_PI);
	for (size_t x = 0; x < size; x++)
	{
		for (size_t y = 0; y < size; y++)
		{
			for (size_t z = 0; z < size; z++)
			{
				map[x][y][z] = sinf(2 * (float)M_PI * freq * (x) / size + phaseX);
				map[x][y][z] += sinf(2 * (float)M_PI * freq * (y) / size + phaseY);
				map[x][y][z] += sinf(2 * (float)M_PI * freq * (z) / size + phaseZ);
				map[x][y][z] *= 0.33f;
				map[x][y][z] = abs(map[x][y][z]);
			}
		}
	}
	return map;
}

vec3D<float> randomNoise(float freq, int size)
{
	vec3D<float> map = makeVec3D<float>(size, 0);
	float stepSize = 0.01f;
	float phase = RandomFloat(0, 2 * (float)M_PI);
	for (size_t x = 0; x < size; x++)
	{
		for (size_t y = 0; y < size; y++)
		{
			for (size_t z = 0; z < size; z++)
			{
				map[x][y][z] = RandomFloat(0, 1);
			}
		}
	}
	return map;
}

vec3D<float> weightedSum(std::vector<vec3D<float>> maps, float amplitudes[], int size)
{
	vec3D<float> map = makeVec3D<float>(size, 0);
	for (size_t x = 0; x < size; x++)
	{
		for (size_t y = 0; y < size; y++)
		{
			for (size_t z = 0; z < size; z++)
			{
				float sum = 0;
				for (size_t i = 0; i < maps.size(); i++)
				{
					sum += maps[i][x][y][z] * amplitudes[i];
				}
				map[x][y][z] = sum;
			}
		}
	}
	return map;
}


vec3D<float> MineralPlacer::getRandomMap(int dataSize, float amplitudes[])
{
	const int nr = 6;
	float frequencies[] = { 1, 2, 4, 8, 16, 32 };
	//float amplitudes[] = { 1.0,0.7,0.5,0.3,0.2,0.1 };
	std::vector<vec3D<float>> maps;
	maps.resize(nr);
	for (size_t i = 0; i < nr; i++)
	{
		maps[i] = noise(frequencies[i], dataSize);
	}

	vec3D<float> map = weightedSum(maps, amplitudes, dataSize);

	return map;
}

vec3D<float> MineralPlacer::getFiltered(vec3D<float>& low, vec3D<float>& high)
{
	int size = getVec3DSizes(low).x;
	vec3D<float> combo = makeVec3D<float>(size, 0);

	for (size_t x = 0; x < size; x++)
	{
		for (size_t y = 0; y < size; y++)
		{
			for (size_t z = 0; z < size; z++)
			{
				float val1 = low[x][y][z];
				float val2 = high[x][y][z];
				float limit = 0.5f;
				if (val1 > limit && val2 > limit)
					combo[x][y][z] = val1;
				else
					combo[x][y][z] = 0;
			}
		}
	}

	return combo;
}

void MineralPlacer::addCavePoints(vec3D<float>& data, const std::vector<CaveCarver::StructurePoint>& points, float mapScale, int nrOfPointsToUse)
{
	std::vector<int> indices;
	int size = (int)points.size();
	nrOfPointsToUse = min(nrOfPointsToUse, size);

	// extract number of non-same indices
	for (size_t count = 0; count < nrOfPointsToUse;)
	{
		int random = rand() % size;
		// if not in vector
		if (std::find(indices.begin(), indices.end(), random) == indices.end())
		{
			indices.push_back(random);
			++count;
		}
	}

	// add to data. Similarly to destroySphere in MarchingCubeHandler. 
	float invVoxelLength = data[0].size() / mapScale;
	for (size_t i = 0; i < nrOfPointsToUse; i++)
	{
		// Translate to data units
		float3 pos = points[indices[i]].pos * invVoxelLength;
		float radius = points[indices[i]].radius * invVoxelLength;

		// add points to vec3D
		for (int iz = (int)max(0, floorf(pos.z - radius)); iz < (int)min(ceilf(pos.z + radius), size - 1); iz++)
		{
			for (int iy = (int)max(0, floorf(pos.y - radius)); iy < (int)min(ceilf(pos.y + radius), size - 1); iy++)
			{
				for (int ix = (int)max(0, floorf(pos.x - radius)); ix < (int)min(ceilf(pos.x + radius), size - 1); ix++)
				{
					float length = (pos - float3((float)ix, (float)iy, (float)iz)).Length();
					if (length < radius)
						data[ix][iy][iz] = 1;
				}
			}
		}
	}
}


void MineralPlacer::drawDebug(vec3D<float>& vec, float3 pos, float3 sizes, float3 color)
{
	/*float3 vecSizes((float)vec.size(), (float)vec[0].size(), (float)vec[0][0].size());
	float3 cubeDist = sizes / vecSizes;
	float3 offset;
	DirectX::BoundingBox box;
	for (size_t x = 0; x < vecSizes.x; x++)
	{
		for (size_t y = 0; y < vecSizes.y; y++)
		{
			for (size_t z = 0; z < vecSizes.z; z++)
			{
				float val = vec[x][y][z];
				offset = float3((float)x, (float)y, (float)z) * cubeDist;
				box.Center = pos + offset;
				box.Extents = float3(1, 1, 1) * 0.13f * val;
				float mod = fmodf(val, 1);
				if (val > 0.5)
					Graphics::getInstance()->debugDraw_model("cube.fbx", box.Center, float3::Zero, float3::One * 0.25f * val, color * val);
			}
		}
	}*/
}

void MineralPlacer::placeObjectsFromData(MarchingCubeHandler& mc, int nrOfObjects, std::vector<std::shared_ptr<Mineral>>& outObjects, vec3D<float>& data)
{
	//std::vector<Mineral> objects(nrOfObjects);
	std::vector<float3> possibleLocations;
	float4x4 mcMat = mc.getMatrix();

	// find all possible placement locations
	float3 dataSizes((float)data.size(), (float)data[0].size(), (float)data[0][0].size());
	float limit = 0.5f;
	for (size_t x = 0; x < dataSizes.x; x++)
	{
		for (size_t y = 0; y < dataSizes.y; y++)
		{
			for (size_t z = 0; z < dataSizes.z; z++)
			{
				if (data[x][y][z] > limit)
				{
					float3 pos = float3((float)x, (float)y, (float)z);
					pos = pos / dataSizes;
					pos = float3::Transform(pos, mcMat);

					possibleLocations.push_back(pos);
				}
			}
		}
	}

	int nrOfSets = (int)s_mineralSets.size();
	std::string name;

	int random;
	int index;
	int colorIndex;
	float3 pos;
	int mineralsPerPos = 3;
	// Distribute minerals
	for (size_t i = 0; i < nrOfObjects; i++)
	{
		if (!possibleLocations.empty())
		{
			if (i % mineralsPerPos == 0)
			{
				random = rand();
				index = random % possibleLocations.size();
				colorIndex = random % s_colors.size();
				pos = possibleLocations[index];
				possibleLocations.erase(possibleLocations.begin() + index);
				mineralsPerPos = (int)floorf(RandomFloat(2, 4));
			}
			outObjects[i]->setModelDestructionSteps(s_mineralSets[random % nrOfSets]);
			outObjects[i]->setParticleMesh(s_mineralParticles[random % nrOfSets]);
			outObjects[i]->setColor(s_colors[colorIndex]);
			if (mc.isInGround(pos))
			{
				mc.destroySphere(pos, 0.6f);
			}

			outObjects[i]->setPosition(pos);
		}
		else
		{
			outObjects[i]->markForDeletion();
		}
	}
	mc.runQueuedMarchingCubes(*Physics::get());

	// Set minerals on cave
	for (size_t i = 0; i < nrOfObjects; i++)
	{
		float dist = 10;
		float3 intersectPosition, intersectNormal;
		float3 rayDir = float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1));
		rayDir.Normalize();
		float3 placePos;
		random = rand();
		if (mc.raycast(outObjects[i]->getPosition(), rayDir, dist, intersectPosition, intersectNormal))
		{
			placePos = intersectPosition;

			outObjects[i]->lookTo(intersectNormal);
			outObjects[i]->rotateByAxis(float3(0, 0, 1), (float)random);
			outObjects[i]->setPosition(placePos);

			outObjects[i]->setScale(float3(1.f));
			outObjects[i]->setHitbox();
			outObjects[i]->initLight();
		}
	}
}

void MineralPlacer::placeMinerals(MarchingCubeHandler& mc, int nrOfObjects, std::vector<std::shared_ptr<Mineral>>& outObjects)
{
	float amplitudesLow[] = { 0.14f, 0.19f, 0.4f, 0.15f, 0.0f, 0.04f };
	float amplitudesHigh[] = { 0.03f, 0.04f, 0.0f, 0.27f, 0.4f, 0.15f };

	vec3D<float> vecLow;
	vec3D<float> vecHigh;
	vec3D<float> vecCombo;
	int dataSize = 50;
	int pointsToUse = (int)(0.55 * mc.getStructurePoints().size());
	vecLow = MineralPlacer::getRandomMap(dataSize, amplitudesLow);
	MineralPlacer::addCavePoints(vecLow, mc.getStructurePoints(), mc.getScale().x, pointsToUse);
	vecHigh = MineralPlacer::getRandomMap(dataSize, amplitudesHigh);
	vecCombo = MineralPlacer::getFiltered(vecLow, vecHigh);

	MineralPlacer::placeObjectsFromData(mc, nrOfObjects, outObjects, vecCombo);
}

void MineralPlacer::placeHotspot(MarchingCubeHandler& mc, std::vector<std::shared_ptr<Mineral>>& outObjects)
{
	int nrof = (int)outObjects.size();

	// Find place in ground
	// todo: more thorough search for a point more away from terrain than others
	float3 pos;
	float3 mapScale = mc.getScale();
	int nrKernels = 16;
	std::vector<float3> testKernels(nrKernels);
	for (size_t i = 0; i < nrKernels; i++)
	{
		testKernels[i] = float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1));
		float scale = float(i) / nrKernels;
		scale = Lerp(0.1f, 3.f, scale);
		testKernels[i] *= scale;
	}

	float3 bestPos = pos;

	for (size_t iLimit = 0, maxKernelsInGround = 0; iLimit < 100; iLimit++)
	{
		pos = float3(RandomFloat(0.1f, 0.9f), RandomFloat(0.1f, 0.7f), RandomFloat(0.1f, 0.9f)) * mapScale;

		int kernelsInGround = 0;

		for (size_t i = 0; i < nrKernels; i++)
		{
			if (mc.isInGround(pos + testKernels[i]))
				kernelsInGround++;
		}

		if (kernelsInGround > maxKernelsInGround)
		{
			maxKernelsInGround = kernelsInGround;
			bestPos = pos;
		}
	}

	// Destroy area
	mc.destroySphere(bestPos, 1.5f);
	mc.runQueuedMarchingCubes(*Physics::get());
	int random;
	int colorIndex;
	int mineralsPerPos = 3;
	int nrOfSets = (int)s_mineralSets.size();
	// place minerals
	for (size_t i = 0; i < nrof; i++)
	{
		if (i % mineralsPerPos == 0)
		{
			random = rand();
			colorIndex = random % s_colors.size();
			mineralsPerPos = (int)floorf(RandomFloat(2, 4));

		}
		outObjects[i]->setModelDestructionSteps(s_mineralSets[random % nrOfSets]);
		outObjects[i]->setParticleMesh(s_mineralParticles[random % nrOfSets]);
		outObjects[i]->setColor(s_colors[colorIndex]);
		outObjects[i]->setScale(float3(1.f));
	}
	// scale hotspot
	outObjects[0]->setScale(float3(3.f));

	if (mc.isInGround(bestPos))
	{
		mc.destroySphere(bestPos, 0.8f);
	}

	// Set minerals on cave
	bool first = true;
	for (size_t i = 0; i < nrof; i++)
	{
		float dist = 10;
		float3 intersectPosition, intersectNormal;
		float3 rayDir = float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1));
		if (first)
		{
			rayDir = float3(RandomFloat(-1, 1), RandomFloat(-1, -0.5), RandomFloat(-1, 1));
			first = false;
		}
		rayDir.Normalize();
		float3 placePos;
		random = rand();
		if (mc.raycast(bestPos, rayDir, dist, intersectPosition, intersectNormal))
		{
			placePos = intersectPosition;

			outObjects[i]->lookTo(intersectNormal);
			outObjects[i]->rotateByAxis(float3(0, 0, 1), (float)random);
			outObjects[i]->setPosition(placePos);

			outObjects[i]->setHitbox();
			outObjects[i]->initLight();
		}
	}
}

void MineralPlacer::placeMineralsWithImgui(MarchingCubeHandler& mc, int nrOfObjects, std::vector<std::shared_ptr<Mineral>>& outObjects)
{
	// Random visualizer
	int size = 50;
	static float amplitudesLow[] = { 0.14f, 0.19f, 0.4f, 0.15f, 0.0f, 0.04f };
	static float amplitudesHigh[] = { 0.03f, 0.04f, 0.0f, 0.27f, 0.4f, 0.15f };
	static vec3D<float> vecLow;
	static vec3D<float> vecHigh;
	static vec3D<float> vecCombo;
	int nr = 6;
	static bool checks[3] = { false, false, false };

	//Another window for graphs
	if (ImGui::Begin("Random weights"))
	{
		ImGui::Text("Low frequences");
		for (size_t i = 0; i < nr; i++)
		{
			ImGui::SetNextItemWidth(150);
			ImGui::SliderFloat(("WeightLow: " + std::to_string(i)).c_str(), &amplitudesLow[i], 0, 1, "%.002f s");
		}
		ImGui::Text("High frequences");

		for (size_t i = 0; i < nr; i++)
		{
			ImGui::SetNextItemWidth(150);
			ImGui::SliderFloat(("WeightHigh: " + std::to_string(i)).c_str(), &amplitudesHigh[i], 0, 1, "%.002f s");
		}
		ImGui::Checkbox("show low freq", &checks[0]);
		ImGui::Checkbox("show high freq", &checks[1]);
		ImGui::Checkbox("show spawn", &checks[2]);
		static bool firstTime = true;
		if (ImGui::Button("Reset seed") || firstTime)
		{
			vecLow = MineralPlacer::getRandomMap(size, amplitudesLow);
			MineralPlacer::addCavePoints(vecLow, mc.getStructurePoints(), mc.getScale().x, 50);
			vecHigh = MineralPlacer::getRandomMap(size, amplitudesHigh);
			vecCombo = MineralPlacer::getFiltered(vecLow, vecHigh);
			outObjects.clear();
			MineralPlacer::placeObjectsFromData(mc, nrOfObjects, outObjects, vecCombo);
			firstTime = false;
		}
	}
	ImGui::End();
	if (checks[0])
		MineralPlacer::drawDebug(vecLow, mc.getPosition(), mc.getScale(), float3(1, 0, 0));
	if (checks[1])
		MineralPlacer::drawDebug(vecHigh, mc.getPosition(), mc.getScale(), float3(0, 1, 0));
	if (checks[2])
		MineralPlacer::drawDebug(vecCombo, mc.getPosition(), mc.getScale(), float3(0, 0, 1));

	// dumb fun
	//for (int i = 0; i < outObjects.size(); ++i)
	//{
	//	float rot = 0.05f * (i % 30) - 10;
	//	outObjects[i].rotateZ(0.05f);
	//}
}


//void placeMinerals(vector<shared_ptr<Minerals>>& minerals) {
//	
//	std::vector<vec3> possiblePosition = map::getMineralPositions(minerals.size());
//	int i = 0; 
//	foreach(mineral in minerals) {
//		randomizeMineral(mineral);
//		placeMineral(possiblePositions(i++));
//	}
//
//
//}


