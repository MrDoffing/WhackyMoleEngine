#pragma once
#include "GameObject.h"
#include "NetworkUtility.h"

class MineralDrop: public GameObject
{
private:
	float3 m_color = float3();
	std::string m_modelName; 
	int m_minerals = 0; 
	virtual void _draw(const float4x4& matrix) override;
	UINT64 m_id = NULL;
	ClientId m_dropSource = 0;
public:
	MineralDrop(float3 pos, float scale, int minerals);
	~MineralDrop();
	virtual DirectX::BoundingBox getLocalBoundingBox() const override;

	int getMinerals();
	void setMinerals(int nr);
	void addMinerals(int nr);
	void setSource(ClientId s);
	void setId(UINT64 id);
	UINT64 getDropId();
	void setModelName(std::string name);
	void setColor(float3 color);
	static void playPickupSound();
};