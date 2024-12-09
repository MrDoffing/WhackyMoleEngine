#pragma once
#include "SceneItem.h"
#include "ParticleSystem.h"

class MineralDepositEffect : public Transformation, public SceneItem
{
private:
	const std::string m_psPreset = "depositMinerals";
	std::shared_ptr<ParticleSystem> m_ps;

	float3 m_target;

	float m_arcHeight = 0.5f;

	const std::vector<float3> m_mineralColors = {
		// Pink
		float3(0.76f, 0.14f, 0.33f),
		float3(0.94f, 0.31f, 0.47f),

		// Purple
		float3(0.56f, 0.37f, 0.66f),
		float3(0.66f, 0.52f, 0.95f),

		// Blue
		float3(0.30f, 0.61f, 0.90f),
		float3(0.56f, 0.83f, 1.00f),

		// Cyan
		float3(0.04f, 0.69f, 0.61f),
		float3(0.19f, 0.88f, 0.73f),

		// Green
		float3(0.57f, 0.86f, 0.41f),
		float3(0.80f, 0.87f, 0.42f),

		// Red 
		float3(0.68f, 0.14f, 0.20f),
		float3(0.91f, 0.23f, 0.23f),

		// Orange
		float3(0.98f, 0.42f, 0.11f),
		float3(0.98f, 0.76f, 0.17f),

		// White
		float3(1.00f, 1.00f, 1.00f),
	};

	const float m_minDepositRate = 0.3f; // Inital interval between deposits in seconds
	const float m_maxDepositRate = 0.1f; // Interval between deposits in seconds
	float m_depositRate = m_minDepositRate; //Interval between deposits. Decreases when large number of minerals are deposited
	float m_depositTimer = 0.0f;
	int m_depositNumber = 0; //Number of minerals deposited in current deposit session

	bool m_depositing = false;
	enum DepositState {
		Inactive,
		StartDeposit,
		Depositing,
		EndDeposit
	} m_depositState = Inactive;

private:
	/*
	Calculates the needed velocity to throw an object from source position to target position.
	Param 'gravity', vertical gravity of object.
	Param 'extraHeight', extra height on arc. If 0 the object will reach the target at the top of the arc.
	Returns velocity of object.
	*/
	static float3 calcThrow(float3 source, float3 target, float gravity, float extraHeight, float& time);

	void setEmitRate(float rate);

public:
	bool isDepositing() const;
	float3 getTarget() const;
	float getArcHeight() const;

	void setIfDepositing(bool state);
	void setTarget(float3 target);
	void setArcHeight(float height);

	void init();

	void update(double dt);

	MineralDepositEffect();
	~MineralDepositEffect();

};

