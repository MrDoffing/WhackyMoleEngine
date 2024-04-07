#pragma once
#include "Drawable.h"
#include "PipelineState.h"
#include "CullingTrees.h"
#include "SimpleTypes.h"
#include "MeshRepository.h"
#include "TextureRepository.h"
#include "Graphics.h"

class Physics;

enum class VoxelSubType : UINT8 {
	Bedrock, // indestructable
	Dirt,
	Mineral,
	LENGTH
};
struct MCVoxel {
public:
	UINT8 mass; // sum of sub-components
	UINT8 components[(UINT8)VoxelSubType::LENGTH];
	UINT8 getComponent(VoxelSubType type) const { return components[(UINT8)type]; }
	void setComponent(VoxelSubType type, UINT8 value) { components[(UINT8)type] = value; }

public:
	void updateMassFromComponents() {
		UINT8 m = 0;
		for (size_t i = 0; i < (UINT8)VoxelSubType::LENGTH; i++) {
			UINT8 n = components[i];
			m = (n <= 255 - m ? m + n : 255); // dont overflow
		}
		mass = m;
	}
	static MCVoxel Fill(VoxelSubType type) {
		MCVoxel ret;
		ret.setComponent(type, 255);
		ret.updateMassFromComponents();
		return ret;
	}
	static MCVoxel Blend(const MCVoxel& v1, const MCVoxel& v2, float f) {
		MCVoxel ret;
		for (size_t i = 0; i < (UINT8)VoxelSubType::LENGTH; i++)
			ret.components[i] = Lerp<UINT8>(v1.components[i], v2.components[i], f);
		ret.updateMassFromComponents();
		return ret;
	}
	void setAndKeepProportions(UINT8 value) {
		if (mass != 0) {
			float modifier = (float)value / mass;
			for (size_t i = 0; i < (UINT8)VoxelSubType::LENGTH; i++)
				components[i] = Clamp<UINT8>((UINT8)round(components[i] * modifier), 0u, 255u);
		}
		else {
			// empty voxel gets filled by dirt
			components[(UINT8)VoxelSubType::Dirt] = value;
		}
		updateMassFromComponents();
	}
	void destroy(UINT8 value) {

		for (size_t i = 0; i < (UINT8)VoxelSubType::LENGTH; i++) {
			if (i != (UINT8)VoxelSubType::Bedrock) {
				UINT8 dmg = value / ((UINT8)VoxelSubType::LENGTH - 1); // damage per sub component
				components[i] = (dmg <= components[i] ? components[i] - dmg : 0); // subtract but dont go below zero
			}
		}
		updateMassFromComponents();
	}

	static const MCVoxel Empty;

	MCVoxel() {
		// Empty as default
		mass = 0;
		for (size_t i = 0; i < (UINT8)VoxelSubType::LENGTH; i++)
			components[i] = 0;
	}
};

struct VoronoiPoint {
	float3 pos;
	float3 color;
};

struct TerrainColor
{
	float4 colorFloor[4];
	float4 colorWall[4];
	float4 colorCeil[4];
	float2 colorLimits;
	float  terrainHightInverted = 0;
	float  padding = 0;
};

class MarchingCube : public DrawableObject
{
	struct VertexData {
		float3 position;
		float3 normal;
		float3 color;
		float roughness = 0.f;
		float metallicness = 0.f;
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
	std::shared_ptr< PipelineInstance> m_pipelineInstance_shadow = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_MarchingCubes);
	std::shared_ptr< PipelineInstance> m_pipelineInstance_scanning = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_MarchingCubeScanning);
	bool m_drawScanner = false;

	VertexBuffer<VertexData> m_vertexBuffer;

	Octree<Triangle> m_octreeMesh;

	// Handling stuff
	int3 m_startDataPos;
	static int s_nrCubes;

	bool m_simulationActive;
	physx::PxRigidDynamic* m_actor;

	std::vector<VoronoiPoint>* m_voronoiPointsPtr = nullptr;

	struct MineralCollection {
		std::string m_meshName;
		std::shared_ptr<Mesh> m_mesh;
		struct MineralInstance {
			struct ObjectBufferData
			{
				float4 cb_color;
				float4 cb_refractionSetting;
			};
			struct ModelMatrix
			{
				float4x4 matWorld, matInvTraWorld;
			};
			ConstantBuffer<ModelMatrix> m_cbuffer_matrix;
			std::shared_ptr<PipelineInstance> m_pipelineInstance;
			ConstantBuffer<ObjectBufferData> m_objectBuffer;
			std::shared_ptr<TextureResource> m_resource = TextureRepository::getInstance()->get("Crystal_normal_map.png");
			float4x4 m_matrix;
			float3 m_color;
			void init(std::shared_ptr<Mesh>& mesh) {
				m_cbuffer_matrix.init();
				m_objectBuffer.cb_refractionSetting = float4(0.2f, 0.f, 0.f, 0.f);
				m_objectBuffer.cb_color = float4(m_color.x, m_color.y, m_color.z, 1.f);
				m_objectBuffer.updateBuffer();
				m_pipelineInstance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_Mineral);
				m_pipelineInstance->setConstantBuffer(0, m_cbuffer_matrix, PipelineStage::Stage_Vertex);
				m_pipelineInstance->setConstantBuffer(2, m_objectBuffer, PipelineStage::Stage_Fragment);
				mesh->fillPipelineInstance(*m_pipelineInstance);
				m_pipelineInstance->setShaderResourceView(4, m_resource->m_texture.getSRV(), PipelineStage::Stage_Fragment);
			}
			void draw(const float4x4& matrix) {
				//float dist = float3::DistanceSquared(Graphics::getInstance()->getActiveCamera().getPosition(), getPosition());
				float4x4 mat = m_matrix * matrix;
				m_cbuffer_matrix.matWorld = mat.Transpose();
				m_cbuffer_matrix.matInvTraWorld = mat.Invert(); // double transposes negates each other
				m_cbuffer_matrix.updateBuffer();
				Graphics::getInstance()->pushPipelineInstance(m_pipelineInstance, 0, RenderingSection::RefractionRendering);
			}
		};
		std::vector<MineralInstance> m_instances;
		void add(float4x4 matrix, float3 color) {
			MineralInstance inst;
			inst.m_matrix = matrix;
			inst.m_color = color;
			inst.init(m_mesh);
			m_instances.push_back(inst);
		}
		void draw(const float4x4& matrix) {
			for (size_t i = 0; i < m_instances.size(); i++)
				m_instances[i].draw(matrix);
		}
		MineralCollection(std::string name = "") : m_meshName(name) {
			m_mesh = MeshRepository::getInstance()->get(m_meshName)->mesh;
		}
	};
	std::vector<MineralCollection> m_mineralCollections;
	void clearMineralCollections() {
		for (size_t i = 0; i < m_mineralCollections.size(); i++)
		{
			m_mineralCollections[i].m_instances.clear();
		}
	}
	void drawMineralCollections(const float4x4& matrix) {
		for (size_t i = 0; i < m_mineralCollections.size(); i++)
			m_mineralCollections[i].draw(matrix);
	}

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

	void calcDirtMaterial(float3 tri, float3 normal, float3& outColor, float& outRoughness);
	void calcBedrockMaterial(float3 tri, float3 normal, float3& outColor, float& outRoughness);
	void calcMineralMaterial(float3 tri, float3 normal, float3& outColor, float& outRoughness);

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
	void clearVertexData();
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