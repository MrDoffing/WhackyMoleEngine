#pragma once
#include "DataStream.h"
#include "IpAddress.h"
#include "NetworkIdSystemDefines.h"
#include "ToolTypes.h"
#include "steamnetworkingtypes.h"
#include "ClientID.h"
#include "NetworkIdSystemDefines.h"

//Albin - 79.138.39.73 or 192.168.0.196
//Filip - 192.168.0.14 or 188.148.27.120
//Simon - 85.24.169.68 or 192.168.2.221/192.168.2.253/192.168.2.214 for private testing
#define SERVER_PORT 25565
#define	MAX_PLAYERS_LOBBY 8
#define SERVER_VERSION "1.0.0.0"

// ----------  Structs ----------------------

// enum is used as a global identifier for external messages produced through NetworkObjectIdentifier class.
enum ExternalMessageTypes : int {
	RequestToClaimShard,
	RequestToClaimShardResponse
};

struct PlayerLoadoutInfo {
	ExplosionToolType m_explosionToolType;
	MeleeToolType m_meleeToolType;
	MovementToolType m_movementToolType;
	ScannerToolType m_scannerToolType;
};
inline DataStream& operator << (DataStream& packet, const PlayerLoadoutInfo& data)
{
	packet.append(data.m_explosionToolType);
	packet.append(data.m_meleeToolType);
	packet.append(data.m_movementToolType);
	packet.append(data.m_scannerToolType);
	return packet;
}
inline DataStream& operator >>(DataStream& packet, PlayerLoadoutInfo& data)
{
	packet.extract(data.m_explosionToolType);
	packet.extract(data.m_meleeToolType);
	packet.extract(data.m_movementToolType);
	packet.extract(data.m_scannerToolType);
	return packet;
}

enum PowerupType : UINT32
{
	Nuke,
	Drill,
	Magnet,
	LENGTH
};

enum class GameModeType : uint8_t {
	None,
	FFA4P,
	FFA8P,
	Teams2,
	Teams4,
	LENGTH
};
struct GameModeInfo {
	size_t playerCapacity;
	size_t teamCapacity;
};
const std::array<const GameModeInfo, (uint8_t)GameModeType::LENGTH> GAME_MODE_INFO = {
	GameModeInfo{ // None
		0, // playerCapacity
		0, // teamCapacity
	},
	GameModeInfo{ // FFA4P
		4, // playerCapacity
		4, // teamCapacity
	},
	GameModeInfo{ // FFA8P
		8, // playerCapacity
		8, // teamCapacity
	},
	GameModeInfo{ // Teams2
		8, // playerCapacity
		2, // teamCapacity
	},
	GameModeInfo{ // Teams4
		8, // playerCapacity
		4, // teamCapacity
	},
};

struct PlayerData {
	ClientID clientId = CLIENT_ID_NULL;
	CSteamID steamId = k_steamIDNil;
	std::wstring name;
	int teamIndex = -1;
	float3 teamColor;
	float maxHealth = 0;
	float health = 0;
	int scoreBag = 0;
	int scoreBank = 0;
	int nrOfkills = 0;
	int nrOfDeaths = 0;
	PlayerLoadoutInfo loadoutInfo{};
};
inline DataStream& operator>>(DataStream& packet, PlayerData& data)
{
	uint64 steamId;
	packet >> data.clientId >> steamId >> data.name >> data.teamIndex >> data.teamColor >> data.maxHealth >> data.health >> data.scoreBag >> data.scoreBank >> data.loadoutInfo;
	data.steamId = CSteamID(steamId);
	return packet;
}
inline DataStream& operator<<(DataStream& packet, const PlayerData& data)
{
	packet << data.clientId << data.steamId.ConvertToUint64() << data.name << data.teamIndex << data.teamColor << data.maxHealth << data.health << data.scoreBag << data.scoreBank << data.loadoutInfo;
	return packet;
}

namespace NetShared
{

	enum class TerrainDestructionCause : UINT8 {
		Pickaxe,
		Explosion
	};
	struct TerrainDestruction {
		float3 position;
		float radius = 0;
		float smoothingDataRange = 0.5f;
		TerrainDestructionCause destructionCause = TerrainDestructionCause::Explosion;
	};

	enum DamageType
	{
		Pickaxe,
		Dynamite,
		Bug,
		Max
	};

	enum class ActiveWeaponTool {
		MeleeTool,
		ExplosiveTool,
		LENGTH
	};
};

struct ClientToServer
{

	enum class Message : INT32 {
		LoadedGame,

		GeneralBroadcast,

		Forward
	};

};

struct ServerToClient
{
	enum class Message : INT32 {
		AllocNetworkRangeId,
		PlayerDisconnected,
		StartMatch,

		GeneralBroadcast,

		// In match messages (This is not an optimal solution and functionality should be moved to network objects)
		SyncTerrainDestruction
	};

	struct ScoreBoardData
	{
		ClientID id = CLIENT_ID_NULL;
		std::wstring name;
		int teamIndex = -1;

		float ping = 0.f;
		int inventory = 0;
		int bank = 0;
	};

	struct ScoreBoardEntry
	{
		std::wstring playerName = L"";
		int bankedScore = -1;
		int inventoryScore = -1; //Tie breaker
		ClientID id = CLIENT_ID_NULL;
		int teamIndex = -1;
		int kills = -1;
		int deaths = -1;
		PlayerLoadoutInfo loadout{};
	};

	struct Killfeed
	{
		ClientID killer;
		ClientID victim;
		NetShared::DamageType damageType;
		int mineralsDropped;

		Killfeed(ClientID _killer = CLIENT_ID_NULL, ClientID _victim = CLIENT_ID_NULL, NetShared::DamageType _damageType = NetShared::DamageType::Max, int _mineralsDropped = 0)
		{
			killer = _killer;
			victim = _victim;
			damageType = _damageType;
			mineralsDropped = _mineralsDropped;
		}
	};

	struct BankInfo {
		int bankId = -1;
		int bankInventory = -1;
		int bankCapacity = -1;
	};
};

//--- UDP Structs ---

struct GrappleData
{
	bool startGrapple = false;
	bool stopGrapple = false;
	float3 grapplePos;
	float3 grappleDir;
};

//--TerrainDestruction
inline DataStream& operator << (DataStream& packet, const NetShared::TerrainDestruction& data)
{
	packet << data.position;
	packet << data.radius;
	packet << data.smoothingDataRange;
	packet << (UINT8)data.destructionCause;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, NetShared::TerrainDestruction& data)
{
	packet >> data.position;
	packet >> data.radius;
	packet >> data.smoothingDataRange;
	UINT8 type;
	packet >> type;
	data.destructionCause = (NetShared::TerrainDestructionCause)type;
	return packet;
}

// BankInfo
inline DataStream& operator<<(DataStream& packet, const ServerToClient::BankInfo& data)
{
	packet << data.bankId;
	packet << data.bankInventory;
	packet << data.bankCapacity;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, ServerToClient::BankInfo& data)
{
	packet >> data.bankId;
	packet >> data.bankInventory;
	packet >> data.bankCapacity;
	return packet;
}

// ------ // ------ // ----- //


//--ServerToClient::Message
inline DataStream& operator << (DataStream& packet, const ServerToClient::Message& data)
{
	INT32 i = static_cast<INT32>(data);
	packet << i;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, ServerToClient::Message& data)
{
	INT32 i;
	packet >> i;
	data = static_cast<ServerToClient::Message>(i);
	return packet;
}

//--ClientToServer::Message
inline DataStream& operator << (DataStream& packet, const ClientToServer::Message& data)
{
	INT32 i = static_cast<INT32>(data);
	packet << i;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, ClientToServer::Message& data)
{
	INT32 i;
	packet >> i;
	data = static_cast<ClientToServer::Message>(i);
	return packet;
}

//ScoreBoardEntry
inline DataStream& operator << (DataStream& packet, const ServerToClient::ScoreBoardEntry& data)
{
	packet << data.playerName;
	packet << data.bankedScore;
	packet << data.inventoryScore;
	packet << data.id;
	packet << data.teamIndex;
	packet << data.kills;
	packet << data.deaths;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, ServerToClient::ScoreBoardEntry& data)
{
	packet >> data.playerName;
	packet >> data.bankedScore;
	packet >> data.inventoryScore;
	packet >> data.id;
	packet >> data.teamIndex;
	packet >> data.kills;
	packet >> data.deaths;
	return packet;
}

inline bool operator!=(ServerToClient::ScoreBoardEntry& left, ServerToClient::ScoreBoardEntry& right)
{
	bool different = false;
	if (left.id != right.id ||
		left.playerName != right.playerName ||
		left.bankedScore != right.bankedScore ||
		left.inventoryScore != right.inventoryScore ||
		left.teamIndex != right.teamIndex ||
		left.kills != right.kills ||
		left.deaths != right.deaths)
	{
		different = true;
	}
	return different;
}

//Killfeed
inline DataStream& operator << (DataStream& packet, const ServerToClient::Killfeed& data)
{
	packet << data.killer;
	packet << data.victim;
	packet << (UINT)data.damageType;
	packet << data.mineralsDropped;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, ServerToClient::Killfeed& data)
{
	UINT temp;
	packet >> data.killer;
	packet >> data.victim;
	packet >> temp;
	data.damageType = (NetShared::DamageType)temp;
	packet >> data.mineralsDropped;
	return packet;
}

// ------------ UDP Operators -----------------------

//Operator for grappleData
inline DataStream& operator <<(DataStream& packet, const GrappleData& gd)
{
	return packet << gd.startGrapple << gd.stopGrapple << gd.grapplePos << gd.grappleDir;
}

inline DataStream& operator >>(DataStream& packet, GrappleData& gd)
{
	return packet >> gd.startGrapple >> gd.stopGrapple >> gd.grapplePos >> gd.grappleDir;
}