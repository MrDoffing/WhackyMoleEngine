#pragma once
#include "GameObject.h"
#include "PointLight.h"
#include "DrawableMesh.h"
#include "AudioController.h"
#include "TextureRepository.h"

#define NR_OF_MINERALS_PER_PLAYER 60

class Mineral : public GameObject
{
private:
	struct ObjectBufferData
	{
		float4 cb_color;
		float4 cb_refractionSettings;
	};

	float m_maxHealth = 30;
	float m_health = m_maxHealth;
	int m_mineralShardDropCount = 3;

	DrawableMesh m_mesh;
	std::vector<std::string> m_meshFrameNames;
	std::string m_particleMeshName;
	float3 m_color = float3(1.f);
	std::vector<std::string> m_soundNames = { "new_mineral_hit_1" ,"new_mineral_hit_2" ,"new_mineral_hit_3" };
	Resource<Texture> m_texResource = TextureRepository::getInstance()->get("Crystal_normal_map.png", true);

	// Mineral shake variables
	float m_shakeDuration = 0;
	float m_shakeIntensity = 0;
	float m_shakeFade = 0;
	float3 m_shake = float3(0, 0, 0);

	float m_lightIntensity = 0.f;
	PointLight m_light;

	// Graphics
	std::shared_ptr<PipelineInstance> m_pipelineInstance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_Mineral);
	ConstantBuffer<ObjectBufferData> m_objectBuffer;

	// Network sync
	NetworkID m_networkId = NETWORK_ID_NULL;
	int m_shardCount = 0;

	struct ImGuiEditProperties {
		int typeIdx = -1;
		int colorIdx = -1;
	} m_editProperties;

private:
	void fillPipelineInstances();
	void initConstantBuffer();
	void updateConstantBuffer();

	void read_sceneNode_internal(std::ifstream& file) override;
	void write_sceneNode_internal(std::ofstream& file) override;

protected:
	virtual void _draw(const float4x4& matrix) override;
	void setMaxHealth(float health);
	void setMineralShardDropCount(int dropCount);
	float getMaxHealth() const;
	void scaleLightIntensity(float scale);
	DrawableMesh& getMesh();
public:
	Mineral();
	~Mineral();

	const static std::vector<float3> s_mineralColors;	// Minerals take a random color from here. 
	const static std::vector<std::vector<std::string>> s_mineralSets;
	const static std::vector<std::string> s_mineralParticles;

	void update(double dt) override;

	DirectX::BoundingBox getLocalBoundingBox() const override;

	virtual void setHitbox();
	void setModelDestructionSteps(std::vector<std::string> meshNames);
	void setParticleMesh(std::string meshName);
	void setColor(float3 color);
	void setLightColor(float3 color);
	void setLightIntensity(float intensity);

	void setNetworkId(NetworkID id);
	NetworkID getNetworkId() const;


	int takeDamage(int damage, bool networkDamage = false);
	int takeDamageAndSpawnShards(int damage, bool networkDamage = false);
	void damageMineralModel(int damage);
	virtual void initLight();
	float3 getColor() const;
	PointLight& getLight();

	void setHealth(float health);
	float getHealth();
	int getRemainingShards() const;
	void spawnShards(int count);
	void spawnShard();

	bool mineralRaycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);

	void shake();

	void imgui_edit() override;
};