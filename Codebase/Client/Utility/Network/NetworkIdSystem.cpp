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

NetworkRangeID NetworkIdGenerator::getNetworkRangeId() const
{
	assertInit();
	return m_networkRangeId;
}

NetworkID NetworkIdGenerator::allocId()
{
	assertInit();
	if (!m_freeIds.empty()) { // prioritize free ids
		NetworkID id = m_freeIds.front();
		m_freeIds.pop(); // remove front element
		return id;
	}
	else if (!m_counterFull && m_idCounter <= m_idMax) {
		NetworkID id = m_idCounter;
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
		return NETWORK_ID_NULL;
	}
}

void NetworkIdGenerator::freeId(NetworkID id)
{
	assertInit();
	if (id != NETWORK_ID_NULL && id >= m_idMin && id <= m_idMax)
		m_freeIds.push(id);
}

void NetworkIdGenerator::initialize(NetworkRangeID networkRangeId)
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

void NetworkIdGenerator::reset()
{
	m_initialized = false;
	m_networkRangeId = 0;
	m_idMax = 0;
	m_idMin = 0;
	m_idCounter = 0;
	m_counterFull = false;
	while (!m_freeIds.empty())
		m_freeIds.pop();
}

NetworkIdGenerator::NetworkIdGenerator()
{

}

NetworkRangeID NetworkIdSystem::allocRangeId()
{
	if (!m_freeRangeIds.empty()) { // prioritize free ids
		NetworkRangeID id = m_freeRangeIds.front();
		m_freeRangeIds.pop();
		return id;
	}
	else if (!m_counterFull && m_rangeIdCounter <= MaxSamples) {
		NetworkRangeID id = m_rangeIdCounter;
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
		return NETWORK_RANGE_ID_NULL;
	}
}

void NetworkIdSystem::freeRangeId(NetworkRangeID rangeId)
{
	m_freeRangeIds.push(rangeId);
}