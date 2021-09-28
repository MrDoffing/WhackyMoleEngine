#pragma once

//enum MessageType
//{
//	CHATMESSAGE,
//	MessageTypeMAX
//};

class SnapShot
{
public:
	int snapShotType;
};

class SnapPlayerPosition : SnapShot
{
public: 
	int playerId;
	float3 position;
	float3 direction;
};

class SnapBombPosition : SnapShot
{
public:
	int bombId;
	float3 position;
	float3 direction;
};

struct ChatMessage
{
	std::string timeStamp;
	std::string stringMsg;
};

inline sf::Packet& operator <<(sf::Packet& packet, const ChatMessage& cm)
{
	packet << cm.timeStamp << cm.stringMsg;
	return packet;
}

inline sf::Packet& operator >>(sf::Packet& packet, ChatMessage& fcm)
{
	packet >> fcm.timeStamp >> fcm.stringMsg;
	return packet;
}

inline sf::Packet& operator <<(sf::Packet& packet, const float3& f3)
{
	packet << f3.x << f3.y << f3.z;
	return packet;
}

inline sf::Packet& operator >>(sf::Packet& packet, float3& f3)
{
	packet >> f3.x >> f3.y >> f3.z;
	return packet;
}

struct ClientToServerMessage
{
	//Header
	uint8_t iLobby = UINT8_MAX; //Lobby 255 = UINT8_MAX = Server
	int clientId;
	uint8_t nrChatMessages = 0;

	ChatMessage chatMessage;
};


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

inline sf::Packet& operator <<(sf::Packet& packet, const ClientToServerMessage& csm)
{
	return packet << csm.iLobby << csm.clientId << csm.nrChatMessages << csm.chatMessage;
}

inline sf::Packet& operator >>(sf::Packet& packet, ClientToServerMessage& csm)
{
	return packet >> csm.iLobby >> csm.clientId >> csm.nrChatMessages >> csm.chatMessage;
}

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

template<class T>
sf::Packet& operator >>(sf::Packet& Packet, std::vector<T>& vector)
{
	unsigned int size;
	Packet >> size;
	vector.reserve(size);
	for (unsigned int i = 0; i < size; i++)
	{
		ClientToServerMessage temp;
		Packet >> temp;
		vector.push_back(temp);
	}
	return Packet;
}

//struct PacketWithIndex { //Deprecated
//	int clientIndex; //Define number of bits
//	sf::Packet packet;
//};

//struct MessagePacket 
//{
//	MessageType msgType = MessageType::MessageTypeMAX; //Error handling
//	char* message;
//};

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