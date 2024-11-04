#pragma once
#include "isteamnetworking.h"

static std::string asString(ESteamNetworkingConnectionState state)
{
	// See ESteamNetworkingConnectionState enum
	const int STATE_COUNT = 6;
	static const std::string NetworkingConnectionStateAsString[STATE_COUNT] = {
		"None",
		"Connecting",
		"FindingRoute",
		"Connected",
		"ClosedByPeer",
		"ProblemDetectedLocally",
	};
	int stateAsInt = (int)state;
	if (stateAsInt >= 0 && stateAsInt < STATE_COUNT) {
		return NetworkingConnectionStateAsString[(int)state];
	}
	else {
		return std::to_string(stateAsInt);
	}
}