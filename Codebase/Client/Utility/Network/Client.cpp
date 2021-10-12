#include "pch.h"
#include "Client.h"
#include "ErrorLogger.h"
#include "Graphics.h"
#include "Controls.h"

Client Client::m_this;

Client* Client::getInstance()
{
	return &m_this;
}

void Client::handlePackages()
{
	size_t nrOfPackets = receivedPackets.size(); //Number of packets received since last update
	for (size_t foo = 0; foo < nrOfPackets; foo++)
	{
		sf::Packet incomingPacket = receivedPackets.front();
		//std::string incString;
		SnapShot ss;
		incomingPacket >> ss;

		if (ss.ping)
		{
			sendCommand("/retPing");

			if (ss.playerData.size() > 0)
			{
				m_playersInfoString.clear();
				for (int i = 0; i < ss.playerData.size(); i++)
				{
					if (ss.playerData.at(i).playerId == m_clientId)
					{
						m_pingTime = ss.playerData.at(i).pingTime;
					}

					std::string tempString = ss.playerData.at(i).playerName;
					if (tempString == "Player")
					{
						tempString.append(" ");
						tempString.append(std::to_string(ss.playerData.at(i).playerId));
					}
					tempString.append(" (");
					tempString.append(std::to_string(ss.playerData.at(i).pingTime));
					tempString.append("ms)");
					m_playersInfoString.push_back(tempString);
				}
			}
		}

		gameTimeLimit = ss.gameTimeLimit;

		if (ss.playerData.size() > 0)
		{
			for (int i = 0; i < ss.playerData.size(); i++)
			{
				//print positions of all players
				//ErrorLogger::logFloat3("Player " + std::to_string(ss.playerData.at(i).playerId) + " position: ", ss.playerData.at(i).positions);

				if (ss.playerData.at(i).playerId != m_clientId)
				{
					bool exists = false;
					for (int j = 0; j < m_enemies.size(); j++)
					{
						if (ss.playerData.at(i).playerId == m_enemies.at(j).id)
						{
							m_enemies.at(j).pos = ss.playerData.at(i).positions;
							m_enemies.at(j).dir = ss.playerData.at(i).directions;
							m_enemies.at(j).rot = ss.playerData.at(i).rotation;
							m_enemies.at(j).color = ss.playerData.at(i).color;
							exists = true;
							break;
						}
					}

					if (!exists)
					{
						Enemy e;
						e.id = ss.playerData.at(i).playerId;
						e.pos = ss.playerData.at(i).positions;
						e.rot = ss.playerData.at(i).rotation;
						e.dir = ss.playerData.at(i).directions;
						e.color = ss.playerData.at(i).color;
						m_enemies.push_back(e);
					}
				}
			}

			for (int i = 0; i < m_enemies.size(); i++)
			{
				bool exists = false;
				for (int j = 0; j < ss.playerData.size(); j++)
				{
					if (m_enemies.at(i).id == ss.playerData.at(j).playerId)
						exists = true;
				}

				if (!exists)
					m_enemies.erase(m_enemies.begin() + i);
			}
		}

		if (ss.explosionData.size() > 0)
		{
			for (int i = 0; i < ss.explosionData.size(); i++)
			{
				float3 explosionPosition = ss.explosionData.at(i).pos;
				float explosionRadius = ss.explosionData.at(i).radius;

				m_explosions.push_back(explosionPosition);

				//std::cout << "Explosion recieved! : (" << explosionPosition.x << ", " << explosionPosition.y << ", " << explosionPosition.z << ")." << std::endl;
			}
		}

		if (ss.bombData.size() > 0)
		{
			for (int i = 0; i < ss.bombData.size(); i++)
			{
				BombMovement bm;
				bm.positions = ss.bombData.at(i).positions;
				bm.directions = ss.bombData.at(i).directions;
				bm.color = ss.bombData.at(i).color;

				m_bombs.push_back(bm);

				//std::cout << "Explosion recieved! : (" << explosionPosition.x << ", " << explosionPosition.y << ", " << explosionPosition.z << ")." << std::endl;
			}
		}


		//Handle the incoming package

		//Updating lobbylist or client ID
		if (ss.chatMessage.substr(0, 11) == "Client ID: ") 
		{
			m_clientId = std::stoi(ss.chatMessage.substr(11, ss.chatMessage.find('\n') - 11));

			//Update lobby list
			size_t currentPos = ss.chatMessage.find('\n') + 1;
			while (ss.chatMessage.substr(currentPos, 6) == "Lobby ") 
			{
				currentPos += 6;
				lobbyInfo newLobby;
				newLobby.lobbyID = std::stoi(ss.chatMessage.substr(currentPos, ss.chatMessage.find('\n', currentPos) - currentPos));


				currentPos = ss.chatMessage.find('\n', currentPos) + 1;
				if (ss.chatMessage.substr(currentPos, 8) == "Players ")
				{
					currentPos += 8;
					newLobby.nrOfPlayers = std::stoi(ss.chatMessage.substr(currentPos, ss.chatMessage.find('\n', currentPos) - currentPos));
					currentPos = ss.chatMessage.find('\n', currentPos) + 1;
				}

				//Do we already have this lobby?
				bool foundLobby = false;
				for (size_t i = 0; i < m_lobbys.size(); i++) 
				{
					if (m_lobbys.at(i).lobbyID == newLobby.lobbyID)
					{
						foundLobby = true;

						m_lobbys.at(i).nrOfPlayers = newLobby.nrOfPlayers;

						break;
					}
				}

				//We didnt have this lobby, add it to the list
				if(!foundLobby) 
				{
					m_lobbys.push_back(newLobby);
				}
			}
		}
		else if (ss.chatMessage.substr(0, 10) == "Lobby ID: ")
		{
			m_lobbyId = std::stoi(ss.chatMessage.substr(10, ss.chatMessage.find("\n")));
			m_seed = std::stoi(ss.chatMessage.substr(ss.chatMessage.find("Seed: ") + 6, ss.chatMessage.size()));
			std::string temp = "Joined lobby " + std::to_string(m_lobbyId) + "\n";
			m_chatText.append(temp);

			std::string tempCommand = "/setName " + m_name;
			sendCommand(tempCommand);
		}
		else if (ss.chatMessage.size() > 0)
		{
			m_chatText.append(ss.chatMessage);
		}

		receivedPackets.pop_front();
	}
}

void Client::receivePackage()
{
	sf::Packet packet;
	if (m_connected)
	{
		sf::Socket::Status status = m_socket.receive(packet);

		if (status == sf::Socket::Done)
		{
			receivedPackets.push_back(packet);
		}

		handleStatus(status);
	}
}

void Client::receivePackageForMultithreaded()
{
	sf::Packet packet;
	while (m_runThread)
	{
		if (m_connected)
		{
			sf::Socket::Status status = m_socket.receive(packet);

			if (status == sf::Socket::Done)
			{
				receivedPackets.push_back(packet);
			}
			handleStatus(status);
		}
		else
		{
			//Yield(); //Research this
			Sleep(1);
		}
	}
}

void Client::receiveUdpMessage()
{
	//std::cout << "Hello I am a thread and I am receiving UDP packages " << std::endl;
	//client.cUdpSocket->bind(SERVER_PORT);


	while (true)
	{
		//Receive the packet
		sf::Packet incomingPacket;

		//ClientToServerMessage csm;
		std::vector<PlayerData> playerData;

		sf::IpAddress sender;
		unsigned short port;
		//sf::Socket::Status status = client.cUdpSocket->receive(incomingPacket, sender, port);
		sf::Socket::Status status = m_udpSocket.receive(incomingPacket, sender, port);

		//if ()

		//std::cout << "IP: " << sender << " Port: " << port << "\n";

		switch (status)
		{
		case sf::Socket::Done:
			//std::cout << "Received packet!" << std::endl;
			//Peek and push to correct lobby
			int temp;
			incomingPacket >> temp;
			incomingPacket >> playerData;

			
			//std::cout << playerData.at(0).playerName;

			if (playerData.size() > 0)
			{
				std::cout << "Here";
				m_playersInfoString.clear();
				for (int i = 0; i < playerData.size(); i++)
				{
					if (playerData.at(i).playerId == m_clientId)
					{
						m_pingTime = playerData.at(i).pingTime;
					}

					std::string tempString = playerData.at(i).playerName;
					if (tempString == "Player")
					{
						tempString.append(" ");
						tempString.append(std::to_string(playerData.at(i).playerId));
					}
					tempString.append(" (");
					tempString.append(std::to_string(playerData.at(i).pingTime));
					tempString.append("ms)");
					m_playersInfoString.push_back(tempString);
				}

				for (int i = 0; i < playerData.size(); i++)
				{
					//print positions of all players
					//ErrorLogger::logFloat3("Player " + std::to_string(ss.playerData.at(i).playerId) + " position: ", ss.playerData.at(i).positions);

					if (playerData.at(i).playerId != m_clientId)
					{
						bool exists = false;
						for (int j = 0; j < m_enemies.size(); j++)
						{
							if (playerData.at(i).playerId == m_enemies.at(j).id)
							{
								m_enemies.at(j).pos = playerData.at(i).positions;
								m_enemies.at(j).dir = playerData.at(i).directions;
								m_enemies.at(j).rot = playerData.at(i).rotation;
								m_enemies.at(j).color = playerData.at(i).color;
								exists = true;
								break;
							}
						}

						if (!exists)
						{
							Enemy e;
							e.id = playerData.at(i).playerId;
							e.pos = playerData.at(i).positions;
							e.rot = playerData.at(i).rotation;
							e.dir = playerData.at(i).directions;
							e.color = playerData.at(i).color;
							m_enemies.push_back(e);
						}
					}
				}

				for (int i = 0; i < m_enemies.size(); i++)
				{
					bool exists = false;
					for (int j = 0; j < playerData.size(); j++)
					{
						if (m_enemies.at(i).id == playerData.at(j).playerId)
							exists = true;
					}

					if (!exists)
						m_enemies.erase(m_enemies.begin() + i);
				}
			}
	

			break;
		case sf::Socket::NotReady:
			std::cout << "Error receiving packet : Not ready" << std::endl;
			break;
		case sf::Socket::Partial:
			std::cout << "Error receiving packet : Partial" << std::endl;
			break;
		case sf::Socket::Disconnected:
			std::cout << "Error receiving packet : Disconnected" << std::endl;
			break;
		case sf::Socket::Error:
			std::cout << "Error receiving packet : Error" << std::endl;
			break;
		default:
			std::cout << "Error receiving packet : Unhandled" << std::endl;
			break;
		}
	}
}

void Client::startReceivingThread()
{
	m_runThread = true;
	m_receivePacketThread = new std::thread(&Client::receivePackageForMultithreaded, this);
}

void Client::UpdatePosition()
{
	if (m_lobbyId != UINT8_MAX)
	{

	}
}

sf::Socket::Status Client::sendClientToServer(ClientToServerMessage msg)
{
	sf::Packet packet;
	sf::Socket::Status status;

	std::string message = msg.chatMessage.stringMsg;
	if (message.substr(0, 8) == "/setName" && message.size() > 8)
		saveNameToFile(message.substr(9, message.size()));

	packet << msg;

	status = m_socket.send(packet);

	handleStatus(status);

	return status;
}

void Client::sendCommand(std::string s)
{
	ChatMessage cm;
	cm.stringMsg = s;
	cm.timeStamp = convertNowToString();

	ClientToServerMessage csm;
	csm.chatMessage = cm;
	csm.iLobby = m_lobbyId;
	csm.clientId = m_clientId;
	csm.terrainChange = false;
	sendClientToServer(csm);
}

bool Client::attemptConnection()
{
	m_socket.setBlocking(true);
	bool connected = false;
	sf::Socket::Status status = m_socket.connect(SERVER_IP, SERVER_PORT, sf::seconds(2));

	if (status == sf::Socket::Status::Done)
	{
		connected = true;
		m_chatText.append("Connected to server\n");

		m_udpSocket.setBlocking(true);
		m_udpReceiverThread = new std::thread(&Client::receiveUdpMessage, this);
	}

	handleStatus(status);

	return connected;
}

void Client::imguiProperties()
{
	static std::string inputStr = "";
	if (ImGui::Begin("Server Chat Window", NULL, ImGuiWindowFlags_AlwaysAutoResize))
	{
		ImGui::InputTextMultiline("#420", &m_chatText, ImVec2(300, 250), ImGuiInputTextFlags_ReadOnly);
		ImGui::SetNextItemWidth(200);
		bool updated = ImGui::InputText("##69", &inputStr, ImGuiInputTextFlags_EnterReturnsTrue);
		ImGui::SameLine();
		ImGui::SetNextItemWidth(50);
		if ((ImGui::Button("Send") || updated) && m_connected)
		{
			ChatMessage cm;
			cm.stringMsg = inputStr;
			cm.timeStamp = convertNowToString();
			m_csm.chatMessage = cm;

			inputStr.clear();
		}
	}
	ImGui::End();

	if (ImGui::Begin("Lobby list"))
	{
		if (m_lobbyId < UINT8_MAX)
		{
			static std::string newName;
			ImGui::InputText("Name", &newName);
			static float3 newColor = float3(1.0f, 0.0f, 0.0f);
			ImGui::ColorEdit3("Color", &newColor.x);

			if (ImGui::Button("Set Name"))
			{
				sendCommand("/setName " + newName);
			}

			ImGui::SameLine();
			if (ImGui::Button("Set Color"))
			{
				std::string command = "/setColor ";

				if (int(newColor.x * 99) < 10)
					command.append("0" + std::to_string(int(newColor.x * 99)));
				else
					command.append(std::to_string(int(newColor.x * 99)));

				if (int(newColor.y * 99) < 10)
					command.append("0" + std::to_string(int(newColor.y * 99)));
				else
					command.append(std::to_string(int(newColor.y * 99)));

				if (int(newColor.z * 99) < 10)
					command.append("0" + std::to_string(int(newColor.z * 99)));
				else
					command.append(std::to_string(int(newColor.z * 99)));

				m_playerColor = newColor;
				sendCommand(command);
			}

			for (int i = 0; i < m_playersInfoString.size(); i++)
			{
				ImGui::BulletText(m_playersInfoString.at(i).c_str());
			}
		}
		else
		{
			for (size_t i = 0; i < m_lobbys.size(); i++)
			{
				std::string buttonName = "Join lobby ";
				std::string lobbyId = std::to_string(m_lobbys.at(i).lobbyID);

				buttonName.append(lobbyId.c_str());
				if (ImGui::Button(buttonName.c_str()))
				{
					std::string command = "/join ";
					command.append(lobbyId.c_str());
					sendCommand(command.c_str());
				}
				ImGui::Text("Current players: %i", m_lobbys.at(i).nrOfPlayers);
			}
		}
	}
	ImGui::End();
	
	if (ImGui::Begin("Game Time"))
	{
		ImGui::Text("Time: %f", gameTimeLimit);
	}
	ImGui::End();
}

bool Client::getNetworkAcitve() const
{
	return m_networkActive;
}

void Client::setNetworkActive(bool b)
{
	m_networkActive = b;
}

void Client::dealDamageToPlayer(int id, int dmg)
{
	DamageEvent de;
	de.playerId = id;
	de.dmg = dmg;
	m_playerDamage.push_back(de);
}

void Client::resetClientInfo()
{
	m_runThread = false;
	m_socket.disconnect();
	m_connected = false;
	m_clientId = NULL;
	m_lobbyId = UINT8_MAX;
	m_lobbys.clear();

	ChatMessage cm;
	cm.stringMsg = "";
	cm.timeStamp = convertNowToString();
	m_csm.chatMessage = cm;
	m_csm.terrainChange = false;
	m_csm.clientId = m_clientId;
	m_csm.iLobby = m_lobbyId;
}

void Client::handleStatus(sf::Socket::Status _status)
{
	switch (_status)
	{
	case sf::Socket::Done:
		m_connected = true;
		m_socket.setBlocking(false);
		break;
	case sf::Socket::NotReady:
		break;
	case sf::Socket::Partial:
		m_chatText.append("Only partial connection to server\n");
		m_socket.disconnect();
		break;
	case sf::Socket::Disconnected:
		m_chatText.append("Disconnected while connecting to server\n");
		resetClientInfo();
		break;
	case sf::Socket::Error:
		m_chatText.append("Error connecting to server\n");
		m_socket.disconnect();
		break;
	default:
		break;
	}
}

std::string Client::readNameFromFile()
{
	std::ifstream file;
	std::string in, word;


	file.open(m_filePath);

	if (file.is_open())
	{
		std::getline(file, in);
		file.close();
		return in.substr(5, in.size());
	}
	else
	{
		return "Player";
	}
}

void Client::saveNameToFile(std::string name)
{
	m_name = name;
	std::ofstream file;

	file.open(m_filePath);

	if (file.is_open())
	{
		file << "name=" << name << "\n";
	}
	file.close();
}

Client::Client()
{
	m_clientId = NULL;
	m_name = readNameFromFile();
	m_connected = false;
	m_runThread = false;
	m_chatText.clear();
	m_chatText.append("Client initialised\n");
	m_nextTick = m_timer.getTimePassed();

	m_ticktime = 1.0 / CLIENT_TICK_RATE;

	ChatMessage cm;
	cm.stringMsg = "";
	cm.timeStamp = convertNowToString();
	m_csm.chatMessage = cm;
	m_csm.terrainChange = false;
	//m_playerColor = float3(float(rand() % 1000) / 1000.f, float(rand() % 1000) / 1000.f, float(rand() % 1000) / 1000.f);
	m_playerColor = float3(1, 0, 0);
}

Client::~Client()
{
	m_runThread = false;
	m_socket.disconnect();
	m_connected = false;
	if (m_receivePacketThread != nullptr)
	{
		m_receivePacketThread->join();
		delete m_receivePacketThread;
	}
}

void Client::update()
{
	if (IO::get()->keyPressed(DirectX::Keyboard::O))
		m_networkActive = !m_networkActive;

	if (m_networkActive)
	{
		ThreadPool::getInstance()->queue([this] {
			this->run();
			});
		imguiProperties();
	}
}

void Client::run()
{
	if (m_workMutex.try_lock())
	{
		//Only one thread to work with networking at any given time

		if (!m_connected)
		{

			if (m_receivePacketThread != nullptr)
			{
				//If we have a thread dedicated to receiving packets, not needed while not connected
				m_receivePacketThread->join();
				delete m_receivePacketThread;
				m_receivePacketThread = nullptr;
			}

			//Connect to the server
			m_connected = attemptConnection();

			// Start receiving packets if connected
			if (m_connected)
			{
				startReceivingThread();
			}
		}
		if (m_connected) //Dont else this as the two if statements can happen simultaneously
		{
			tick();
			m_timer.update();

			m_bombTimer -= m_timer.getDt();

			handlePackages();
		}
		m_workMutex.unlock();
	}
}

void Client::tick()
{
	if (m_connected)
	{
		//handlePackages();

		if (m_timer.getTimePassed() > m_nextTick)
		{
			//TODO: Look into potential problems with += m_ticktime instead of using the actual time passed.
			m_nextTick += m_ticktime;
			//std::cout << "Actual: " << m_timer.getTimePassed() << std::endl;
			if (m_lobbyId == UINT8_MAX)
			{
				sendCommand("/getLobbyList");
			}
			else
			{

			//UpdatePosition();

				m_csm.color = m_playerColor;

				if (Controls::getInstance()->controlDown(Controls::ControlFunction::DIG))
				{
					m_csm.terrainChange = true;
					m_csm.ed.radius = 0.1f;
					m_csm.ed.pos = Graphics::getInstance()->getCamera(0).getPosition() + Graphics::getInstance()->getCamera(0).getForward() * 0.1f;
					//std::cout << "Explosion sent! : (" << m_csm.ed.pos.x << ", " << m_csm.ed.pos.y << ", " << m_csm.ed.pos.z << ")." << std::endl;
				}
				if (m_bombTimer <= 0.0 && Controls::getInstance()->controlDown(Controls::ControlFunction::THROW))
				{
					m_bombTimer = 0.2;
					m_csm.bombThrown = true;
					m_csm.bm.directions = Graphics::getInstance()->getCamera(0).getForward();
					m_csm.bm.positions = Graphics::getInstance()->getCamera(0).getPosition() + Graphics::getInstance()->getCamera(0).getForward() * 0.5f;
					m_csm.bm.color = m_playerColor * 2.0f;
					//std::cout << "Explosion sent! : (" << m_csm.ed.pos.x << ", " << m_csm.ed.pos.y << ", " << m_csm.ed.pos.z << ")." << std::endl;
				}

			m_csm.playerDamage = m_playerDamage;

			ClientToServerMessage temp = m_csm;

			m_csm.chatMessage.stringMsg = "";
			m_csm.chatMessage.timeStamp = convertNowToString();
			m_csm.clientId = m_clientId;
			m_csm.iLobby = m_lobbyId;
			m_csm.terrainChange = false;
			m_csm.bombThrown = false;
			m_playerDamage.clear();

			sendClientToServer(temp);


			//UDP test
			PlayerPosition playerPos;
			playerPos.lobbyIndex = m_lobbyId;
			playerPos.clientId = m_clientId;
			playerPos.playerName = m_name;
			playerPos.position = Graphics::getInstance()->getCamera(0).getPosition();
			playerPos.rotation = Graphics::getInstance()->getCamera(0).getRotation();
			sf::Packet packet;
			packet << playerPos;
			m_udpSocket.send(packet, SERVER_IP, SERVER_PORT);
		}
	}

}

std::vector<Enemy>* Client::getEnemies()
{
	return &m_enemies;
}

uint32_t Client::getSeed() const
{
	return m_seed;
}

std::vector<float3>* Client::getExplosionPositions()
{
	return &m_explosions;
}

std::vector<BombMovement>* Client::getBombPositions()
{
	return &m_bombs;
}

//Laptop 14
//Desktop 25