#pragma once

class Client {
private:
	static Client m_this;

	//Private stuff
	sf::TcpSocket m_socket;

	//Are we connected to a server?
	std::atomic_bool m_connected = false;

	//Only one thread should work with network at any given time
	std::atomic_bool m_working = false;
	std::mutex m_workMutex;

	//Client ID and name
	int m_clientId = NULL;
	std::string m_name;

	//What lobby are we in?
	uint8_t m_lobbyId = UINT8_MAX;

	//Recieved packets
	std::deque<sf::Packet> receivedPackets;

	//chat window text
	std::string m_chatText;


	//Thread that receives packages
	std::thread* m_receivePacketThread = nullptr;

	bool m_runThread = false;

	//Handle the incoming package
	void handlePackages();

	//Receive something from the server
	void receivePackage();
	void receivePackageForMultithreaded();

	//Start receiving packages
	void startReceivingThread();

	//Send cam position to the server
	void streamPosition();

	//Helper function for sending a CSM to the server
	sf::Socket::Status sendClientToServer(ClientToServerMessage csm);

	//Helper function for sending a command string to the server
	void sendCommand(std::string s);

	//Attempt connection to the server
	bool attemptConnection();

	//Reset player info, when getting disconnected and reconnecting
	void resetClientInfo();

	std::string readNameFromFile();
	void saveNameToFile(std::string name);
	std::string m_filePath = "playerSettings.ini";

	Client();
	~Client();

	std::vector<float3> m_positions;
	std::vector<std::string> m_playersInfoString;

public:
	//Public stuff
	static Client* getInstance();
	void initialize();

	void run();

	//Imgui stuff
	void imguiProperties();

	std::vector<float3> GetPositions() const;
};