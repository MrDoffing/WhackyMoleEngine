#pragma once
#include "GameObject.h"
#include "PointLight.h"
#include "DrawableMesh.h"
#include "AudioController.h"
#include "TextureRepository.h"

enum Replication {
	Multicast, // All clients will receive the message. Only the owner may use this.
	Owner // Only the owner of the object will receive the message.
};

typedef int BindReturn;
struct BoundMessage {
	int msgId = 0;
	virtual void call(DataStream& data) const = 0;
};
template<typename Param1>
struct BoundMessage_N1 : BoundMessage {
	std::function<void(Param1)> callback;
	void call(DataStream& data) const override {
		Param1 p1;
		data >> p1;
		callback(p1);
	}
};
//template<typename Param1, typename Param2>
//struct BoundMessage_N2 : BoundMessage {
//	std::function<void(Param1, Param2)> callback;
//	void call(DataStream& data) const override {
//		Param1 p1;
//		Param2 p2;
//		data >> p1 >> p2;
//		callback(p1, p2);
//	}
//};

struct MessageBindings {
	std::vector<std::shared_ptr<BoundMessage>> bindings;
	void forwardMessage(int msgId, DataStream& data) const {
		for (const auto& binding : bindings) {
			if (binding->msgId == msgId) {
				binding->call(data);
			}
		}
	}
	template<typename Param1>
	BindReturn bind(int msgId, std::function<void(const Param1&)> callback) {
		std::shared_ptr<BoundMessage_N1<Param1>> binding = std::make_shared<BoundMessage_N1<Param1>>();
		binding->msgId = msgId;
		binding->callback = callback;
		bindings.push_back(binding);
		return 0;
	}
	//template<typename Param1, typename Param2>
	//BindReturn bind(int msgId, std::function<void(const Param1&, const Param2&)> callback) {
	//	BoundMessage_N1<Param1, Param2> binding;
	//	binding.msgId = msgId;
	//	binding.callback = callback;
	//	bindings.push_back(binding);
	//}

	bool assertHost(const NetworkObjectIdentifier& network) {
		const bool isHost = network.isHost();
		assert(isHost);
		if (!isHost)
			LOG_WARNING("Remote object tried calling host function!");
		return !isHost;
	}


	template<typename Param1>
	void multicast(const NetworkObjectIdentifier& network, int msgId, const Param1& p1) {
		if (assertHost(network))
			return;

		DataStream params;
		params << p1;

		ObjectMessage msg = network.createInternalMessage((int)-1, ClientToServer::Clients);
		msg << msgId;
		msg.append(params.getDataPtr(), params.getDataSize());
		msg.send();

		forwardMessage(msgId, params);
	}
	//template<typename Param1, typename Param2>
	//void multicast(const NetworkObjectIdentifier& network, int msgId, const Param1& p1, const Param2& p2) {
	//	if (assertHost(network))
	//		return;

	//	DataStream params;
	//	params << p1;
	//	params << p2;

	//	ObjectMessage msg = network.createInternalMessage((int)-1, ClientToServer::Clients);
	//	msg << msgId;
	//	msg.append(params.getDataPtr(), params.getDataSize());
	//	msg.send();

	//	forwardMessage(msgId, params);
	//}
};

#define NR_OF_MINERALS_PER_PLAYER 60

class Mineral : public GameObject
{
private:
	enum class Message {
		Init,
		Damage,
		Replicator
	};
	struct ObjectBufferData
	{
		float4 cb_color;
		float4 cb_refractionSettings;
	};

	float m_maxHealth = 30.f;
	float m_health = m_maxHealth;
	int m_mineralShardDropCount = 3;

	DrawableMesh m_mesh;
	std::vector<std::string> m_meshFrameNames;
	std::string m_particleMeshName;
	float3 m_color = float3(1.f);
	std::vector<std::string> m_soundNames = { "mineral_hit_1" ,"mineral_hit_2" ,"mineral_hit_3" };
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

	struct ImGuiEditProperties {
		int typeIdx = -1;
		int colorIdx = -1;
	} m_editProperties;

	MessageBindings m_messageBindings;

private:
	void fillPipelineInstances();
	void initConstantBuffer();
	void updateConstantBuffer();

	void read_sceneNode_internal(std::ifstream& file) override;
	void write_sceneNode_internal(std::ofstream& file) override;

protected:
	virtual void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

	void onInternalMessage(int type, DataStream& message) override;

	void setMaxHealth(float health);
	void setMineralShardDropCount(int dropCount);
	float getMaxHealth() const;
	void scaleLightIntensity(float scale);
	DrawableMesh& getMesh();

	virtual void initLight();
	virtual void setHitbox();
	void setModelDestructionSteps(std::vector<std::string> meshNames);
	void setParticleMesh(std::string meshName);
	void setColor(float3 color);
	void setLightColor(float3 color);
	void setLightIntensity(float intensity);

	void damageMineralModel(float damage);
	void doHitParticles();
	void doDeathParticles();
	void doHitSound();

public:
	Mineral();
	~Mineral();

	const static std::vector<float3> s_mineralColors;	// Minerals take a random color from here. 
	const static std::vector<std::vector<std::string>> s_mineralSets;
	const static std::vector<std::string> s_mineralParticles;

	DirectX::BoundingBox getLocalBoundingBox() const override;


	int takeDamage(float damage, bool networkDamage = false);
	int takeDamageAndSpawnShards(float damage, bool networkDamage = false);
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
	void init(const InitParams& params);

	// Multicast test
	void onMessage_init(const InitParams& params) {
		LOG_MESSAGE("called multicast_onMessage_init");
		init(params);
	}
	BindReturn m_bind_msg = m_messageBindings.bind<InitParams>((int)Message::Init, std::bind(&Mineral::onMessage_init, this, std::placeholders::_1));
	void multicast_onMessage_init(const InitParams& params) {
		m_messageBindings.multicast(*this, (int)Message::Init, params);
	}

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