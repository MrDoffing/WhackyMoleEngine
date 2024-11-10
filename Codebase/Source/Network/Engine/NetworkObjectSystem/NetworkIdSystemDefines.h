#pragma once

typedef UINT64 NetworkID;
#define NETWORK_ID_NULL 0

typedef UINT64 NetworkRangeID;
#define NETWORK_RANGE_ID_NULL UINT64_MAX

namespace NetworkObjectAllocation {
	enum Enum : UINT32 {
		Static,
		Dynamic
	};
}
namespace NetworkObjectStaticId {
	enum Enum : UINT32 {
		None, // Equivalent of NETWORK_ID_NULL = 0.
		Scene,
		MarchingCube,
		LENGTH
	};
}
enum class NetworkMessageDestination : uint8_t {
	Host, // message is delivered only to host of network object
	Clients, // message is delivered only to clients of network object
	All, // message is delivered to everyone (including itself)
	Others // message is delivered to everyone except sender
};
