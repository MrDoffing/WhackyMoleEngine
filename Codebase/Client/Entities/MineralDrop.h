#pragma once
#include "GameObject.h"
#include "NetworkUtility.h"
#include "DrawableMesh.h"
#include "SoundEntity.h"

class MineralDrop: public GameObject
{
private:
	float3 m_color = float3();
	DrawableMesh m_mesh;
	int m_minerals = 0; 
	virtual void _draw(const float4x4& matrix) override;
	NetworkID m_id = NETWORK_ID_NULL;
	ClientID m_dropSource = CLIENT_ID_NULL;
	SoundEntity m_sound_pickup;

public:
	MineralDrop(float3 pos, float scale, int minerals);
	~MineralDrop();
	virtual DirectX::BoundingBox getLocalBoundingBox() const override;

	int getMinerals();
	void setMinerals(int nr);
	void addMinerals(int nr);
	void setSource(ClientID s);
	void setId(NetworkID id);
	NetworkID getDropId();
	void setModelName(std::string name);
	void setColor(float3 color);
	void playPickupSound();
};