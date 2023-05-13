#pragma once

#include "Timer.h"

//Albin - 79.138.39.73 or 192.168.0.196
//Filip - 192.168.0.14 or 188.148.27.120
//Simon - 85.24.169.68 or 192.168.2.221/192.168.2.253/192.168.2.214 for private testing
#define SERVER_PORT 25565
#define	MAX_PLAYERS_LOBBY 8

typedef int GroupId; // Client Group Identifier

// ----------  Structs ----------------------

class GameClientConnection
{
private:
	std::shared_ptr<sf::TcpSocket> m_receiverSocket;
	std::shared_ptr<sf::TcpSocket> m_senderSocket;
	int m_clientId = -1;
	std::string m_name;

	GroupId m_groupId = -1;

	sf::IpAddress m_ip;
	unsigned short m_port = -1;
	bool m_udpActive = true;

	std::shared_ptr<std::thread> m_receiverThread; // receive packets thread
	bool m_connected = false;

	//Queue with packets to send
	std::shared_ptr<std::queue<sf::Packet>> m_outGoingQueue;
	std::shared_ptr<std::mutex> m_outGoingMutex;
	std::shared_ptr<std::thread> m_senderThread;
	std::shared_ptr<bool> m_senderThreadAlive;

	//Thread management
	std::shared_ptr<std::condition_variable> m_fence;
	std::mutex m_workMutex;

private:
	void sendMessageForThread() {
#if DEV_MODE
		std::cout << "Thread(" << std::hex << std::this_thread::get_id() << std::dec << ") sending clientId " << m_clientId << std::endl;
#endif
		Timer loopTimer;
		while (*m_senderThreadAlive)
		{

			while (m_connected && m_outGoingQueue->size() > 0)
			{

				sf::Socket::Status status = m_senderSocket->send(m_outGoingQueue->front());

				switch (status)
				{
				case sf::Socket::Done:
					m_outGoingMutex->lock();
					m_outGoingQueue->pop();
					m_outGoingMutex->unlock();
					break;
				case sf::Socket::NotReady:
					break;
				case sf::Socket::Partial:
					while (status == sf::Socket::Partial)
					{
						status = m_senderSocket->send(m_outGoingQueue->front());
					}
					switch (status)
					{
					case sf::Socket::Done:
						m_outGoingMutex->lock();
						m_outGoingQueue->pop();
						m_outGoingMutex->unlock();
						break;
					case sf::Socket::NotReady:
						break;
					case sf::Socket::Disconnected:
						std::cout << "Client " << m_clientId << " disconnected while sending messages" << std::endl;
						m_connected = false;
						break;
					case sf::Socket::Error:
						break;
					default:
						break;
					}
					break;
				case sf::Socket::Disconnected:
					std::cout << "Client " << m_clientId << " disconnected while sending messages" << std::endl;
					m_connected = false;
					break;
				case sf::Socket::Error:
					break;
				default:
					break;
				}
			}
			{
				//Lock that unlocks when falling out of scope (Might be super heavy to run)
				std::unique_lock<std::mutex> lock(m_workMutex);
				m_fence->wait(lock, [this] {return m_outGoingQueue->size() > 0 || !*m_senderThreadAlive; });
			}

		}
	}

public:
	void setName(std::string name) {
		m_name = name;
	}
	void setId(int id) {
		m_clientId = id;
	}
	void setGroup(GroupId gid) {
		m_groupId = gid;
	}
	GroupId getGroup() const {
		return m_groupId;
	}
	void setIpAndPort(sf::IpAddress ip, unsigned short port) {
		m_ip = ip;
		m_port = port;
	}
	void setFence(std::shared_ptr<std::condition_variable> fence) {
		m_fence = fence;
	}
	void setUDPState(bool active) {
		m_udpActive = active;
	}
	void setReceiverThread(std::shared_ptr<std::thread> thread) { m_receiverThread = thread; }

	std::shared_ptr<sf::TcpSocket> getReceiverSocket() const { return m_receiverSocket; }
	std::shared_ptr<sf::TcpSocket> getSenderSocket() const { return m_senderSocket; }
	std::string getName() const { return m_name; }
	std::wstring getWideName() const {
		std::wstring name(m_name.begin(), m_name.end());
		return name;
	}
	int getId() const { return m_clientId; }
	sf::IpAddress getIp() const { return m_ip; }
	unsigned short getPort() const { return m_port; }
	bool isUDPActive() const { return m_udpActive; }
	bool isConnected() const { return m_connected; }

	void sendPacket(sf::Packet packet)
	{
		m_outGoingMutex->lock();
		m_outGoingQueue->push(packet);
		m_outGoingMutex->unlock();
		m_fence->notify_all();
	}
	sf::Socket::Status receivePacket(sf::Packet& packet) {
		return m_receiverSocket->receive(packet);
	}

	void startSenderThread() {
		m_senderThread = std::make_shared<std::thread>(&GameClientConnection::sendMessageForThread, this);
	}

	void connect(int id, std::shared_ptr<sf::TcpSocket> senderSocket, std::shared_ptr<sf::TcpSocket> receiverSocket) {
		m_clientId = id;
		m_senderSocket = senderSocket;
		m_receiverSocket = receiverSocket;
		m_connected = true;
	}
	void disconnect() {
		m_connected = false;
		*m_senderThreadAlive = false;
		m_fence->notify_all();
		m_receiverThread->join();
		m_receiverThread.reset();
		m_senderThread->join();
		m_senderThread.reset();
		m_senderSocket->disconnect();
		m_receiverSocket->disconnect();
	}
	void disableConnection() {
		m_connected = false;
	}

	GameClientConnection() {
		m_outGoingQueue = std::make_shared<std::queue<sf::Packet>>();
		m_outGoingMutex = std::make_shared<std::mutex>();
		m_senderThreadAlive = std::make_shared<bool>(true);
		m_fence = std::make_shared<std::condition_variable>();
	}
	~GameClientConnection() {
		*m_senderThreadAlive = false;
		m_fence->notify_all();
	}
};

struct ServerClient
{
	std::shared_ptr<sf::TcpSocket> cReceiverSocket;
	std::shared_ptr<sf::TcpSocket> cSenderSocket;
	//std::shared_ptr<sf::UdpSocket> cUdpSocket;
	std::string cName = "Player";
	int clientId = NULL;

	std::shared_ptr<std::thread> cThread;
	bool cConnected = false;

	sf::SocketSelector m_selector;

	//Queue with packets to send
	std::shared_ptr<std::queue<sf::Packet>> cOutGoingQueue;
	std::shared_ptr<std::mutex> cOutGoingMutex;
	std::shared_ptr<std::thread> cSenderThread;
	std::shared_ptr<bool> cThreadAlive;

	//Thread management
	std::shared_ptr<std::condition_variable> cFence;
	std::mutex cWorkMutex;

	void sendPacket(sf::Packet packet)
	{
		cOutGoingMutex->lock();
		cOutGoingQueue->push(packet);
		cOutGoingMutex->unlock();
		cFence->notify_all();
	}

	ServerClient() //Oh boy, here we go again
	{
		cOutGoingQueue = std::make_shared<std::queue<sf::Packet>>();
		cOutGoingMutex = std::make_shared<std::mutex>();
		cThreadAlive = std::make_shared<bool>(true);
		cFence = std::make_shared<std::condition_variable>();
	}
	~ServerClient()
	{
		*cThreadAlive = false;
		cFence->notify_all();
	}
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
	float3 m_colorList[nrOfColors] = { red, green, blue, yellow, cyan, orange, pink, purple, };
	std::string m_teamNames[nrOfColors] = { "TEAM RED", "TEAM GREEN", "TEAM BLUE", "TEAM YELLOW", "TEAM CYAN", "TEAM ORANGE", "TEAM PINK", "TEAM PURPLE" };
};

class Spectator
{
private:
	std::shared_ptr<GameClientConnection> m_client;

public:
	std::shared_ptr<GameClientConnection> getClient() const { return m_client; }

	Spectator(std::shared_ptr<GameClientConnection> client) : m_client(client) {}
};

struct NetworkPowerup
{
	int networkId = -1;
	int claimId = -1;
	float3 position;
	int type = 0;
};

struct NetworkPowerupBox
{
	int networkId = -1;
	int dmg = 0;
	int health = 60;
	float3 position = float3(0, 0, 0); // not used
	int type = 0;
};

struct NetworkDecor
{
	int networkId = -1;
	bool byBomb = true; // what was it destroyed by? bomb or pick
};

enum PowerupType
{
	Cluster,
	FastPick,
	QuickGrapple
};

enum class GameModeType : uint8_t {
	None,
	FreeForAll,
	Teams,
	LENGTH
};

struct NetShared
{
	struct PlayerDrop
	{
		float3 position = float3(0, 0, 0);
		int score = 0;
		int dropId = 0;
		int sourceId = 0;
		int recieverId = 0;
		bool active = false;
		bool remove = false;
	};

	struct Explosion
	{
		int explosionId = 0;
		float3 position;
		float radius = 0.1f;
	};

	struct MineralDamage
	{
		int playerId = 0;
		int mineralId = 0;
		int dmg = 0;
	};

	struct PlayerBomb
	{
		int bombId = -1;
		int ownerId = -1;
		float3 position = float3(0, 0, 0);
		DirectX::SimpleMath::Quaternion rotation = DirectX::SimpleMath::Quaternion();
		bool exploded = false;
		float scale = 1;
		float fuseTime = 0;
		bool cluster = false;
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
		InGame
	};
	struct GroupMember {
		int clientId = -1;
		std::wstring name;
	};
	struct GroupInfo {
		int id = -1;
		GroupStatus status = GroupStatus::Idling;
		size_t nrOfMembers = 0;
		GroupMember members[MAX_PLAYERS_LOBBY];
	};

	struct LobbySettings
	{
		bool lockedSettings = false;
		int gameTime = -1;
		int pointsGoal = 100;	//Default value only used for sandbox, gets overwritten everywhere else.
		int wormCount = 1;
		int mineralDensity = -1;
		float mapsize = -1.f;
		int hotSpotFrequency = -1;
		int powerUpFrequency = -1;
		uint32_t seed = rand();
		bool teams = false;
		int nrOfPlayers = 0;
		int playerCapacity = 0;
	};

	struct LobbyInfo
	{
		std::wstring name;
		bool inLobby = false;
		int id = 0;
		int nrOfPlayers = 0;
		int nrOfMaxPlayers = 0;
		int nrOfSpectators = 0;
		bool lockedSettings = false;
		GameModeType gamemode = GameModeType::None;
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
		int playerId;
		float animationSpeed;
		enum AnimationType
		{
			OTPose,
			Die,
			Falling,
			Grapple,
			Idle,
			IdleNoseScratch,
			Jump,
			Landing,
			JumpStart,
			Dig,
			No,
			Yes,
			Pose,
			Sprint,
			TakeDamage,
			Wave,
			Dance,
			Throw,
			Deposit

		} type;
	};

	struct MineralDropData
	{
		int mineralId = -1;
		int ownerId = -1;
		std::string modelName = "";
		float3 color = float3(1, 1, 1);
		float3 position = float3(0, 0, 0);
		DirectX::SimpleMath::Quaternion rotation = DirectX::SimpleMath::Quaternion();
		bool claimed = false;
	};
};

struct ClientToServer
{
	enum packageType
	{
		//IN_SERVER
		JoinLobby,
		LeaveLobby,
		CreateLobby,
		GetLobbyList,
		JoinAsSpectator,
		CreateGroup,
		JoinGroup,
		LeaveGroup,
		GroupRequest,
		//IN_LOBBY
		SetReady,		//Ready check in lobby.
		SetName,		//Sent when the player wants to change name.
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
		//IN_GAME
		Chat,
		ExplosionEvent,
		Damage,
		Drop,
		Mineral,
		Ping,
		Score,
		Deposit,
		Bomb,
		MineralDrop,
		ClaimMineralDrop,
		Dig,
		Respawn,
		DamagePowerupBox,
		DamageDecor,
		ClaimPowerUp,
		Animation,
		LostUDP,
		RegainUDP,

		GeneralBroadcast
	};

	struct Header
	{
		uint8_t lobbyId = UINT8_MAX; //Lobby 255 = UINT8_MAX = Server
		int clientId = 0;
	};

	struct CSM
	{
		Header header;
		sf::Packet packet;
	};

	struct PlayerDamage
	{
		float dmg;
		int targetID;
		int damageSourceID;
		NetShared::DamageType damageType;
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
	enum packageType
	{
		//IN_SERVER
		ClientId,
		LobbyId,
		SpectateLobby,
		UpdateGroup, // join or update group
		LeaveGroup,
		//IN_LOBBY
		LobbyList,
		LobbySettings,
		History,
		//IN_GAME
		Chat,
		TimeLimit,
		Explosion,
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
		MineralDropStream,
		KillfeedData,
		PowerupBoxEvent,
		PowerupEvent,
		DamageDecorEvent,
		Animation,
		ShardClaimed,

		GeneralBroadcast
	};

	struct Header
	{
		uint8_t lobbyId = UINT8_MAX; //Lobby 255 = UINT8_MAX = Server
		int clientId = 0;
	};

	struct SCM
	{
		Header header;
		sf::Packet packet;
	};

	struct ScoreBoardData
	{
		std::string name;
		float3 color;
		float ping;
		int inventory;
		int bank;
		int id;
	};

	struct ReadySet
	{
		int playerId;
		bool readyState;
		std::wstring name;
		float3 color;

		ReadySet(int id = -1, bool _readyState = false, std::wstring _name = L"Player", float3 _color = float3(1.0f))
		{
			playerId = id;
			readyState = _readyState;
			name = _name;
			color = _color;
		}
	};
	struct LobbySpectator {
		int playerId;
		std::wstring name;

		LobbySpectator(int id = NULL, std::wstring _name = L"Player")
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
		int id = -1;
		float3 color;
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
	int playerId = 0;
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
	std::vector<NetShared::PlayerBomb> bd;
	std::vector<NetShared::MineralDropData> shards;
	NetShared::AnimationEvent anim;
};

struct ClientInformation
{
	uint8_t lobbyIndex = UINT8_MAX;
	int clientId = 0;
	float3 position;
	DirectX::SimpleMath::Quaternion rotation;
	float3 color;
	GrappleData gd;
};

//Other players
struct Enemy
{
	int id = 0;
	std::string name;
	float health;
	bool dead = false;
	int scoreInventory;
	int scoreBank;
	float3 pos;
	DirectX::SimpleMath::Quaternion rot;
	float3 dir;
	float3 color;
	GrappleData gd;
	NetShared::AnimationEvent animation;
};

//Operator for float3
inline sf::Packet& operator <<(sf::Packet& packet, const float3& f3) { packet << f3.x << f3.y << f3.z; return packet; }
inline sf::Packet& operator >>(sf::Packet& packet, float3& f3) { packet >> f3.x >> f3.y >> f3.z; return packet; }
inline sf::Packet& operator <<(sf::Packet& packet, const DirectX::SimpleMath::Quaternion& q) { packet << q.x << q.y << q.z << q.w; return packet; }
inline sf::Packet& operator >>(sf::Packet& packet, DirectX::SimpleMath::Quaternion& q) { packet >> q.x >> q.y >> q.z >> q.w; return packet; }

//Operator for packing vector in packets
template<class T>
inline sf::Packet& operator <<(sf::Packet& packet, const std::vector<T>& vector)
{
	size_t size = vector.size();
	packet << size;
	for (size_t i = 0; i < vector.size(); i++)
		packet << vector[i];
	return packet;
}

//Operator for unpacking vector from packets
template<class T>
inline sf::Packet& operator >>(sf::Packet& packet, std::vector<T>& vector)
{
	size_t size;
	packet >> size;
	vector.resize(size);
	for (size_t i = 0; i < size; i++)
		packet >> vector[i];
	return packet;
}

//--Header
inline sf::Packet& operator << (sf::Packet& packet, const ClientToServer::Header& data)
{
	packet << data.lobbyId;
	packet << data.clientId;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, ClientToServer::Header& data)
{
	packet >> data.lobbyId;
	packet >> data.clientId;
	return packet;
}

//--TCP_PackageType
inline sf::Packet& operator << (sf::Packet& packet, const ClientToServer::packageType& data)
{
	int i = static_cast<int>(data);
	packet << i;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, ClientToServer::packageType& data)
{
	int i;
	packet >> i;
	data = static_cast<ClientToServer::packageType>(i);
	return packet;
}

//--ExplosionData
inline sf::Packet& operator << (sf::Packet& packet, const NetShared::Explosion& data)
{
	packet << data.explosionId;
	packet << data.position;
	packet << data.radius;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, NetShared::Explosion& data)
{
	packet >> data.explosionId;
	packet >> data.position;
	packet >> data.radius;
	return packet;
}

//--AnimationEvent
inline sf::Packet& operator << (sf::Packet& packet, const NetShared::AnimationEvent& data)
{
	packet << data.playerId;
	packet << data.animationSpeed;
	packet << static_cast<int>(data.type);
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, NetShared::AnimationEvent& data)
{
	packet >> data.playerId;
	packet >> data.animationSpeed;
	int i;
	packet >> i;
	data.type = static_cast<NetShared::AnimationEvent::AnimationType>(i);
	return packet;
}

//--PlayerDamageEvent
inline sf::Packet& operator << (sf::Packet& packet, const ClientToServer::PlayerDamage& data)
{
	packet << data.dmg;
	packet << data.targetID;
	packet << data.damageSourceID;
	packet << (UINT)data.damageType;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, ClientToServer::PlayerDamage& data)
{
	UINT temp;
	packet >> data.dmg;
	packet >> data.targetID;
	packet >> data.damageSourceID;
	packet >> temp;
	data.damageType = (NetShared::DamageType)temp;
	return packet;
}

//--MineralDamageEvent
inline sf::Packet& operator << (sf::Packet& packet, const NetShared::MineralDamage& data)
{
	packet << data.playerId;
	packet << data.mineralId;
	packet << data.dmg;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, NetShared::MineralDamage& data)
{
	packet >> data.playerId;
	packet >> data.mineralId;
	packet >> data.dmg;
	return packet;
}

//--PlayerBomb
inline sf::Packet& operator << (sf::Packet& packet, const NetShared::PlayerBomb& data)
{
	packet << data.bombId;
	packet << data.ownerId;
	packet << data.position;
	packet << data.rotation;
	packet << data.exploded;
	packet << data.scale;
	packet << data.fuseTime;
	packet << data.cluster;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, NetShared::PlayerBomb& data)
{
	packet >> data.bombId;
	packet >> data.ownerId;
	packet >> data.position;
	packet >> data.rotation;
	packet >> data.exploded;
	packet >> data.scale;
	packet >> data.fuseTime;
	packet >> data.cluster;
	return packet;
}
//--MineralDropStream
inline sf::Packet& operator << (sf::Packet& packet, const NetShared::MineralDropData& data)
{
	packet << data.mineralId;
	packet << data.ownerId;
	packet << data.modelName;
	packet << data.color;
	packet << data.position;
	packet << data.rotation;
	packet << data.claimed;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, NetShared::MineralDropData& data)
{
	packet >> data.mineralId;
	packet >> data.ownerId;
	packet >> data.modelName;
	packet >> data.color;
	packet >> data.position;
	packet >> data.rotation;
	packet >> data.claimed;
	return packet;
}
//--lobbySettings
inline sf::Packet& operator << (sf::Packet& packet, const NetShared::LobbySettings& data)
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
	packet << data.nrOfPlayers;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, NetShared::LobbySettings& data)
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
	packet >> data.nrOfPlayers;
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
		left.nrOfPlayers != right.nrOfPlayers ||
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
inline sf::Packet& operator<<(sf::Packet& packet, const NetShared::GroupMember& data)
{
	packet << data.clientId;
	packet << data.name;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, NetShared::GroupMember& data)
{
	packet >> data.clientId;
	packet >> data.name;
	return packet;
}
// Group Info
inline sf::Packet& operator<<(sf::Packet& packet, const NetShared::GroupInfo& data)
{
	packet << data.id;
	packet << (uint8_t)data.status;
	packet << data.nrOfMembers;
	for (size_t i = 0; i < ARRAYSIZE(data.members); i++)
		packet << data.members[i];
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, NetShared::GroupInfo& data)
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
//--DropEvent
inline sf::Packet& operator << (sf::Packet& packet, const NetShared::PlayerDrop& data)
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
inline sf::Packet& operator >>(sf::Packet& packet, NetShared::PlayerDrop& data)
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

// ------ // ------ // ----- //

//--SCM_PackageType
inline sf::Packet& operator << (sf::Packet& packet, const ServerToClient::packageType& data)
{
	int i = static_cast<int>(data);
	packet << i;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, ServerToClient::packageType& data)
{
	int i;
	packet >> i;
	data = static_cast<ServerToClient::packageType>(i);
	return packet;
}

//--SCM_Header
inline sf::Packet& operator << (sf::Packet& packet, const ServerToClient::Header& data)
{
	packet << data.lobbyId;
	packet << data.clientId;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, ServerToClient::Header& data)
{
	packet >> data.lobbyId;
	packet >> data.clientId;
	return packet;
}

//PowerupEvent
inline sf::Packet& operator << (sf::Packet& packet, const NetworkPowerup& data)
{
	packet << data.networkId;
	packet << data.claimId;
	packet << data.position;
	packet << static_cast<int>(data.type);
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, NetworkPowerup& data)
{
	packet >> data.networkId;
	packet >> data.claimId;
	packet >> data.position;
	packet >> data.type;
	return packet;
}

//PowerupEventBox
inline sf::Packet& operator << (sf::Packet& packet, const NetworkPowerupBox& data)
{
	packet << data.networkId;
	packet << data.dmg;
	packet << data.health;
	packet << data.position;
	packet << data.type;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, NetworkPowerupBox& data)
{
	packet >> data.networkId;
	packet >> data.dmg;
	packet >> data.health;
	packet >> data.position;
	packet >> data.type;
	return packet;
}

//DecorEvent
inline sf::Packet& operator << (sf::Packet& packet, const NetworkDecor& data)
{
	packet << data.networkId;
	packet << data.byBomb;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, NetworkDecor& data)
{
	packet >> data.networkId;
	packet >> data.byBomb;
	return packet;
}

//LobbyList
inline sf::Packet& operator << (sf::Packet& packet, const NetShared::LobbyInfo& data)
{
	packet << data.name;
	packet << data.inLobby;
	packet << data.id;
	packet << data.nrOfPlayers;
	packet << data.nrOfMaxPlayers;
	packet << data.nrOfSpectators;
	packet << data.lockedSettings;
	packet << (uint8_t)data.gamemode;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, NetShared::LobbyInfo& data)
{
	packet >> data.name;
	packet >> data.inLobby;
	packet >> data.id;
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
		left.id == right.id &&
		left.nrOfPlayers == right.nrOfPlayers &&
		left.nrOfMaxPlayers == right.nrOfMaxPlayers &&
		left.nrOfSpectators == right.nrOfSpectators &&
		left.lockedSettings == right.lockedSettings &&
		left.gamemode == right.gamemode);
}

// Lobby Creation Info
inline sf::Packet& operator << (sf::Packet& packet, const NetShared::LobbyCreationInfo& data)
{
	packet << data.name;
	packet << data.playerCapacity;
	packet << data.isPrivate;
	packet << data.isCustom;
	packet << (uint8_t)data.gamemode;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, NetShared::LobbyCreationInfo& data)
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
inline sf::Packet& operator << (sf::Packet& packet, const ServerToClient::ScoreBoardData& data)
{
	packet << data.name;
	packet << data.color;
	packet << data.ping;
	packet << data.inventory;
	packet << data.bank;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, ServerToClient::ScoreBoardData& data)
{
	packet >> data.name;
	packet >> data.color;
	packet >> data.ping;
	packet >> data.inventory;
	packet >> data.bank;
	return packet;
}*/


//ReadySet
inline sf::Packet& operator << (sf::Packet& packet, const ServerToClient::ReadySet& data)
{
	packet << data.playerId;
	packet << data.readyState;
	packet << data.name;
	packet << data.color;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, ServerToClient::ReadySet& data)
{
	packet >> data.playerId;
	packet >> data.readyState;
	packet >> data.name;
	packet >> data.color;
	return packet;
}

//LobbySpectator
inline sf::Packet& operator<<(sf::Packet& packet, const ServerToClient::LobbySpectator& data)
{
	packet << data.playerId;
	packet << data.name;
	return packet;
}
inline sf::Packet& operator>>(sf::Packet& packet, ServerToClient::LobbySpectator& data)
{
	packet >> data.playerId;
	packet >> data.name;
	return packet;
}

//ScoreBoardEntry
inline sf::Packet& operator << (sf::Packet& packet, const ServerToClient::ScoreBoardEntry& data)
{
	packet << data.playerName;
	packet << data.bankedScore;
	packet << data.inventoryScore;
	packet << data.id;
	packet << data.color;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, ServerToClient::ScoreBoardEntry& data)
{
	packet >> data.playerName;
	packet >> data.bankedScore;
	packet >> data.inventoryScore;
	packet >> data.id;
	packet >> data.color;
	return packet;
}

inline bool operator!=(ServerToClient::ScoreBoardEntry& left, ServerToClient::ScoreBoardEntry& right)
{
	bool different = false;
	if (left.id != right.id ||
		left.playerName != right.playerName ||
		left.bankedScore != right.bankedScore ||
		left.inventoryScore != right.inventoryScore ||
		left.color != right.color)
	{
		different = true;
	}
	return different;
}

//Killfeed
inline sf::Packet& operator << (sf::Packet& packet, const ServerToClient::Killfeed& data)
{
	packet << data.killer;
	packet << data.victim;
	packet << (UINT)data.damageType;
	packet << data.mineralsDropped;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, ServerToClient::Killfeed& data)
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
inline sf::Packet& operator <<(sf::Packet& packet, const GrappleData& gd)
{
	return packet << gd.startGrapple << gd.stopGrapple << gd.grapplePos << gd.grappleDir;
}

inline sf::Packet& operator >>(sf::Packet& packet, GrappleData& gd)
{
	return packet >> gd.startGrapple >> gd.stopGrapple >> gd.grapplePos >> gd.grappleDir;
}

//Operator for ClientInformation
inline sf::Packet& operator <<(sf::Packet& packet, const ClientInformation& ci)
{
	return packet << ci.lobbyIndex << ci.clientId << ci.position << ci.rotation << ci.color << ci.gd;
}
inline sf::Packet& operator >>(sf::Packet& packet, ClientInformation& ci)
{
	return packet >> ci.lobbyIndex >> ci.clientId >> ci.position >> ci.rotation >> ci.color >> ci.gd;
}

//Operator for PlayerData
inline sf::Packet& operator <<(sf::Packet& packet, const PlayerData& pd)
{
	packet << pd.playerId << pd.playerName << pd.positions << pd.directions << pd.rotation << pd.health << pd.dead << pd.scoreInventory << pd.scoreBank << pd.pingTime << pd.color << pd.gd << pd.bd << pd.shards << pd.anim;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, PlayerData& pd)
{
	packet >> pd.playerId >> pd.playerName >> pd.positions >> pd.directions >> pd.rotation >> pd.health >> pd.dead >> pd.scoreInventory >> pd.scoreBank >> pd.pingTime >> pd.color >> pd.gd >> pd.bd >> pd.shards >> pd.anim;
	return packet;
}