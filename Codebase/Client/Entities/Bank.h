#pragma once
#include "DrawableMesh.h"

class Bank : public DrawableMesh
{
private:
	int m_storedMinerals;
	float m_bankRadius;

public:
	Bank() noexcept;
	virtual ~Bank() = default;

	float getBankRadius() const;
	int getMineralAmount() const;

	void storeMinerals(int amount);
};