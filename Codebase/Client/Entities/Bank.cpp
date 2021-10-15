#include "pch.h"
#include "Bank.h"

Bank::Bank() noexcept
{

}

void Bank::storeMinerals(int amount)
{
	m_storedMinerals = m_storedMinerals + amount;
}
