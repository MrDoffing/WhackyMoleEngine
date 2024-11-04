#pragma once
#include "NetworkIdSystemDefines.h"

class NetworkIdSystem {
public:
	static const UINT64 MaxUInt64 = UINT64_MAX; // 8-bytes max
	static const UINT64 MaxSamples = 100000;
	static const UINT64 SampleRange = MaxUInt64 / MaxSamples;

private:
	// RangeId Storage
	NetworkRangeID m_rangeIdCounter = 0;
	bool m_counterFull = false; // true if counter cant reserve more ids.
	std::queue<NetworkRangeID> m_freeRangeIds;
public:
	NetworkRangeID allocRangeId();
	void freeRangeId(NetworkRangeID rangeId);
};
