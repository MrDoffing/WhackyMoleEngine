#pragma once

class Client {
private:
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

	//array
	std::vector<ClientToServerMessage> arrayMsg;

	//Handle the incoming package
	void handlePackages();

	//Send something to the server


	//Receive something from the server
	void receivePackage();

	//Helper function for sending a String to the server
	sf::Socket::Status sendString(std::string str);

	//Helper function for sending a Arrays to the server
	sf::Socket::Status SendArray(std::string str);

public:
	//Public stuff
	Client();
	~Client();

	void run();

	//Imgui stuff
	void imguiProperties();
};