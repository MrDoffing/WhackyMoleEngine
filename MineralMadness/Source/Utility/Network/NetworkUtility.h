#pragma once

//enum MessageType
//{
//	CHATMESSAGE,
//	MessageTypeMAX
//};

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

struct ClientToServerMessage 
{
	//Header
	uint8_t iLobby = UINT8_MAX; //Lobby 255 = UINT8_MAX = Server
	uint8_t nrChatMessages = 0;

	std::vector<ChatMessage> chatMessages;
};

inline sf::Packet& operator <<(sf::Packet& packet, const ClientToServerMessage& fcsm)
{
	packet << fcsm.iLobby << fcsm.nrChatMessages;
	for (size_t i = 0; i < fcsm.nrChatMessages; i++)
	{
		packet << fcsm.chatMessages.at(i);
	}
	return packet;
}

inline sf::Packet& operator >>(sf::Packet& packet, ClientToServerMessage& csm)
{
	packet >> csm.iLobby >> csm.nrChatMessages;
	for (size_t i = 0; i < csm.nrChatMessages; i++)
	{
		packet << csm.chatMessages.at(i);
	}
	return packet;
}

struct PacketWithIndex {
	unsigned int clientIndex; //Define number of bits
	sf::Packet packet;
};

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