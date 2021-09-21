#pragma once
#include <iostream>
#include <SFML/Network.hpp>
#include "NetworkUtility.h"
#include "Lobby.h"
#include "pch.h"

#define SERVER_TICK_RATE 60.0

/*
Handles the Networking.
TCP connection with clients.

Has a lobby and initiates the games.
*/

class Server
{
private:
	//Socket
	sf::TcpListener m_listenSocket;

	//Is the server live?
	bool m_alive;

	//Pointer to game lobby, handle multiple lobbies in future?
	std::vector<std::shared_ptr<Lobby>> m_lobbys;

	//Vector of clients connected to server but no lobby, might be moved
	std::vector<std::shared_ptr<sf::TcpSocket>> m_clients;

	//Vector of received packages
	std::deque<PacketWithIndex> m_receivedMessages;

	//Vector of sent pings, multiple becuase one per client
	std::vector<std::chrono::time_point<std::chrono::high_resolution_clock>> m_pings;

	//Handle the incoming package
	void handlePackage(PacketWithIndex); //Deprecated
	void handlePackages();

	//Create lobby
	bool CreateLobby();

	//Remove lobby
	bool RemoveLobby(int id);

	//Ping, return latency?
	void ping(unsigned int clientIndex);

	//Accept connection
	void acceptClient();

	//Send lobbylist
	//bool sendLobbyList(const unsigned int clientIndex);

	//Receive message and put on a stack
	void receiveMessage();

	//Helper function for sending a String to the server
	sf::Socket::Status sendString(std::string str, const unsigned int iClient);

public:
	//Constructor
	Server();

	//Destructor
	~Server();

	//Run
	void run();

	//Is the server live?
	bool IsAlive() const;
};