#pragma once
#include "pch.h"

#define NETWORK_PORT 25565

// Identifier for clients.
// Not used in this file but other classes which includes this file needs it.
typedef uint64_t ClientId;

enum class ProtocolMode {
	TCP,
	UDP
};
