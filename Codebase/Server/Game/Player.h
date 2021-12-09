#pragma once
#include <SFML/Network.hpp>
#include <iostream>
#include "NetworkUtility.h"

class Player
{
private:
	//General variables
	std::string m_name;
	std::shared_ptr<sf::TcpSocket> m_senderSocket;
	std::shared_ptr<sf::TcpSocket> m_receiverSocket;
	int m_clientId;
	bool m_ready; //Used for ready check in lobby before game start.
	bool m_loaded = false; //Used to know if this player has loaded the map before game start
	float m_maxHealth = 100.0f;
	float m_health = 100.0f;
	bool m_dead = false;
	int m_scoreInventory = 0;
	int m_scoreBank = 0;
	int m_activePowerUp = 0;

	std::chrono::time_point<std::chrono::steady_clock> m_sendTime;
	double m_ping = 0.0;
	bool m_waitingForPingResponse = false;

	sf::IpAddress m_ip;
	unsigned short m_port;

	float3 m_pos;
	float3 m_dir;
	DirectX::SimpleMath::Quaternion m_rot;

	bool m_digging = false;
	GrappleData m_grapplingData;

	float3 m_color = float3(1.f, 1.f, 1.f);

public:
	bool m_udpActive = true;
	std::shared_ptr<std::vector<NetShared::PlayerBomb>> m_bombs;
	std::vector<NetShared::MineralDropData> m_mineralShards;
	void handleMineralShards(std::vector<NetShared::MineralDropData>);
	bool claimMineralShard(int shardId);

	NetShared::AnimationEvent m_currentAnimation;

	//Constructor
	Player();
	Player(std::shared_ptr<sf::TcpSocket> receiverSocket, std::shared_ptr<sf::TcpSocket> senderSocket, std::string name, int id);
	Player(std::shared_ptr<ServerClient> client);
	//Destructor
	~Player();

	//Networking
	std::shared_ptr<std::queue<sf::Packet>> m_outGoingQueue;
	std::shared_ptr<std::mutex> m_outGoingMutex;
	std::shared_ptr<bool> m_threadAlive;
	std::shared_ptr<std::condition_variable> m_senderThreadFence;

	void sendPacket(sf::Packet packet);

	//Returns true if player died
	bool takeDamage(float dmg);
	void addScoreToInventory(int score);
	void addScoreToBank(int amount);

	void clear();

	//Health functions
	void clampHealth();
	void respawn();

	//Get-Set functions
	void setReceiverSocket(std::shared_ptr<sf::TcpSocket> socket);
	void setSenderSocket(std::shared_ptr<sf::TcpSocket> socket);
	void setName(std::string name);
	void setId(int id);
	void setReadyStatus(bool status);
	void setLoaded(bool status);
	void setPos(float3 pos);
	void setRot(DirectX::SimpleMath::Quaternion rot);
	void setColor(float3 color);
	void setActivePowerUp(int powerUp);
	void setPing(double ping);
	void setDig(bool state);
	void startGrapple(bool state, float3 pos, float3 dir);
	void stopGrapple(bool state);
	void setPingSendTime(std::chrono::time_point<std::chrono::steady_clock> sendTime);
	void setIpAndPort(sf::IpAddress ip, unsigned short port);

	std::shared_ptr<sf::TcpSocket> getReceiverSocket() const;
	std::shared_ptr<sf::TcpSocket> getSenderSocket() const;
	std::string getName() const;
	std::wstring getWideName() const;
	int getId() const;
	bool getReadyStatus() const;
	bool getLoaded() const;
	float3 getPos() const;
	DirectX::SimpleMath::Quaternion getRot() const;
	float3 getDir() const;
	float3 getColor() const;
	int getActivePowerUp() const;
	double getPing() const;
	bool getDig();
	GrappleData getGrappleData() const;

	float getHealth() const;
	int getScoreInInventory() const;
	int getScoreInBank() const;
	int getScoreTotal() const;

	sf::IpAddress getIp() const;
	unsigned short getPort() const;

	std::chrono::time_point<std::chrono::steady_clock> getPingSendTime() const;

	std::shared_ptr<std::vector<NetShared::PlayerBomb>> getBombs() const;
	void cleanBombs();
	void handleBombs(std::vector<NetShared::PlayerBomb> bd);
};
