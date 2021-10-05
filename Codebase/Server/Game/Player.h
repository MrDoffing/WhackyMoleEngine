#pragma once
#include <SFML/Network.hpp>
#include <iostream>

#include "Transform.h"

/*
Takes input from the client and move the character serverside.
Collision checks.

*/

class Player
{
private:
	//General variables
	std::string m_name;
	std::shared_ptr<sf::TcpSocket> m_socket;
	int m_clientId;
	bool m_ready; //Used for ready check in lobby before game start.

	std::chrono::time_point<std::chrono::steady_clock> m_sendTime;
	double m_ping = 0.0;
	bool m_waitingForPingResponse = false;

	std::shared_ptr<Transform> m_transform;

	float3 m_pos;
	float3 m_dir;
	float3 m_rot;

	float3 m_color = float3(1, 0, 0);
public:
	//Constructor
	Player();
	Player(std::shared_ptr<sf::TcpSocket> socket, std::string name, int id);
	//Destructor
	~Player();

	//Networking
	sf::Packet recieveMessage();

	//Get-Set functions
	void SetSocket(std::shared_ptr<sf::TcpSocket> socket);
	void SetName(std::string name);
	void SetId(int id);
	void SetReadyStatus(bool status);
	std::shared_ptr<sf::TcpSocket> GetSocket() const;
	std::string GetName() const;
	int GetId() const;
	float3 GetPos() const;
	float3 GetRot() const;
	float3 GetDir() const;

	void SetPos(float3 pos);
	void SetRot(float3 rot);

	void SetColor(std::string color);
	float3 GetColor() const;

	void setPing(double ping);
	void setPingSendTime(std::chrono::time_point<std::chrono::steady_clock> sendTime);
	double getPing() const;
	
	std::chrono::time_point<std::chrono::steady_clock> getPingSendTime() const;
};
