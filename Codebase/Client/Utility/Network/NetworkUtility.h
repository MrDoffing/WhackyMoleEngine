#pragma once
#include "Timer.h"
#include "DataStream.h"
#include "IpAddress.h"
#include "NetworkIdSystemDefines.h"
#include "ToolTypes.h"
#include "steamnetworkingtypes.h"

//Albin - 79.138.39.73 or 192.168.0.196
//Filip - 192.168.0.14 or 188.148.27.120
//Simon - 85.24.169.68 or 192.168.2.221/192.168.2.253/192.168.2.214 for private testing
#define SERVER_PORT 25565
#define	MAX_PLAYERS_LOBBY 8
#define SERVER_VERSION "1.0.0.0"

typedef uint64_t GroupID; // Client Group Identifier
#define GROUP_ID_NULL UINT64_MAX

// Identifier for clients.
// Not used in this file but other classes which includes this file needs it.
typedef uint64_t ClientID;
#define CLIENT_ID_NULL UINT64_MAX

typedef uint64_t LobbyID;
#define LOBBY_ID_NULL UINT64_MAX

inline std::string asString(ESteamNetworkingConnectionState state)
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

// ----------  Structs ----------------------

// enum is used as a global identifier for external messages produced through NetworkObjectIdentifier class.
enum ExternalMessageTypes : int {
	RequestToClaimShard,
	RequestToClaimShardResponse
};

enum ClientGameState
{
	offline,		// sandbox/main menu
	disconnected,	// used for pop when losing connection
	lobbyList,
	lobby,
	countdown,
	loadingGame,
	inGame,
	spectateGame,
	scoreboard
};

enum class ClientPlayerType : uint8_t {
	None,
	Player,
	Spectator
};

struct TeamColors
{
	static const size_t nrOfColors = 8;
	float3 red = float3(.91f, .23f, .23f);
	float3 green = float3(.57f, .86f, .41f);
	float3 blue = float3(.56f, .83f, .99f);
	float3 yellow = float3(.97f, .76f, .17f);
	float3 cyan = float3(.10f, .69f, .61f);
	float3 orange = float3(.98f, .42f, .11f);
	float3 pink = float3(.93f, .50f, .60f);
	float3 purple = float3(.66f, .52f, .95f);
	std::array<float3, nrOfColors> m_colorList = { red, green, blue, yellow, cyan, orange, pink, purple };
	std::string m_teamNames[nrOfColors] = { "TEAM RED", "TEAM GREEN", "TEAM BLUE", "TEAM YELLOW", "TEAM CYAN", "TEAM ORANGE", "TEAM PINK", "TEAM PURPLE" };
};

struct PlayerLoadoutInfo {
	ExplosionToolType m_explosionToolType;
	MeleeToolType m_meleeToolType;
	MovementToolType m_movementToolType;
	ScannerToolType m_scannerToolType;
};

struct NetworkPowerup
{
	enum MessageType {
		Spawn,
		Claim,
		Activate
	} messageType = Spawn;
	NetworkID networkId = NETWORK_ID_NULL;
	ClientID claimId = CLIENT_ID_NULL;
	float3 position;
	int type = -1;
};

struct NetworkPowerupBox
{
	NetworkID networkId = NETWORK_ID_NULL;
	int dmg = 0;
	int health = 60;
	float3 position = float3(0, 0, 0); // not used
	int type = 0;
};

struct NetworkDecor
{
	int decorId = -1; // not generated from NetworkIdSystem
	bool byBomb = true; // what was it destroyed by? bomb or pick
};

enum PowerupType
{
	Cluster,
	FastPick,
	QuickGrapple,
	EnemyOnScanner,
	LENGTH
};

enum class GameModeType : uint8_t {
	None,
	FreeForAll,
	Teams,
	LENGTH
};

enum class MatchmakeGamemodeType : uint8_t {
	FFA4P,
	FFA8P,
	Teams2,
	Teams4,
	LENGTH
};

struct MatchmakingSearchInfo {
	std::bitset<static_cast<uint8_t>(MatchmakeGamemodeType::LENGTH)> searchFlags;
};
inline DataStream& operator << (DataStream& packet, const MatchmakingSearchInfo& data)
{
	for (size_t i = 0; i < data.searchFlags.size(); i++)
		packet << data.searchFlags[i];
	return packet;
}
inline DataStream& operator >>(DataStream& packet, MatchmakingSearchInfo& data)
{
	for (size_t i = 0; i < data.searchFlags.size(); i++) {
		bool bit;
		packet >> bit;
		data.searchFlags[i] = bit;
	}
	return packet;
}

namespace NetShared
{
	struct ClaimedMineralShard {
		ClientID clientId_claimer = CLIENT_ID_NULL; // player that picked up mineral
		int nrOfMinerals = 0; // value received from pickup
	};
	inline DataStream& operator << (DataStream& packet, const NetShared::ClaimedMineralShard& data)
	{
		packet << data.clientId_claimer;
		packet << data.nrOfMinerals;
		return packet;
	}
	inline DataStream& operator >>(DataStream& packet, NetShared::ClaimedMineralShard& data)
	{
		packet >> data.clientId_claimer;
		packet >> data.nrOfMinerals;
		return packet;
	}

	struct ClaimedBagScore {
		ClientID clientId_claimer = CLIENT_ID_NULL;
		int score = 0;
	};
	inline DataStream& operator << (DataStream& packet, const NetShared::ClaimedBagScore& data)
	{
		packet << data.clientId_claimer;
		packet << data.score;
		return packet;
	}
	inline DataStream& operator >>(DataStream& packet, NetShared::ClaimedBagScore& data)
	{
		packet >> data.clientId_claimer;
		packet >> data.score;
		return packet;
	}

	struct DepositBankScore {
		ClientID clientId_claimer = CLIENT_ID_NULL;
		int bankId = 0;
		int score = 0;
	};
	inline DataStream& operator << (DataStream& packet, const NetShared::DepositBankScore& data)
	{
		packet << data.clientId_claimer;
		packet << data.bankId;
		packet << data.score;
		return packet;
	}
	inline DataStream& operator >>(DataStream& packet, NetShared::DepositBankScore& data)
	{
		packet >> data.clientId_claimer;
		packet >> data.bankId;
		packet >> data.score;
		return packet;
	}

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


	struct PlayerDrop
	{
		float3 position = float3(0, 0, 0);
		int score = 0;
		NetworkID dropId = NETWORK_ID_NULL;
		ClientID sourceId = CLIENT_ID_NULL;
		ClientID recieverId = CLIENT_ID_NULL;
		bool active = false;
		bool remove = false;
	};

	struct MineralDamage
	{
		ClientID playerId = CLIENT_ID_NULL;
		NetworkID mineralId = NETWORK_ID_NULL;
		int dmg = 0;
	};

	enum class LeaveGroupCause : uint8_t {
		Voluntary,
		HostKicked,
		ServerKicked
	};
	enum class GroupStatus : uint8_t {
		Idling,
		Searching,
		InLobby,
		InGame,
		LENGTH
	};
	struct GroupMember {
		ClientID clientId = CLIENT_ID_NULL;
		std::wstring name;
	};
	struct GroupInfo {
		GroupID id = GROUP_ID_NULL;
		GroupStatus status = GroupStatus::Idling;
		size_t nrOfMembers = 0;
		GroupMember members[MAX_PLAYERS_LOBBY];
	};

	struct LobbySettings
	{
		bool lockedSettings = false;
		int gameTime = 10;
		int pointsGoal = 100;	//Default value only used for sandbox, gets overwritten everywhere else.
		int wormCount = 1;
		int mineralDensity = 12;
		float mapsize = 20;
		int hotSpotFrequency = 60;
		int powerUpFrequency = 8;
		uint32_t seed = rand();
		bool teams = false;
		int playerCapacity = 0;
	};

	struct LobbyInfo
	{
		std::wstring name;
		bool inLobby = false;
		LobbyID lobbyId = LOBBY_ID_NULL;
		int nrOfPlayers = 0;
		int nrOfMaxPlayers = 0;
		int nrOfSpectators = 0;
		bool lockedSettings = false;
		GameModeType gamemode = GameModeType::None;

		bool operator==(const LobbyInfo& data) {
			return (name == data.name &&
				inLobby == data.inLobby &&
				lobbyId == data.lobbyId &&
				nrOfPlayers == data.nrOfPlayers &&
				nrOfMaxPlayers == data.nrOfMaxPlayers &&
				nrOfSpectators == data.nrOfSpectators &&
				lockedSettings == data.lockedSettings &&
				gamemode == data.gamemode);
		}
	};

	struct LobbyCreationInfo
	{
		std::wstring name = L"Lobby";
		size_t playerCapacity = 8;
		bool isPrivate = false;
		bool isCustom = true;
		GameModeType gamemode = GameModeType::FreeForAll;
	};

	enum DamageType
	{
		Pickaxe,
		Dynamite,
		Bug,
		Max
	};

	struct AnimationEvent
	{
		ClientID playerId = CLIENT_ID_NULL;
		float animationSpeed = 0;
		enum AnimationType
		{
			OTPose,			// 0
			Die,			// 1
			Falling,		// 2
			Grapple,		// 3
			Idle,			// 4
			IdleNoseScratch,// 5
			Jump,			// 6
			Landing,		// 7
			JumpStart,		// 8
			Dig,			// 9
			No,				// 10
			Yes,			// 11
			Pose,			// 12
			Sprint,			// 13
			TakeDamage,		// 14
			Wave,			// 15
			Dance,			// 16
			Throw,			// 17
			Deposit			// 18

		} type = OTPose;
	};
};

struct ClientToServer
{
	// This enum is used to fullfill functionality for NetworkObjectIdentifier class and the LobbyMessage::GeneralBroadcast network message.
	enum NetworkMessageDestination : uint8_t {
		Host, // message is delivered only to host of network object
		Clients, // message is delivered only to clients of network object
		All // message is delivered to everyone
	};

	enum class Message : INT32 {
		LoadedGame,

		GeneralBroadcast,

		Forward
	};

	enum class ServerMessage : INT32
	{
		//IN_SERVER
		SetName,		//Sent when the player wants to change name.
		JoinLobby,
		CreateLobby,
		GetLobbyList,
		JoinAsSpectator,
		CreateGroup,
		JoinGroup,
		LeaveGroup,
		FollowGroup,
		JoinMatchmaking,
		LeaveMatchmaking,
		MessageToLobby,
	};
	enum class LobbyMessage : INT32 {
		//IN_LOBBY
		LeaveLobby,
		SetReady,		//Ready check in lobby.
		SetColor,		//Sent when the player wants to change color.
		Loaded,			//Sent when the player is done loading the map.
		SetGameTime,
		SetPointsToWin,
		SetWormCount,
		SetMineralDensity,
		SetMapSize,
		SetSeed,
		SetTeams,
		SetPowerUpFrequency,
		SetHotSpotFrequency,
		GetHistory,
		AddBot,
		//IN_GAME
		Chat,
		PlayerData_UDP,
		Damage,
		Drop,
		Mineral,
		Ping,
		Score,
		Deposit,
		Dig,
		Respawn,
		DamagePowerupBox,
		DamageDecor,
		PowerUpEvent,
		ClaimedMineralShard,
		TerrainDestruction,

		GeneralBroadcast,
		SceneBroadcast
	};

	struct PlayerDamage
	{
		float dmg = 0.f;
		ClientID targetID = CLIENT_ID_NULL;
		ClientID damageSourceID = CLIENT_ID_NULL;
		NetShared::DamageType damageType = NetShared::DamageType::Pickaxe;
		float3 knockback;
	};

	/*
	* struct PlayerBomb
	{
		int bombId = -1;
		int ownerId = -1;
		float3 position = float3(0, 0, 0);
		float3 rotation = float3(0, 0, 0);
		bool exploded = false;
	};
	*/

	/*
	struct MineralDropData
	{
		int mineralId = -1;
		int ownerId = -1;
		std::string modelName = "";
		float3 color = float3(1, 1, 1);
		float3 position = float3(0, 0, 0);
		float3 rotation = float3(0, 0, 0);
		bool claimed = false;
	};
	*/

};

struct ServerToClient
{
	enum class Message : INT32 {
		AllocNetworkRangeId,
		StartMatch,

		GeneralBroadcast,

		// In match messages (This is not an optimal solution and functionality should be moved to network objects)
		SyncTerrainDestruction
	};

	enum packageType : INT32
	{
		//IN_SERVER
		AllocNetworkRangeId,
		LobbyId,
		SpectateLobby,
		UpdateGroup, // join or update group
		LeaveGroup,
		MatchmakingInfo,
		JoinedMatchmaking,
		LeftMatchmaking,
		//IN_LOBBY
		LobbyList,
		LobbySettings,
		History,
		LeaveLobby,
		StartCountdown,
		//IN_GAME
		Chat,
		TimeLimit,
		Mineral,
		GameOver,
		ScoreBoard,
		Loaded,
		Drop,
		Ping,
		ReadyData,
		ClientTypeTransfer,
		LobbySpectators,
		PlayerData,
		Dig,
		TerrainDestruction,
		KillfeedData,
		PowerupBoxEvent,
		PowerupEvent,
		DamageDecorEvent,
		Animation,
		NotifyPlayerDamage,
		ClaimedMineralShard,
		MoveBank,
		BankInventory,

		GeneralBroadcast,
		SceneBroadcast
	};

	struct ScoreBoardData
	{
		std::string name;
		float3 color;
		float ping = 0.f;
		int inventory = 0;
		int bank = 0;
		ClientID id = CLIENT_ID_NULL;
	};

	struct ReadySet
	{
		ClientID playerId;
		bool readyState;
		std::wstring name;
		float3 color;

		ReadySet(ClientID id = CLIENT_ID_NULL, bool _readyState = false, std::wstring _name = L"Player", float3 _color = float3(1.0f))
		{
			playerId = id;
			readyState = _readyState;
			name = _name;
			color = _color;
		}
	};
	struct LobbySpectator {
		ClientID playerId;
		std::wstring name;

		LobbySpectator(ClientID id = CLIENT_ID_NULL, std::wstring _name = L"Player")
		{
			playerId = id;
			name = _name;
		}
	};

	struct ScoreBoardEntry
	{
		std::string playerName = "";
		int bankedScore = -1;
		int inventoryScore = -1; //Tie breaker
		ClientID id = CLIENT_ID_NULL;
		float3 color;
		int kills = -1;
		int deaths = -1;
	};

	struct Killfeed
	{
		std::string killer;
		std::string victim;
		NetShared::DamageType damageType;
		int mineralsDropped;

		Killfeed(std::string _killer = "killer", std::string _victim = "victim", NetShared::DamageType _damageType = NetShared::DamageType::Max, int _mineralsDropped = 0)
		{
			killer = _killer;
			victim = _victim;
			damageType = _damageType;
			mineralsDropped = _mineralsDropped;
		}
	};

	struct MatchmakingClientInfo {
		float timeInQueue = 0;
		size_t queuedPlayers = 0;
		float expectedQueueTime = 0;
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

struct PlayerData
{
public:
	ClientID playerId = CLIENT_ID_NULL;
	bool isBot = false;
	std::string playerName;
	float3 positions;
	float3 directions;
	DirectX::SimpleMath::Quaternion rotation;
	float health = 0.0f;
	bool dead = false;
	int scoreInventory = 0;
	int scoreBank = 0;
	double pingTime = 0.0;
	float3 color;

	GrappleData gd;
	NetShared::AnimationEvent anim;
};

struct ClientInformation
{
	LobbyID lobbyIndex = LOBBY_ID_NULL;
	ClientID clientId = CLIENT_ID_NULL;
	float3 position;
	DirectX::SimpleMath::Quaternion rotation;
	float3 color;
	GrappleData gd;
	NetShared::AnimationEvent animation;
};

//Other players
struct Enemy
{
	ClientID id = CLIENT_ID_NULL;
	bool isBot = false;
	std::string name;
	float health = 0.f;
	bool dead = false;
	int scoreInventory = 0;
	int scoreBank = 0;
	float3 pos;
	DirectX::SimpleMath::Quaternion rot;
	float3 dir;
	float3 color;
	GrappleData gd;
	NetShared::AnimationEvent animation;
	double ping = 0.;

	Enemy operator=(const PlayerData& playerData)
	{
		id = playerData.playerId;
		isBot = playerData.isBot;
		name = playerData.playerName;
		health = playerData.health;
		dead = playerData.dead;
		scoreInventory = playerData.scoreInventory;
		scoreBank = playerData.scoreBank;
		pos = playerData.positions;
		rot = playerData.rotation;
		dir = playerData.directions;
		color = playerData.color;
		gd = playerData.gd;
		animation = playerData.anim;
		ping = playerData.pingTime;
		return *this;
	}
};

//Operator for float3
inline DataStream& operator <<(DataStream& packet, const float3& f3) { packet << f3.x << f3.y << f3.z; return packet; }
inline DataStream& operator >>(DataStream& packet, float3& f3) { packet >> f3.x >> f3.y >> f3.z; return packet; }
inline DataStream& operator <<(DataStream& packet, const DirectX::SimpleMath::Quaternion& q) { packet << q.x << q.y << q.z << q.w; return packet; }
inline DataStream& operator >>(DataStream& packet, DirectX::SimpleMath::Quaternion& q) { packet >> q.x >> q.y >> q.z >> q.w; return packet; }

//Operator for packing vector in packets
template<class T>
inline DataStream& operator <<(DataStream& packet, const std::vector<T>& vector)
{
	size_t size = vector.size();
	packet << size;
	for (size_t i = 0; i < vector.size(); i++)
		packet << vector[i];
	return packet;
}

//Operator for unpacking vector from packets
template<class T>
inline DataStream& operator >>(DataStream& packet, std::vector<T>& vector)
{
	size_t size;
	packet >> size;
	vector.resize(size);
	for (size_t i = 0; i < size; i++)
		packet >> vector[i];
	return packet;
}

//--TCP_ServerMessage
inline DataStream& operator << (DataStream& packet, const ClientToServer::ServerMessage& data)
{
	packet << static_cast<int>(data);
	return packet;
}
inline DataStream& operator >>(DataStream& packet, ClientToServer::ServerMessage& data)
{
	int i;
	packet >> i;
	data = static_cast<ClientToServer::ServerMessage>(i);
	return packet;
}
//--TCP_LobbyMessage
inline DataStream& operator << (DataStream& packet, const ClientToServer::LobbyMessage& data)
{
	packet << static_cast<int>(data);
	return packet;
}
inline DataStream& operator >>(DataStream& packet, ClientToServer::LobbyMessage& data)
{
	int i;
	packet >> i;
	data = static_cast<ClientToServer::LobbyMessage>(i);
	return packet;
}

//--AnimationEvent
inline DataStream& operator << (DataStream& packet, const NetShared::AnimationEvent& data)
{
	packet << data.playerId;
	packet << data.animationSpeed;
	packet << static_cast<int>(data.type);
	return packet;
}
inline DataStream& operator >>(DataStream& packet, NetShared::AnimationEvent& data)
{
	packet >> data.playerId;
	packet >> data.animationSpeed;
	int i;
	packet >> i;
	data.type = static_cast<NetShared::AnimationEvent::AnimationType>(i);
	return packet;
}

//--PlayerDamageEvent
inline DataStream& operator << (DataStream& packet, const ClientToServer::PlayerDamage& data)
{
	packet << data.dmg;
	packet << data.targetID;
	packet << data.damageSourceID;
	packet << (UINT)data.damageType;
	packet << data.knockback;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, ClientToServer::PlayerDamage& data)
{
	UINT temp;
	packet >> data.dmg;
	packet >> data.targetID;
	packet >> data.damageSourceID;
	packet >> temp;
	packet >> data.knockback;
	data.damageType = (NetShared::DamageType)temp;
	return packet;
}

//--MineralDamageEvent
inline DataStream& operator << (DataStream& packet, const NetShared::MineralDamage& data)
{
	packet << data.playerId;
	packet << data.mineralId;
	packet << data.dmg;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, NetShared::MineralDamage& data)
{
	packet >> data.playerId;
	packet >> data.mineralId;
	packet >> data.dmg;
	return packet;
}

//--lobbySettings
inline DataStream& operator << (DataStream& packet, const NetShared::LobbySettings& data)
{
	packet << data.lockedSettings;
	packet << data.gameTime;
	packet << data.pointsGoal;
	packet << data.wormCount;
	packet << data.mineralDensity;
	packet << data.mapsize;
	packet << data.hotSpotFrequency;
	packet << data.powerUpFrequency;
	packet << data.seed;
	packet << data.teams;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, NetShared::LobbySettings& data)
{
	packet >> data.lockedSettings;
	packet >> data.gameTime;
	packet >> data.pointsGoal;
	packet >> data.wormCount;
	packet >> data.mineralDensity;
	packet >> data.mapsize;
	packet >> data.hotSpotFrequency;
	packet >> data.powerUpFrequency;
	packet >> data.seed;
	packet >> data.teams;
	return packet;
}
inline bool operator!=(NetShared::LobbySettings& left, NetShared::LobbySettings& right)
{
	bool different = false;
	if (left.lockedSettings != right.lockedSettings ||
		left.gameTime != right.gameTime ||
		left.mapsize != right.mapsize ||
		left.hotSpotFrequency != right.hotSpotFrequency ||
		left.powerUpFrequency != right.powerUpFrequency ||
		left.mineralDensity != right.mineralDensity ||
		left.pointsGoal != right.pointsGoal ||
		left.wormCount != right.wormCount ||
		left.seed != right.seed ||
		left.teams != right.teams)
	{
		different = true;
	}
	return different;
}
// Group Member
inline DataStream& operator<<(DataStream& packet, const NetShared::GroupMember& data)
{
	packet << data.clientId;
	packet << data.name;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, NetShared::GroupMember& data)
{
	packet >> data.clientId;
	packet >> data.name;
	return packet;
}
// Group Info
inline DataStream& operator<<(DataStream& packet, const NetShared::GroupInfo& data)
{
	packet << data.id;
	packet << (uint8_t)data.status;
	packet << data.nrOfMembers;
	for (size_t i = 0; i < ARRAYSIZE(data.members); i++)
		packet << data.members[i];
	return packet;
}
inline DataStream& operator >>(DataStream& packet, NetShared::GroupInfo& data)
{
	packet >> data.id;
	uint8_t status;
	packet >> status;
	data.status = (NetShared::GroupStatus)status;
	packet >> data.nrOfMembers;
	for (size_t i = 0; i < ARRAYSIZE(data.members); i++)
		packet >> data.members[i];
	return packet;
}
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
//--DropEvent
inline DataStream& operator << (DataStream& packet, const NetShared::PlayerDrop& data)
{
	packet << data.position;
	packet << data.score;
	packet << data.dropId;
	packet << data.sourceId;
	packet << data.recieverId;
	packet << data.active;
	packet << data.remove;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, NetShared::PlayerDrop& data)
{
	packet >> data.position;
	packet >> data.score;
	packet >> data.dropId;
	packet >> data.sourceId;
	packet >> data.recieverId;
	packet >> data.active;
	packet >> data.remove;
	return packet;
}
// MatchmakingClientInfo
inline DataStream& operator<<(DataStream& packet, const ServerToClient::MatchmakingClientInfo& data)
{
	packet << data.timeInQueue;
	packet << data.queuedPlayers;
	packet << data.expectedQueueTime;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, ServerToClient::MatchmakingClientInfo& data)
{
	packet >> data.timeInQueue;
	packet >> data.queuedPlayers;
	packet >> data.expectedQueueTime;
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

//--SCM_PackageType
inline DataStream& operator << (DataStream& packet, const ServerToClient::packageType& data)
{
	int i = static_cast<int>(data);
	packet << i;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, ServerToClient::packageType& data)
{
	int i;
	packet >> i;
	data = static_cast<ServerToClient::packageType>(i);
	return packet;
}

//PowerupEvent
inline DataStream& operator << (DataStream& packet, const NetworkPowerup& data)
{
	packet << (int)data.messageType;
	packet << data.networkId;
	packet << data.claimId;
	packet << data.position;
	packet << static_cast<int>(data.type);
	return packet;
}
inline DataStream& operator >>(DataStream& packet, NetworkPowerup& data)
{
	int type;
	packet >> type;
	data.messageType = (NetworkPowerup::MessageType)type;
	packet >> data.networkId;
	packet >> data.claimId;
	packet >> data.position;
	packet >> data.type;
	return packet;
}

//PowerupEventBox
inline DataStream& operator << (DataStream& packet, const NetworkPowerupBox& data)
{
	packet << data.networkId;
	packet << data.dmg;
	packet << data.health;
	packet << data.position;
	packet << data.type;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, NetworkPowerupBox& data)
{
	packet >> data.networkId;
	packet >> data.dmg;
	packet >> data.health;
	packet >> data.position;
	packet >> data.type;
	return packet;
}

//DecorEvent
inline DataStream& operator << (DataStream& packet, const NetworkDecor& data)
{
	packet << data.decorId;
	packet << data.byBomb;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, NetworkDecor& data)
{
	packet >> data.decorId;
	packet >> data.byBomb;
	return packet;
}

//LobbyList
inline DataStream& operator << (DataStream& packet, const NetShared::LobbyInfo& data)
{
	packet << data.name;
	packet << data.inLobby;
	packet << data.lobbyId;
	packet << data.nrOfPlayers;
	packet << data.nrOfMaxPlayers;
	packet << data.nrOfSpectators;
	packet << data.lockedSettings;
	packet << (uint8_t)data.gamemode;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, NetShared::LobbyInfo& data)
{
	packet >> data.name;
	packet >> data.inLobby;
	packet >> data.lobbyId;
	packet >> data.nrOfPlayers;
	packet >> data.nrOfMaxPlayers;
	packet >> data.nrOfSpectators;
	packet >> data.lockedSettings;
	uint8_t gamemode;
	packet >> gamemode;
	data.gamemode = (GameModeType)gamemode;
	return packet;
}
inline bool operator==(const NetShared::LobbyInfo& left, const NetShared::LobbyInfo& right)
{
	return (left.name == right.name &&
		left.inLobby == right.inLobby &&
		left.lobbyId == right.lobbyId &&
		left.nrOfPlayers == right.nrOfPlayers &&
		left.nrOfMaxPlayers == right.nrOfMaxPlayers &&
		left.nrOfSpectators == right.nrOfSpectators &&
		left.lockedSettings == right.lockedSettings &&
		left.gamemode == right.gamemode);
}

// Lobby Creation Info
inline DataStream& operator << (DataStream& packet, const NetShared::LobbyCreationInfo& data)
{
	packet << data.name;
	packet << data.playerCapacity;
	packet << data.isPrivate;
	packet << data.isCustom;
	packet << (uint8_t)data.gamemode;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, NetShared::LobbyCreationInfo& data)
{
	packet >> data.name;
	packet >> data.playerCapacity;
	packet >> data.isPrivate;
	packet >> data.isCustom;
	uint8_t gamemode;
	packet >> gamemode;
	data.gamemode = (GameModeType)gamemode;
	return packet;
}

/*//ScoreBoard
inline DataStream& operator << (DataStream& packet, const ServerToClient::ScoreBoardData& data)
{
	packet << data.name;
	packet << data.color;
	packet << data.ping;
	packet << data.inventory;
	packet << data.bank;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, ServerToClient::ScoreBoardData& data)
{
	packet >> data.name;
	packet >> data.color;
	packet >> data.ping;
	packet >> data.inventory;
	packet >> data.bank;
	return packet;
}*/


//ReadySet
inline DataStream& operator << (DataStream& packet, const ServerToClient::ReadySet& data)
{
	packet << data.playerId;
	packet << data.readyState;
	packet << data.name;
	packet << data.color;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, ServerToClient::ReadySet& data)
{
	packet >> data.playerId;
	packet >> data.readyState;
	packet >> data.name;
	packet >> data.color;
	return packet;
}

//LobbySpectator
inline DataStream& operator<<(DataStream& packet, const ServerToClient::LobbySpectator& data)
{
	packet << data.playerId;
	packet << data.name;
	return packet;
}
inline DataStream& operator>>(DataStream& packet, ServerToClient::LobbySpectator& data)
{
	packet >> data.playerId;
	packet >> data.name;
	return packet;
}

//ScoreBoardEntry
inline DataStream& operator << (DataStream& packet, const ServerToClient::ScoreBoardEntry& data)
{
	packet << data.playerName;
	packet << data.bankedScore;
	packet << data.inventoryScore;
	packet << data.id;
	packet << data.color;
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
	packet >> data.color;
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
		left.color != right.color ||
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

// PlayerLoadoutInfo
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

//Operator for ClientInformation
inline DataStream& operator <<(DataStream& packet, const ClientInformation& ci)
{
	return packet << ci.lobbyIndex << ci.clientId << ci.position << ci.rotation << ci.color << ci.gd << ci.animation;
}
inline DataStream& operator >>(DataStream& packet, ClientInformation& ci)
{
	return packet >> ci.lobbyIndex >> ci.clientId >> ci.position >> ci.rotation >> ci.color >> ci.gd >> ci.animation;
}

//Operator for PlayerData
inline DataStream& operator <<(DataStream& packet, const PlayerData& pd)
{
	packet << pd.playerId << pd.isBot << pd.playerName << pd.positions << pd.directions << pd.rotation << pd.health << pd.dead << pd.scoreInventory << pd.scoreBank << pd.pingTime << pd.color << pd.gd << pd.anim;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, PlayerData& pd)
{
	packet >> pd.playerId >> pd.isBot >> pd.playerName >> pd.positions >> pd.directions >> pd.rotation >> pd.health >> pd.dead >> pd.scoreInventory >> pd.scoreBank >> pd.pingTime >> pd.color >> pd.gd >> pd.anim;
	return packet;
}