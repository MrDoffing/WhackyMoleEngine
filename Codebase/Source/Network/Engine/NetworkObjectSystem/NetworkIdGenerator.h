#pragma once
#include "NetworkIdSystemDefines.h"

class NetworkIdGenerator {
private:
	bool m_initialized = false;
	NetworkRangeID m_networkRangeId = 0;
	NetworkID m_idMax = 0; // maximum id (hopefully never reaches this id)
	NetworkID m_idMin = 0; // minimum id
	NetworkID m_idCounter = 0;
	bool m_counterFull = false; // true if counter cant reserve more ids.
	std::queue<NetworkID> m_freeIds;

	void assertInit() const;

public:
	NetworkRangeID getNetworkRangeId() const;
	NetworkID allocId();
	void freeId(NetworkID id);

	void initialize(NetworkRangeID networkRangeId);
	bool isInitialized() const;

	void reset();

	NetworkIdGenerator();
};