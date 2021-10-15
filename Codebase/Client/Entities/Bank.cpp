#include "pch.h"
#include "Bank.h"

Bank::Bank() noexcept
{
	m_storedMinerals = 0;
	m_bankRadius = 150.0f;
}

float Bank::getBankRadius() const
{
	return m_bankRadius;
}

int Bank::getMineralAmount() const
{
	return m_storedMinerals;
}

void Bank::storeMinerals(int amount)
{
	m_storedMinerals = m_storedMinerals + amount;
}
