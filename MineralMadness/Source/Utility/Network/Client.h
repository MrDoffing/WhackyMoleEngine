#pragma once
#include "Timer.h"

class Client {
private:
	static Client m_this;

	//Private stuff
	sf::TcpSocket m_socket;

	//Are we connected to a server?
	bool m_connected;

	//Client ID
	int m_clientId = NULL;

	//What lobby are we in?
	uint8_t m_lobbyId = UINT8_MAX;

	//Recieved packets
	std::deque<sf::Packet> receivedPackets;

	//chat window text
	std::string m_chatText;

	//Initial connection
	std::atomic_bool m_attemptingConnection = false;
	std::mutex m_connectionMutex;

	//Timer and variables for ping measurements
	std::chrono::time_point<std::chrono::steady_clock> m_sendTime;
	double m_pingTime = 0.0;

	//Handle the incoming package
	void handlePackages();

	//Send something to the server


	//Receive something from the server
	void receivePackage();
	void receivePing();

	//Helper function for sending a String to the server
	sf::Socket::Status sendString(std::string str);

	//Attempt connection to the server
	bool attemptConnection();


	//Helper function for sending a Arrays to the server
	sf::Socket::Status SendArray(std::string str);

	Client();
	~Client();

public:
	//Public stuff
	static Client* getInstance();
	void initialize();

	void run();
	void pingServer();

	//Imgui stuff
	void imguiProperties();
};