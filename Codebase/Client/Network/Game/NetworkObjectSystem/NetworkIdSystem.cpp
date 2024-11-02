#include "pch.h"
#include "NetworkIdSystem.h"
#include "ErrorLogger.h"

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