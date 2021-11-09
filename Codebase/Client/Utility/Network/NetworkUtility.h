#pragma once

//Albin - 79.138.39.73 or 192.168.0.196
//Filip - 192.168.0.14 or 188.148.27.120
//Simon - 85.24.169.68 or 192.168.2.221/192.168.2.253/192.168.2.214 for private testing
#define SERVER_PORT 25565
#define	MAX_PLAYERS_LOBBY 8

//#define SF_PACK inline sf::Packet& operator << 
//#define SF_UNPACK inline sf::Packet& operator >>

// ----------  Structs ----------------------

struct ClientToServer
{
	enum packageType
	{
		//IN_SERVER
		JoinLobby,
		LeaveLobby,
		GetLobbyList,
		//IN_LOBBY
		SetReady,		//Ready check in lobby.
		SetName,		//Sent when the player wants to change name.
		SetColor,		//Sent when the player wants to change color.
		Loaded,			//Sent when the player is done loading the map.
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
		Dig,
		GrappleEvent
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

	struct Explosion
	{
		int explosionId = 0;
		float3 position;
		float radius = 0.1f;
	};

	struct PlayerDamage
	{
		float dmg;
	};

	struct MineralDamage
	{
		int mineralId = 0;
		int dmg = 0;
	};

	struct PlayerBomb
	{
		int bombId = -1;
		int ownerId = -1;
		float3 position = float3(0, 0, 0);
		float3 rotation = float3(0, 0, 0);
		bool exploded = false;
	};

	struct Grapple
	{
		bool startGrapple = false;
		bool stopGrapple = false;
		float3 grapplePos;
		float3 grappleDir;
	};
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
};

//Operator for packing vector in packets
template<class T>
inline sf::Packet& operator << (sf::Packet& Packet, const std::vector<T>& vector)
{
	Packet << vector.size();
	for (int i = 0; i < vector.size(); i++)
	{
		Packet << vector[i];
	}
	return Packet;
}
//Operator for unpacking vector from packets
template<class T>
inline sf::Packet& operator >>(sf::Packet& Packet, std::vector<T>& vector)
{
	unsigned int size;
	Packet >> size;
	vector.reserve(size);
	for (unsigned int i = 0; i < size; i++)
	{
		T temp;
		Packet >> temp;
		vector.push_back(temp);
	}
	return Packet;
}

//Operator for float3
inline sf::Packet& operator <<(sf::Packet& packet, const float3& f3) { packet << f3.x << f3.y << f3.z; return packet; }
inline sf::Packet& operator >>(sf::Packet& packet, float3& f3) { packet >> f3.x >> f3.y >> f3.z; return packet; }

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

//--PackageType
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
inline sf::Packet& operator << (sf::Packet& packet, const ClientToServer::Explosion& data)
{
	packet << data.explosionId;
	packet << data.position;
	packet << data.radius;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, ClientToServer::Explosion& data)
{
	packet >> data.explosionId;
	packet >> data.position;
	packet >> data.radius;
	return packet;
}
//--PlayerDamageEvent
inline sf::Packet& operator << (sf::Packet& packet, const ClientToServer::PlayerDamage& data)
{
	packet << data.dmg;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, ClientToServer::PlayerDamage& data)
{
	packet >> data.dmg;
	return packet;
}
//--MineralDamageEvent
inline sf::Packet& operator << (sf::Packet& packet, const ClientToServer::MineralDamage& data)
{
	packet << data.mineralId;
	packet << data.dmg;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, ClientToServer::MineralDamage& data)
{
	packet >> data.mineralId;
	packet >> data.dmg;
	return packet;
}
//--PlayerBomb
inline sf::Packet& operator << (sf::Packet& packet, const ClientToServer::PlayerBomb& data)
{
	packet << data.ownerId;
	packet << data.position;
	packet << data.rotation;
	packet << data.exploded;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, ClientToServer::PlayerBomb& data)
{
	packet >> data.ownerId;
	packet >> data.position;
	packet >> data.rotation;
	packet >> data.exploded;
	return packet;
}
//--GrappleData
inline sf::Packet& operator << (sf::Packet& packet, const ClientToServer::Grapple& data)
{
	packet << data.startGrapple;
	packet << data.stopGrapple;
	packet << data.grapplePos;
	packet << data.grappleDir;
	return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, ClientToServer::Grapple& data)
{
	packet >> data.startGrapple;
	packet >> data.stopGrapple;
	packet >> data.grapplePos;
	packet >> data.grappleDir;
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

//--- OLD ---

struct ScoreBoardData
{
	std::string data;
	float3 color;
};

struct GrappleData
{
	bool startGrapple = false;
	bool stopGrapple = false;
	float3 grapplePos;
	float3 grappleDir;
};

struct BombData
{
	int bombId = -1;
	int ownerId = -1;
	float3 position = float3(0, 0, 0);
	float3 rotation = float3(0, 0, 0);
	bool exploded = false;
};

struct ChatMessage
{
	std::string timeStamp;
	std::string stringMsg;
};

/*
struct DropEvent
{
	bool active = false;
	bool remove = false;
	int dropId = 0;
	int sourceId = 0;
	int recieverId = 0;
	float3 pos = float3(0, 0, 0);
	int score = 0;
};
*/


struct PlayerData
{
public:
	int playerId = 0;
	std::string playerName;
	float3 positions;
	float3 directions;
	float3 rotation;
	float health = 0.0f;
	int scoreInventory = 0;
	int scoreBank = 0;
	double pingTime = 0.0;
	float3 color;
	bool dig = false;

	GrappleData gd;
	std::vector<BombData> bd;
};

struct ExplosionData
{
	int explosionId = 0;
	float3 pos;
	float radius = 0.1f;
};

struct MineralDamageEvent
{
	int playerId = 0;
	int mineralId = 0;
	int dmg = 0;
};

struct ReadySet
{
	uint8_t playerId;
	bool readyState;
	std::wstring name;
	float3 color;

	ReadySet(uint8_t id = NULL, bool _readyState = false, std::wstring _name = L"Player", float3 _color = float3(1.0f))
	{
		playerId = id;
		readyState = _readyState;
		name = _name;
		color = _color;
	}
};

//Struct for passing to the scoreUIState
struct ScoreBoardEntry
{
	std::string playerName = "";
	int bankedScore = -1;
	int inventoryScore = -1; //Tie breaker
	int id;
	float3 color;
};

struct SnapShot
{
public:
	bool ping = false;
	std::string chatMessage;
	float gameTimeLimit = 0.0f;
	std::vector<ExplosionData> explosionData;
	std::vector<MineralDamageEvent> mineralData;
	std::vector<NetShared::PlayerDrop> dropEvents;
	bool gameOver = false;
	std::vector<ScoreBoardEntry> scoreBoard;
	bool loaded = false;
	std::vector<ReadySet> readyData;

	std::vector<PlayerData> playerData; //Temp TCP - delete for UDP
};

struct DamageEvent
{
	int playerId;
	float dmg;
};

/*struct ClientToServerMessage
{
	//Header
	uint8_t iLobby = UINT8_MAX; //Lobby 255 = UINT8_MAX = Server
	int clientId = 0;

	ChatMessage chatMessage;

	std::vector<ExplosionData> ed;

	std::vector<DamageEvent> playerDamage;
	std::vector<MineralDamageEvent> mineralDamage;
	std::vector<DropEvent> de;
	int scoreChange = 0;
	bool despositToBank = false;

	bool dig = false;
	GrappleData gd;

	std::vector<BombData> bd;
};*/


struct ClientInformation
{
	uint8_t lobbyIndex = UINT8_MAX;
	int clientId = 0;
	float3 position;
	float3 rotation;
	float3 color;
};

//Other players
struct Enemy
{
	int id = 0;
	float health;
	int scoreInventory;
	int scoreBank;
	float3 pos;
	float3 rot;
	float3 dir;
	float3 color;
	bool digging = false;
	GrappleData gd;
};

// ------------ Operators -----------------------



//Operator for ChatMessage
inline sf::Packet& operator <<(sf::Packet& packet, const ChatMessage& cm) { packet << cm.timeStamp << cm.stringMsg; return packet; }
inline sf::Packet& operator >>(sf::Packet& packet, ChatMessage& fcm) { packet >> fcm.timeStamp >> fcm.stringMsg; return packet; }

//Operator for ClientInformation
inline sf::Packet& operator <<(sf::Packet& packet, const ClientInformation& ci)
{
	return packet << ci.lobbyIndex << ci.clientId << ci.position << ci.rotation << ci.color;
}
inline sf::Packet& operator >>(sf::Packet& packet, ClientInformation& ci)
{
	return packet >> ci.lobbyIndex >> ci.clientId >> ci.position >> ci.rotation >> ci.color;
}

/*
//Operator for DropEvent
inline sf::Packet& operator <<(sf::Packet& packet, const NetShared::PlayerDrop& de)
{
	packet << de.active << de.remove << de.dropId << de.sourceId << de.recieverId << de.pos << de.score; return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, NetShared::PlayerDrop& de)
{
	packet >> de.active >> de.remove >> de.dropId >> de.sourceId >> de.recieverId >> de.pos >> de.score; return packet;
}
*/


//Operator for ExplosionData
inline sf::Packet& operator <<(sf::Packet& packet, const ExplosionData& ed)
{
	packet << ed.explosionId << ed.pos << ed.radius; return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, ExplosionData& ed)
{
	packet >> ed.explosionId >> ed.pos >> ed.radius; return packet;
}

//Operator for ReadySet
inline sf::Packet& operator <<(sf::Packet& packet, const ReadySet& rs)
{
	packet << rs.playerId << rs.readyState << rs.name << rs.color; return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, ReadySet& rs)
{
	packet >> rs.playerId >> rs.readyState >> rs.name >> rs.color; return packet;
}

//Operator for BombData
inline sf::Packet& operator <<(sf::Packet& packet, const BombData& bd) { packet << bd.bombId << bd.ownerId << bd.position << bd.rotation << bd.exploded; return packet; }
inline sf::Packet& operator >>(sf::Packet& packet, BombData& bd) { packet >> bd.bombId >> bd.ownerId >> bd.position >> bd.rotation >> bd.exploded; return packet; }

//Operator for playerDamage
inline sf::Packet& operator <<(sf::Packet& packet, const DamageEvent& de)
{
	packet << de.playerId << de.dmg; return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, DamageEvent& de)
{
	packet >> de.playerId >> de.dmg; return packet;
}

//Operator for mineralDamage
inline sf::Packet& operator <<(sf::Packet& packet, const MineralDamageEvent& mde)
{
	packet << mde.playerId << mde.mineralId << mde.dmg; return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, MineralDamageEvent& mde)
{
	packet >> mde.playerId >> mde.mineralId >> mde.dmg; return packet;
}

//Operator for ScoreBoardEntry
inline sf::Packet& operator <<(sf::Packet& packet, const ScoreBoardEntry& sbe)
{
	packet << sbe.playerName << sbe.bankedScore << sbe.inventoryScore << sbe.id << sbe.color; return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, ScoreBoardEntry& sbe)
{
	packet >> sbe.playerName >> sbe.bankedScore >> sbe.inventoryScore >> sbe.id >> sbe.color; return packet;
}

//Operator for grappleData
inline sf::Packet& operator <<(sf::Packet& packet, const GrappleData& gd)
{
	return packet << gd.startGrapple << gd.stopGrapple << gd.grapplePos << gd.grappleDir;
}

inline sf::Packet& operator >>(sf::Packet& packet, GrappleData& gd)
{
	return packet >> gd.startGrapple >> gd.stopGrapple >> gd.grapplePos >> gd.grappleDir;
}
/*//Operator for ClientToServerMessage
inline sf::Packet& operator <<(sf::Packet& packet, const ClientToServerMessage& csm)
{
	return packet << csm.iLobby << csm.clientId << csm.chatMessage << csm.ed << csm.playerDamage << csm.mineralDamage << csm.de << csm.scoreChange << csm.despositToBank << csm.dig << csm.gd << csm.bd;
}
inline sf::Packet& operator >>(sf::Packet& packet, ClientToServerMessage& csm)
{
	int temp;
	return packet >> csm.iLobby >> csm.clientId >> csm.chatMessage >> temp >> csm.ed >> temp >> csm.playerDamage >> temp >> csm.mineralDamage >> temp >> csm.de >> csm.scoreChange >> csm.despositToBank >> csm.dig >> csm.gd >> temp >> csm.bd;
}*/


//Operator for PlayerData
inline sf::Packet& operator <<(sf::Packet& packet, const PlayerData& pd)
{
	packet << pd.playerId << pd.playerName << pd.positions << pd.directions << pd.rotation << pd.health << pd.scoreInventory << pd.scoreBank << pd.pingTime << pd.color << pd.dig << pd.gd << pd.bd; return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, PlayerData& pd)
{
	int temp;
	packet >> pd.playerId >> pd.playerName >> pd.positions >> pd.directions >> pd.rotation >> pd.health >> pd.scoreInventory >> pd.scoreBank >> pd.pingTime >> pd.color >> pd.dig >> pd.gd >> temp >> pd.bd; return packet;
}

//Operator for SnapShot
inline sf::Packet& operator <<(sf::Packet& packet, const SnapShot& ss)
{
	packet << ss.ping << ss.chatMessage << ss.gameTimeLimit << ss.explosionData << ss.mineralData << ss.dropEvents << ss.gameOver << ss.scoreBoard << ss.loaded << ss.readyData << ss.playerData; return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, SnapShot& ss)
{
	int temp;
	packet >> ss.ping >> ss.chatMessage >> ss.gameTimeLimit >> temp >> ss.explosionData >> temp >> ss.mineralData >> temp >> ss.dropEvents >> ss.gameOver >> temp >> ss.scoreBoard >> ss.loaded >> temp >> ss.readyData >> temp >> ss.playerData; return packet;
}

// ------------ Functions -----------------------

inline std::string convertNowToString() {

	std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
	std::tm nowTm;
	std::time_t nowTime = time(0);
	localtime_s(&nowTm, &nowTime);

	std::string timeStamp = std::to_string(nowTm.tm_hour);
	timeStamp.append(":");
	timeStamp.append(std::to_string(nowTm.tm_min));
	timeStamp.append(":");
	timeStamp.append(std::to_string(nowTm.tm_sec));

	return timeStamp;
}

//Comparison function for ChatMessages, I shall call it: Nathanael's favorite function forever! (NaFaFuFo)
inline bool compareChatMessage(const ChatMessage cm_1, const ChatMessage cm_2)
{
	std::cout << std::stoi(cm_1.timeStamp.substr(0, 2)) << ":" << std::stoi(cm_1.timeStamp.substr(2, 4)) << ":" << std::stoi(cm_1.timeStamp.substr(4, 6)) << std::endl;

	//Messages sent during the same hour (Very high chance)
	if (std::stoi(cm_1.timeStamp.substr(0, 2)) == std::stoi(cm_2.timeStamp.substr(0, 2)))
	{
		//Messages sent during the same minute (High chance)
		if (std::stoi(cm_1.timeStamp.substr(2, 4)) == std::stoi(cm_2.timeStamp.substr(2, 4)))
		{
			//Message 1 sent the same second or earlier than message 2
			if (std::stoi(cm_1.timeStamp.substr(4, 6)) < std::stoi(cm_2.timeStamp.substr(4, 6)))
			{
				return true;
			}
			//Message 2 sent the same second as message 1
			else
			{
				return false;
			}
		}
		//Message 1 sent a minute earlier than message 2 (Low chance)
		else if (std::stoi(cm_1.timeStamp.substr(2, 4)) < std::stoi(cm_2.timeStamp.substr(2, 4)))
		{
			return true;
		}
		//Message 2 sent a minute earlier than message 1 (Low chance)
		else
		{
			return false;
		}
	}
	//Message 1 sent an hour earlier than message 2 (Very low chance)
	else if (std::stoi(cm_1.timeStamp.substr(0, 2)) < std::stoi(cm_2.timeStamp.substr(0, 2)))
	{
		return true;
	}
	//Message 2 sent an hour earlier than message 1 (Very low chance)
	else
	{
		return false;
	}
}

inline sf::Socket::Status sendString(std::string str, std::shared_ptr<sf::TcpSocket> socket)
{
	std::cout << "Send string called! String: " + str << std::endl;
	SnapShot ss;
	sf::Packet packet;
	sf::Socket::Status status = sf::Socket::Status::Error;

	if (socket != nullptr)
	{
		ss.chatMessage = str.c_str();
		packet << ss;

		status = socket->send(packet);
	}
	else
	{
		std::cout << "Error finding client in NetworkUtility::sendString()" << std::endl;
	}

	if (status != sf::Socket::Status::Done)
	{
		std::cout << "Failed sending packet." << std::endl;
	}
	return status;
}
