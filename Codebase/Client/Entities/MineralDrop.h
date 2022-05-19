#pragma once
#include "GameObject.h"

class MineralDrop: public GameObject
{
private:
	float3 m_color = float3();
	std::string m_modelName; 
	int m_minerals = 0; 
	virtual void _draw(const float4x4& matrix) override;
	int m_id = NULL;
	int m_dropSource = NULL;
public:
	MineralDrop(float3 pos, float scale, int minerals);
	~MineralDrop();
	virtual DirectX::BoundingBox getLocalBoundingBox() const override;

	int getMinerals();
	void setMinerals(int nr);
	void addMinerals(int nr);
	void setSource(int s);
	void setId(int id);
	int getDropId();
	void setModelName(std::string name);
	void setColor(float3 color);
	static void playPickupSound();
};