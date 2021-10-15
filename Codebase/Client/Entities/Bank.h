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

//TODO: make the bank render
//TODO: make the bank contain all the information it needs