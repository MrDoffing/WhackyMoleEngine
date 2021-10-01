#pragma once

#define CLIENT_TICK_RATE 60.0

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

	//Client ID
	int m_clientId = NULL;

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

	//Attempt connection to the server
	bool attemptConnection();

	//Reset player info, when getting disconnected and reconnecting
	void resetClientInfo();

	Client();
	~Client();

	std::vector<float3> m_positions;
	std::vector<std::string> m_playersInfoString;

	std::chrono::steady_clock::duration m_timer;
	std::chrono::microseconds m_ticktime;

	std::chrono::time_point<std::chrono::high_resolution_clock> m_tickLap;
	
	bool m_tick = true;
	float tickCounter = 0;

public:
	//Public stuff
	static Client* getInstance();
	void initialize();

	void run();

	void Tick();

	//Imgui stuff
	void imguiProperties();

	std::vector<float3> GetPositions() const;
};