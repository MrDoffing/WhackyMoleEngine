#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "SoundEntity.h"

class DecorationObject : public GameObject
{
private:
	enum Message {
		Init,
		TakeDamage
	};

	// shake variables
	float m_shakeDuration = -1;
	float m_shakeIntensity = 0;
	float m_shakeFade = 0;
	float3 m_shake = float3(0, 0, 0);
	DrawableMesh m_mesh;
	SoundEntity m_destructionSound;

private:
	void shake();
	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;
	void spawnParticlesHit();
	void spawnParticlesDestruction();

	void setModelName(std::string name);
	void setDestructionSoundName(std::string name);

	void onInternalMessage(int type, DataStream& message) override;
public:
	virtual DirectX::BoundingBox getLocalBoundingBox() const override;
	const static std::vector<float3> s_decorationColors;
	std::string getModelName() const;
	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);
	void takeDamage(bool byBomb, bool networkDamage = false);
		
	struct InitParams
	{
		Transformation transform;
		std::string modelName;
		std::string soundEntityName;
	};
	void init(const InitParams& params);

	DecorationObject();
	~DecorationObject();
};

inline DataStream& operator << (DataStream& packet, const DecorationObject::InitParams& data) {
	packet << data.transform.getPosition() << data.transform.getRotation() << data.transform.getScale() << data.modelName << data.soundEntityName;
	return packet;
}
inline DataStream& operator >> (DataStream& packet, DecorationObject::InitParams& data) {
	float3 pos, scale;
	Quaternion rot;
	packet >> pos >> rot >> scale >> data.modelName >> data.soundEntityName;
	data.transform.setPosition(pos);
	data.transform.setRotation(rot);
	data.transform.setScale(scale);
	return packet;
}
