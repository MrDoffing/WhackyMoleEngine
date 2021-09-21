#pragma once
#include <SFML/Network.hpp>
#include "pch.h"

//enum MessageType
//{
//	CHATMESSAGE,
//	MessageTypeMAX
//};

struct ChatMessage 
{
	std::chrono::time_point<std::chrono::high_resolution_clock> timeStamp;
	std::string stringMsg;
};

struct clientToServerMessage 
{
	//Header
	uint8_t iLobby = UINT8_MAX; //Lobby 128 = UINT8_MAX = Server
	uint8_t nrChatMessages = 0;

	ChatMessage* chatMessages = nullptr;
};

struct PacketWithIndex {
	unsigned int clientIndex;
	sf::Packet packet;
};

//struct MessagePacket 
//{
//	MessageType msgType = MessageType::MessageTypeMAX; //Error handling
//	char* message;
//};