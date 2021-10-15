#pragma once
#include "DrawableMesh.h"

class Bank : public DrawableMesh
{
private:
	int m_storedMinerals;

	//Network ID of which client stored what minerals
	int m_playerID;

public:
	Bank() noexcept;
	virtual ~Bank() = default;

	void storeMinerals(int amount);
};

//TODO: make the bank render
//TODO: make the bank contain all the information it needs