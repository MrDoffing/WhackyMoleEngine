#pragma once
#include "Drawable.h"
#include "PipelineState.h"
#include "CullingTrees.h"
#include "SimpleTypes.h"
#include "MeshRepository.h"
#include "TextureRepository.h"
#include "Graphics.h"
#include "MCVoxel.h"

class Physics;
#define NR_DIGGHOLES 60	// Must be same or greater than in Terrain.hlsli
struct VoronoiPoint {
	float3 pos;
	float3 color;
};

struct TerrainColor
{
	float4 diggHoles[NR_DIGGHOLES]{ float4{} };
	float mapHeight = 0.f;
	float maxLayers = 0.f;
	float detailSetting = 0.f;    // 1: on, 0: off.
	float coloringSetting = 0.f;  // temp debug
	float4 displaceSpheres[20]{ float4{} }; // players and bombs. xyz: pos, w: size

	//float padding;
};

class MarchingCube : public DrawableObject
{
	struct VertexData {
		float3 position;
		float3 normal;
	};
	struct MaterialData {
		float3 color;
		float roughness = 0.f;
		float metallicness = 0.f;
		std::array<float, (int)VoxelSubType::LENGTH> voxelComponents = { 0 };
	};

	/* Set of vertices that forms a triangle */
	struct Triangle {
		VertexData points[3];
		/* returns the plane normal of the triangle */
		float3 calcFlatNormal() const {
			float3 normal = (points[1].position - points[0].position).Cross(points[2].position - points[0].position);
			normal.Normalize();
			return normal;
		}
	};

private:
	// Terrain data
	static std::shared_ptr<MCVoxel[]> s_terrainData;	// Basicly a 3D texture. This is a reference to the one in the handler
	int m_sizeX;	// How many data cells this marching cube uses
	int m_sizeY;
	int m_sizeZ;

	// Marching stuff
	float m_surfaceValue;		// At what density value a surface will be rendered
	float m_destroyValue;		// Set value to this after when destroyed

	// Graphics
	std::shared_ptr< PipelineInstance> m_pipelineInstance_terrain = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_MarchingCubes);
	std::shared_ptr< PipelineInstance> m_pipelineInstance_mineral = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_MarchingCubesMineral);
	std::shared_ptr< PipelineInstance> m_pipelineInstance_shadow = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_MarchingCubes);
	std::shared_ptr< PipelineInstance> m_pipelineInstance_scanning = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_MarchingCubeScanning);
	std::shared_ptr< PipelineInstance> m_pipelineInstance_moss = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_MarchingCubesMoss);
	bool m_drawScanner = false;

	VertexBuffer<VertexData> m_vertexBuffer;
	VertexBuffer<VertexData> m_vertexBuffer_mineral; // only contains vertices with mineral material
	VertexBuffer<MaterialData> m_materialBuffer;

	Resource<Texture> m_tex_crystalNormalMap = TextureRepository::getInstance()->get("Crystal_normal_map.png", true);

	Octree<Triangle> m_octreeMesh;

	// Handling stuff
	int3 m_startDataPos;
	static int s_nrCubes;

	bool m_simulationActive;
	physx::PxRigidDynamic* m_actor;

	std::vector<VoronoiPoint>* m_voronoiPointsPtr = nullptr;

private:
	MCVoxel getTerrainPixel(int x, int y, int z) const;
	//float sampleTerrain(float x, float y, float z) const;// interpolates values. More explensive but should get smoother diagonals

	float3 translateWorldToDataSpace(float3 worldPos);	// doesn't work right now as it doesn't account for the handler's transform.

	void singleMarchCube(int x, int y, int z);

	void fillOctree(const std::vector<VertexData>& vertices);

	void fillPipelineInstances();
	// override parents
	void _draw(const float4x4& matrix) override;
	std::vector<std::shared_ptr<PipelineInstanceBase>> _getShadowInstances(const float4x4 matrix) override;

	void calcDirtMaterial(float3 tri, float3 normal, float3& outColor, float& outRoughness, float& metallicness);
	void calcDirtH1Material(float3 tri, float3 normal, float3& outColor, float& outRoughness, float& metallicness);
	void calcDirtH2Material(float3 tri, float3 normal, float3& outColor, float& outRoughness, float& metallicness);
	void calcDirtH3Material(float3 tri, float3 normal, float3& outColor, float& outRoughness, float& metallicness);
	void calcDirtH4Material(float3 tri, float3 normal, float3& outColor, float& outRoughness, float& metallicness);
	void calcBedrockMaterial(float3 tri, float3 normal, float3& outColor, float& outRoughness, float& metallicness);
	void calcMineralMaterial(float3 tri, float3 normal, float3& outColor, float& outRoughness, float& metallicness);
	void calcFoamMaterial(float3 tri, float3 normal, float3& outColor, float& outRoughness);

public:
	MarchingCube();
	~MarchingCube();

	void setVoronoiPoints(std::vector<VoronoiPoint>* points) { m_voronoiPointsPtr = points; }

	// mesh generation
	void runMarchingCubes(Physics& physics, const float4x4& matrix, const float3& scale);
	void runMarchingCubes();
	// handle stuff
	void setStartDataPos(int3 pos);
	static void setTerrainData(std::shared_ptr<MCVoxel[]> data);
	static void setNrCubes(int nr);
	void setDataSizes(int x, int y, int z);
	void setDataSizes(int3 sizes);
	void setScannerState(bool state);
	void bindColorBuffer(ConstantBuffer<TerrainColor>& cbuffer);


	std::vector<float3> getVertexPositions();
	int getTriangleDataSize();
	void setPhysicsActive(bool active);
	// override parents
	DirectX::BoundingBox getLocalBoundingBox() const override; // empty

	/*
	Returns true if ray collided with any triangles.
	Parameter 'distance' defines the ray length and will also be overwritten by the rays collision distance.
	Parameters 'intersectionPosition' and 'intersectionNormal' will be overwritten by the rays intersection point and normal of collision surface.
	*/
	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal, size_t& tests);
};

// TODO: Rewrite singleMarchingCube to use float coordinates + scale as input. 