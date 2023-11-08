#include "pch.h"
#include "NetworkIdSystem.h"
#include "ErrorLogger.h"

void NetworkIdGenerator::assertInit() const
{
	if (!m_initialized) {
		// error, not initialized
		ErrorLogger::logError("(NetworkIdGenerator::assertInit) Not initialized!");
		assert(false);
	}
}

UINT64 NetworkIdGenerator::getNetworkRangeId() const
{
	assertInit();
	return m_networkRangeId;
}

UINT64 NetworkIdGenerator::allocId()
{
	assertInit();
	if (!m_freeIds.empty()) { // prioritize free ids
		UINT64 id = m_freeIds.back();
		m_freeIds.pop();
		return id;
	}
	else if (!m_counterFull && m_idCounter <= m_idMax) {
		UINT64 id = m_idCounter;
		if (m_idCounter == m_idMax) {
			ErrorLogger::logWarning("(NetworkIdGenerator::reserveNetworkId) Id reservation limit reached!");
			m_counterFull = true;
		}
		else
			m_idCounter++;
		return id;
	}
	else {
		// error, no ids left to reserve
		ErrorLogger::logError("(NetworkIdGenerator::reserveNetworkId) No more id to reserve!");
		assert(false);
		return 0;
	}
}

void NetworkIdGenerator::freeId(UINT64 id)
{
	assertInit();
	if (id != 0 && id >= m_idMin && id <= m_idMax)
		m_freeIds.push(id);
}

void NetworkIdGenerator::initialize(UINT64 networkRangeId)
{
	if (m_initialized)
		return; // already initialized
	m_initialized = true;
	m_networkRangeId = networkRangeId;
	m_idMin = networkRangeId * NetworkIdSystem::SampleRange;
	m_idMax = (networkRangeId + 1) * NetworkIdSystem::SampleRange - 1;
	m_idCounter = m_idMin;
	if (networkRangeId == 0)
		m_idCounter++; // not allowed to use zero as id. Zero is considered null.
}

bool NetworkIdGenerator::isInitialized() const
{
	return m_initialized;
}

NetworkIdGenerator::NetworkIdGenerator()
{

}

UINT64 NetworkIdSystem::allocRangeId()
{
	if (!m_freeRangeIds.empty()) { // prioritize free ids
		UINT64 id = m_freeRangeIds.back();
		m_freeRangeIds.pop();
		return id;
	}
	else if (!m_counterFull && m_rangeIdCounter <= MaxSamples) {
		UINT64 id = m_rangeIdCounter;
		if (m_rangeIdCounter == MaxSamples) {
			ErrorLogger::logWarning("(NetworkIdGenerator::reserveNetworkId) Id reservation limit reached!");
			m_counterFull = true;
		}
		else
			m_rangeIdCounter++;
		return id;
	}
	else {
		// error, no ids left to reserve
		ErrorLogger::logError("(NetworkIdSystem::allocRangeId) No more id to reserve!");
		assert(false);
		return (UINT64)0;
	}
}

void NetworkIdSystem::freeRangeId(UINT64 rangeId)
{
	m_freeRangeIds.push(rangeId);
}