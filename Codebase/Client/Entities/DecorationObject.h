#pragma once
#include "GameObject.h"

class DecorationObject : public GameObject
{
private:
	std::string m_modelName;
	int m_networkId;
private:
	void _draw(const float4x4& matrix) override;

public:
	DecorationObject();
	~DecorationObject();

	int getNetworkId() const;
	void setNetworkId(int id);
};

