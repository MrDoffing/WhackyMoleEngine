#pragma once
#include "GameObject.h"

class DecorationObject : public GameObject
{
private:
	std::string m_modelName = "cube.fbx";
	int m_networkId = -1;

	// shake variables
	float m_shakeDuration = -1;
	float m_shakeIntensity = 0;
	float m_shakeFade = 0;
	float3 m_shake = float3(0, 0, 0);
		
	void shake();
private:
	void _draw(const float4x4& matrix) override;

public:
	DecorationObject();
	~DecorationObject();

	int getNetworkId() const;
	void setNetworkId(int id);

	std::string getModelName() const;
	void setModelName(std::string name);
	virtual DirectX::BoundingBox getLocalBoundingBox() const override;
	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);
	void takeDamage(bool byBomb, bool networkDamage = false);
		
	// for shake
	void update(double dt);
};

