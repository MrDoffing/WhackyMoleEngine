#pragma once

//Albin - 79.138.39.73
//Filip - 192.168.0.14 
//Simon - 192.168.2.221
#define SERVER_IP "79.138.39.73"
#define SERVER_PORT 25565

// ----------  Structs ----------------------

struct PlayerData
{
public:
	int playerId = 0;
	std::string playerName;
	float3 positions;
	float3 directions;
	float3 rotation;
	int health = 0;
	int score = 0;
	double pingTime = 0.0;
	float3 color;
};

struct BombMovement
{
public:
	int bombId = 0;
	float3 positions;
	float3 directions;
	float3 color;
};

struct ExplosionData
{
	float3 pos;
	float radius = 0.1f;
};

struct SnapShot
{
public:
	bool ping = false;
	std::string chatMessage;
	float gameTimeLimit;
	std::vector<PlayerData> playerData;
	std::vector<BombMovement> bombData;
	std::vector<ExplosionData> explosionData;
};

struct ChatMessage
{
	std::string timeStamp;
	std::string stringMsg;
};

struct DamageEvent
{
	int playerId;
	int dmg;
};

struct ClientToServerMessage
{
	//Header
	uint8_t iLobby = UINT8_MAX; //Lobby 255 = UINT8_MAX = Server
	int clientId;
	float3 color;

	//int info = 0; // 0=nothing, 1=chatMsg, 2=positionUpdate -- Needs fix? What if two things at the same time?

	ChatMessage chatMessage;

	bool terrainChange = false;
	ExplosionData ed;

	bool bombThrown = false;
	BombMovement bm;

	std::vector<DamageEvent> playerDamage;
};

struct PlayerPosition
{
	uint8_t lobbyIndex = UINT8_MAX;
	int clientId;
	std::string playerName; //Just for debugging
	float3 position;
	float3 rotation;
};

//Other players
struct Enemy
{
	int id;
	float3 pos;
	float3 rot;
	float3 dir;
	float3 color;
};

// ------------ Operators -----------------------

//Operator for float3
inline sf::Packet& operator <<(sf::Packet& packet, const float3& f3) { packet << f3.x << f3.y << f3.z; return packet; }
inline sf::Packet& operator >>(sf::Packet& packet, float3& f3) { packet >> f3.x >> f3.y >> f3.z; return packet; }

//Operator for ChatMessage
inline sf::Packet& operator <<(sf::Packet& packet, const ChatMessage& cm) { packet << cm.timeStamp << cm.stringMsg; return packet; }
inline sf::Packet& operator >>(sf::Packet& packet, ChatMessage& fcm) { packet >> fcm.timeStamp >> fcm.stringMsg; return packet; }

//Operator for packing vector in packets
template<class T>
sf::Packet& operator <<(sf::Packet& Packet, const std::vector<T>& vector)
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
sf::Packet& operator >>(sf::Packet& Packet, std::vector<T>& vector)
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

//Operator for PlayerPosition
inline sf::Packet& operator <<(sf::Packet& packet, const PlayerPosition& pp)
{ return packet << pp.lobbyIndex << pp.clientId << pp.playerName << pp.position << pp.rotation; }
inline sf::Packet& operator >>(sf::Packet& packet, PlayerPosition& pp)
{ return packet >> pp.lobbyIndex >> pp.clientId >> pp.playerName >> pp.position >> pp.rotation; }

//Operator for ExplosionData
inline sf::Packet& operator <<(sf::Packet& packet, const ExplosionData& ed)
{ packet << ed.pos << ed.radius; return packet; }
inline sf::Packet& operator >>(sf::Packet& packet, ExplosionData& ed)
{ packet >> ed.pos >> ed.radius; return packet; }

//Operator for BombMovement
inline sf::Packet& operator <<(sf::Packet& packet, const BombMovement& bm)
{
	packet << bm.bombId << bm.positions << bm.directions << bm.color; return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, BombMovement& bm)
{
	packet >> bm.bombId >> bm.positions >> bm.directions >> bm.color; return packet;
}

//Operator for playerDamage
inline sf::Packet& operator <<(sf::Packet& packet, const DamageEvent& de)
{
	packet << de.playerId << de.dmg; return packet;
}
inline sf::Packet& operator >>(sf::Packet& packet, DamageEvent& de)
{
	packet >> de.playerId >> de.dmg; return packet;
}

//Operator for ClientToServerMessage
inline sf::Packet& operator <<(sf::Packet& packet, const ClientToServerMessage& csm) 
{ return packet << csm.iLobby << csm.clientId << csm.color << csm.chatMessage << csm.terrainChange << csm.ed << csm.bombThrown << csm.bm << csm.playerDamage; }
inline sf::Packet& operator >>(sf::Packet& packet, ClientToServerMessage& csm) 
{ return packet >> csm.iLobby >> csm.clientId >> csm.color >> csm.chatMessage >> csm.terrainChange >> csm.ed >> csm.bombThrown >> csm.bm >> csm.playerDamage; }

//Operator for PlayerData
inline sf::Packet& operator <<(sf::Packet& packet, const PlayerData& pd) 
{ packet << pd.playerId << pd.playerName << pd.positions << pd.directions << pd.rotation << pd.health << pd.score << pd.pingTime << pd.color; return packet; }
inline sf::Packet& operator >>(sf::Packet& packet, PlayerData& pd) 
{ packet >> pd.playerId >> pd.playerName >> pd.positions >> pd.directions >> pd.rotation >> pd.health >> pd.score >> pd.pingTime >> pd.color; return packet; }

//Operator for SnapShot
inline sf::Packet& operator <<(sf::Packet& packet, const SnapShot& ss)
{ packet << ss.ping << ss.chatMessage << ss.gameTimeLimit << ss.playerData << ss.bombData << ss.explosionData; return packet; }
inline sf::Packet& operator >>(sf::Packet& packet, SnapShot& ss)
{
	int temp;
	packet >> ss.ping >> ss.chatMessage >> ss.gameTimeLimit >> temp >> ss.playerData >> temp >> ss.bombData >> temp >> ss.explosionData ; return packet;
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
