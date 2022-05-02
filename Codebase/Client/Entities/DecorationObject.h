#pragma once
#include "GameObject.h"

class DecorationObject : public GameObject
{
private:
	std::string m_modelName = "cube.fbx";
	int m_networkId = -1;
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

};

