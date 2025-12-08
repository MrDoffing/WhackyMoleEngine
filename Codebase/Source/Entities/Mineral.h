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
		float4 cb_topColor;
		float4 cb_bottomColor;
		float4 cb_shineColor;
		float4 cb_refractionSettings;
	};
	
	float m_maxHealth = 30.f;
	float m_health = m_maxHealth;
	int m_mineralShardDropCount = 3;

	DrawableMesh m_mesh;
	std::vector<std::string> m_meshFrameNames;
	std::string m_particleMeshName;
	float3 m_topColor = float3(1.f);
	float3 m_bottomColor = float3(1.f);
	float3 m_shineColor = float3(1.f);
	std::vector<std::string> m_soundNames = { "mineral_hit_1" ,"mineral_hit_2" ,"mineral_hit_3" };
	Resource<Texture> m_texResource = TextureRepository::getInstance()->get("Crystal_normal_map_withAlpha.png", true);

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

	struct ImGuiEditProperties {
		int typeIdx = -1;
		int colorIdx = -1;
	} m_editProperties;

	size_t m_protectedAreaId = 0;

private:
	void fillPipelineInstances();
	void initConstantBuffer();
	void updateConstantBuffer();

	void read_sceneNode_internal(std::ifstream& file) override;
	void write_sceneNode_internal(std::ofstream& file) override;

protected:
	virtual void _draw(const float4x4& matrix) override;
	void _update(float dt) override;

	void onInternalMessage(int type, DataStream& message) override {} // UNUSED

	void setMaxHealth(float health);
	void setMineralShardDropCount(int dropCount);
	float getMaxHealth() const;
	void scaleLightIntensity(float scale);
	DrawableMesh& getMesh();

	virtual void initLight();
	virtual void setHitbox();
	void setModelDestructionSteps(std::vector<std::string> meshNames);
	void setParticleMesh(std::string meshName);
	void setColor(float3 topColor, float3 bottomColor, float3 shineColor);
	void setColorBySimilarity(float3 color);
	void setColorByIndex(int colorIndex);
	void setLightColor(float3 color);
	void setLightIntensity(float intensity);

	void damageMineralModel(float damage);
	void doHitParticles();
	void doDeathParticles();
	void doHitSound();

	BIND_MULTICAST(onDeath);
	BIND_MULTICAST1(onDamage, float);

public:
	Mineral();
	~Mineral();

	const static std::vector<float3> s_mineralColors;	// Minerals take a random color from here. 
	const static std::vector<std::vector<std::string>> s_mineralSets;
	const static std::vector<std::string> s_mineralParticles;

	DirectX::BoundingBox getLocalBoundingBox() const override;

	BIND_OWNER2(takeDamage, float, ClientID);

	float3 getColor() const;
	PointLight& getLight();

	float getHealth() const;
	int getRemainingShards() const;
	void spawnShards(int count);

	bool mineralRaycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);

	void shake();

	struct InitParams {
		float3 position;
		Quaternion rotation;
		float3 scale;
		float3 mineralColor;
		float3 lightColor;
		size_t setIndex = 0;
		float damage = 0.f;
	};
	BIND_MULTICAST1(init, InitParams);

	void imgui_edit() override;
};

inline DataStream& operator << (DataStream& packet, const Mineral::InitParams& data) {
	packet << data.position << data.rotation << data.scale << data.mineralColor << data.lightColor << data.setIndex << data.damage;
	return packet;
}
inline DataStream& operator >> (DataStream& packet, Mineral::InitParams& data) {
	packet >> data.position >> data.rotation >> data.scale >> data.mineralColor >> data.lightColor >> data.setIndex >> data.damage;
	return packet;
}