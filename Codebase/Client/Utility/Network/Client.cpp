#include "pch.h"
#include "Client.h"
#include "ErrorLogger.h"
#include "Graphics.h"
#include "Controls.h"
#include "Events.h"

Client Client::m_this;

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

	m_playerColor = float3(0.8f, 0.8f, 0.8f);

	m_bombDataStream = std::make_shared<std::deque<BombData>>();
	m_dropEvents = std::make_shared<std::deque<DropEvent>>();
	m_enemyBombMutex = std::make_shared<std::mutex>();
	m_clientBombMutex = std::make_shared<std::mutex>();
}

Client::~Client()
{
	m_runThread = false;
	m_runUdpThread = false;

	m_tcpSocket.disconnect();
	m_connected = false;
	if (m_receivePacketThread != nullptr)
	{
		m_receivePacketThread->join();
		delete m_receivePacketThread;
	}
	if (m_udpReceiverThread != nullptr)
	{
		m_udpReceiverThread->join();
		delete m_udpReceiverThread;
	}
}

void Client::clearReadySet()
{
	for (size_t i = 0; i < m_readySet.size(); i++)
	{
		m_readySet.at(i).name = L"Open slot";
		m_readySet.at(i).playerId = NULL;
		m_readySet.at(i).readyState = false;
	}
}

Client* Client::getInstance()
{
	return &m_this;
}

void Client::handlePackages()
{
	while (m_receivedPackets.size() > 0)
	{
		m_receivedPacketsMutex.lock();
		sf::Packet incomingPacket = m_receivedPackets.front();
		m_receivedPacketsMutex.unlock();
		SnapShot ss;
		incomingPacket >> ss;

		if (ss.ping)
		{
			//sendCommand("/retPing");
			ClientToServer::Header header;
			header.clientId = m_clientId;
			header.lobbyId = m_lobbyId;

			sf::Packet packet;
			packet << header;
			packet << ClientToServer::packageType::Ping;
			m_tcpSocket.send(packet); //Returned immediately
		}

		m_gameTimeLimit = ss.gameTimeLimit;

		for (int i = 0; i < ss.explosionData.size(); i++)
		{
			ExplosionData explosion;
			explosion.pos = ss.explosionData.at(i).pos;
			explosion.radius = ss.explosionData.at(i).radius;
			explosion.explosionId = ss.explosionData.at(i).explosionId;

			m_explosions.push_back(explosion);
		}

		for (int i = 0; i < ss.mineralData.size(); i++)
		{
			MineralDamageEvent mde;
			mde.playerId = ss.mineralData.at(i).playerId;
			mde.mineralId = ss.mineralData.at(i).mineralId;
			mde.dmg = ss.mineralData.at(i).dmg;

			m_receivedMineralDamage.push_back(mde);
		}

		for (int i = 0; i < ss.dropEvents.size(); i++)
		{
			DropEvent de;
			de.active = ss.dropEvents.at(i).active;
			de.remove = ss.dropEvents.at(i).remove;
			de.dropId = ss.dropEvents.at(i).dropId;
			de.sourceId = ss.dropEvents.at(i).sourceId;
			de.pos = ss.dropEvents.at(i).pos;
			de.score = ss.dropEvents.at(i).score;
			m_dropEvents->push_back(de);
		}

		if (ss.readyData.size() > 0)
		{
			m_readySet.clear();
			bool allReady = true;
			for (size_t i = 0; i < ss.readyData.size(); i++)
			{
				m_readySet.push_back(ss.readyData.at(i));

				if (allReady)
				{
					allReady = ss.readyData.at(i).readyState;
				}
			}
			if (allReady)
			{
				//Start countdown
				m_countDownStarted = true;
				resetScoreBoard();
			}
		}

		//TCP streaming
		if (ss.playerData.size() > 0 && !m_useUdp)
		{
			handlePlayerData(ss.playerData);
		}

		//Updating lobbylist or client ID
		if (ss.chatMessage.substr(0, 11) == "Client ID: ")
		{
			m_clientId = std::stoi(ss.chatMessage.substr(11, ss.chatMessage.find('\n') - 11));

			//Update lobby list
			size_t currentPos = ss.chatMessage.find('\n') + 1;
			while (ss.chatMessage.substr(currentPos, 6) == "Lobby ")
			{
				currentPos += 6;
				LobbyInfo newLobby;
				newLobby.lobbyID = std::stoi(ss.chatMessage.substr(currentPos, ss.chatMessage.find('\n', currentPos) - currentPos));


				currentPos = ss.chatMessage.find('\n', currentPos) + 1;
				if (ss.chatMessage.substr(currentPos, 8) == "Players ")
				{
					currentPos += 8;
					newLobby.nrOfPlayers = std::stoi(ss.chatMessage.substr(currentPos, ss.chatMessage.find('\n', currentPos) - currentPos));
					currentPos = ss.chatMessage.find('\n', currentPos) + 1;
				}

				newLobby.status = ss.chatMessage.substr(currentPos, (ss.chatMessage.find('\n', currentPos) + 1) - currentPos);

				currentPos = currentPos = ss.chatMessage.find('\n', currentPos) + 1;

				//Do we already have this lobby?
				bool foundLobby = false;
				for (size_t i = 0; i < m_lobbys.size(); i++)
				{
					if (m_lobbys.at(i).lobbyID == newLobby.lobbyID)
					{
						foundLobby = true;

						m_lobbys.at(i).nrOfPlayers = newLobby.nrOfPlayers;

						m_lobbys.at(i).status = newLobby.status;

						break;
					}
				}

				//We didnt have this lobby, add it to the list
				if (!foundLobby)
				{
					m_lobbys.push_back(newLobby);
				}
			}
		}
		//Join a lobby
		else if (ss.chatMessage.substr(0, 10) == "Lobby ID: ")
		{
			m_lobbyId = std::stoi(ss.chatMessage.substr(10, ss.chatMessage.find("\n")));
			std::string temp = "Joined lobby " + std::to_string(m_lobbyId) + "\n";
			m_chatText.append(temp);

			//std::string tempCommand = "/setName " + m_name;
			//sendCommand(tempCommand);
			m_tcpPacket << ClientToServer::packageType::SetName;
			m_tcpPacket << m_name;
		}
		else if (ss.chatMessage.substr(0, 6) == "Seed: ")
		{
			m_seed = std::stoi(ss.chatMessage.substr(ss.chatMessage.find("Seed: ") + 6, ss.chatMessage.size()));
			std::cout << "Recieved string: " + ss.chatMessage + ". Seed put to: " + std::to_string(m_seed) << std::endl;
		}
		else if (ss.chatMessage.size() > 0)
		{
			m_chatText.append(ss.chatMessage);
		}

		if (ss.gameOver)
		{
			if (!m_gameOver)
			{
				m_postMatch = true;
				resetReadySet();
			}

			m_gameOver = true;
			//m_inMatch = false;
		}

		if (!ss.scoreBoard.empty())
		{
			for (size_t i = 0; i < ss.scoreBoard.size(); i++)
			{
				m_scoreBoard[i] = ss.scoreBoard.at(i);
			}

		}

		m_matchStarted = ss.loaded;
		m_receivedPacketsMutex.lock();
		m_receivedPackets.pop_front();
		m_receivedPacketsMutex.unlock();
	}
}

void Client::receivePackage()
{
	sf::Packet packet;
	if (m_connected)
	{
		sf::Socket::Status status = m_tcpSocket.receive(packet);

		if (status == sf::Socket::Done)
		{
			m_receivedPacketsMutex.lock();
			m_receivedPackets.push_back(packet);
			m_receivedPacketsMutex.unlock();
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
			sf::Socket::Status status = m_tcpSocket.receive(packet);

			if (status == sf::Socket::Done)
			{
				m_receivedPacketsMutex.lock();
				m_receivedPackets.push_back(packet);
				m_receivedPacketsMutex.unlock();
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
	//Only used while in a lobby
	while (m_runUdpThread)
	{
		if (m_selector.wait(sf::seconds(0.01f)))
		{
			//Receive the packet
			sf::Packet incomingPacket;
			std::vector<PlayerData> playerData;

			sf::IpAddress sender;
			unsigned short port;
			m_udpSocketMutex.lock();
			sf::Socket::Status status = m_udpSocket.receive(incomingPacket, sender, port);
			m_udpSocketMutex.unlock();

			switch (status)
			{
			case sf::Socket::Done:
				//std::cout << "Received packet!" << std::endl;
				int temp;
				incomingPacket >> temp;
				incomingPacket >> playerData;

				if (playerData.size() > 0)
				{
					m_useUdp = true;
					m_udpTimer.reset();
					handlePlayerData(playerData);
				}

				break;
			case sf::Socket::NotReady:
				std::cout << "Error receiving UDP packet : Not ready" << std::endl;
				break;
			case sf::Socket::Partial:
				std::cout << "Error receiving UDP packet : Partial" << std::endl;
				break;
			case sf::Socket::Disconnected:
				std::cout << "Error receiving UDP packet : Disconnected" << std::endl;
				break;
			case sf::Socket::Error:
				std::cout << "Error receiving UDP packet : Error" << std::endl;
				break;
			default:
				std::cout << "Error receiving UDP packet : Unhandled" << std::endl;
				break;
			}
		}
	}
	std::cout << "receiveUdpMessage() thread ended." << std::endl;
}

void Client::handlePlayerData(std::vector<PlayerData> playerData)
{
	//Create info string for lobby list
	m_playersInfoString.clear();
	for (int i = 0; i < playerData.size(); i++)
	{
		if (playerData.at(i).playerId == m_clientId)
			m_pingTime = playerData.at(i).pingTime;

		std::string tempString = playerData.at(i).playerName;
		if (tempString == "Player")
		{
			tempString.append(" ");
			tempString.append(std::to_string(playerData.at(i).playerId));
		}
		tempString.append("   (");
		tempString.append(std::to_string((int)std::ceil(playerData.at(i).pingTime)));
		tempString.append(" ms)\n");

		tempString.append("Inventory: ");
		tempString.append(std::to_string(playerData.at(i).scoreInventory));
		tempString.append("   Bank: ");
		tempString.append(std::to_string(playerData.at(i).scoreBank));

		ScoreBoardData sbd;
		sbd.data = tempString;
		sbd.color = playerData.at(i).color;
		m_playersInfoString.push_back(sbd);

	}


	//Update or create enemy players
	for (int i = 0; i < playerData.size(); i++)
	{
		if (playerData.at(i).playerId != m_clientId)
		{
			for (int bombIndex = 0; bombIndex < playerData.at(i).bd.size(); bombIndex++)
			{
				m_enemyBombMutex->lock();
				m_bombDataStream->push_back(playerData.at(i).bd.at(bombIndex));
				m_enemyBombMutex->unlock();
			}

			bool exists = false;
			for (int j = 0; j < m_enemies.size(); j++)
			{
				if (playerData.at(i).playerId == m_enemies.at(j).id)
				{
					exists = true;

					m_enemies.at(j).pos = playerData.at(i).positions;
					m_enemies.at(j).health = playerData.at(i).health;
					m_enemies.at(j).scoreInventory = playerData.at(i).scoreInventory;
					m_enemies.at(j).scoreBank = playerData.at(i).scoreBank;
					m_enemies.at(j).dir = playerData.at(i).directions;
					m_enemies.at(j).rot = playerData.at(i).rotation;
					m_enemies.at(j).color = playerData.at(i).color;
					m_enemies.at(j).digging = playerData.at(i).dig;
					m_enemies.at(j).gd = playerData.at(i).gd;

					break;
				}
			}

			if (!exists)
			{
				Enemy e;
				e.id = playerData.at(i).playerId;
				e.pos = playerData.at(i).positions;
				e.health = playerData.at(i).health;
				e.scoreInventory = playerData.at(i).scoreInventory;
				e.scoreBank = playerData.at(i).scoreBank;
				e.rot = playerData.at(i).rotation;
				e.dir = playerData.at(i).directions;
				e.color = playerData.at(i).color;
				e.digging = playerData.at(i).dig;
				e.gd = playerData.at(i).gd;
				m_enemies.push_back(e);
			}
		}
		else
		{
			m_playerHealth = playerData.at(i).health;
			m_playerScoreInventory = playerData.at(i).scoreInventory;
			m_playerScoreBank = playerData.at(i).scoreBank;
		}
	}

	//Remove players not in lobby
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

void Client::startReceivingThread()
{
	//Start regular receiver thread
	m_runThread = true;
	m_receivePacketThread = new std::thread(&Client::receivePackageForMultithreaded, this);

	std::cout << "TCP thread ID :" << std::hex << m_receivePacketThread->get_id() << std::endl;

	//Start UDP receiver thread
	m_udpSocket.setBlocking(true);
	m_udpSocket.bind(m_udpSocket.AnyPort);
	m_selector.add(m_udpSocket);
	m_runUdpThread = true;
	m_udpReceiverThread = new std::thread(&Client::receiveUdpMessage, this);
	std::cout << "UDP thread ID :" << std::hex << m_udpReceiverThread->get_id() << std::endl;
}

/*sf::Socket::Status Client::sendClientToServer(ClientToServerMessage msg)
{
	sf::Packet packet;
	sf::Socket::Status status;

	std::string message = msg.chatMessage.stringMsg;
	if (message.substr(0, 8) == "/setName" && message.size() > 8)
		saveNameToFile(message.substr(9, message.size()));

	packet << msg;


	status = m_tcpSocket.send(packet);

	handleStatus(status);

	return status;
}*/


void Client::sendClientInfoToServer() //UDP
{
	ClientInformation clientInfo;
	clientInfo.lobbyIndex = m_lobbyId;
	clientInfo.clientId = m_clientId;
	clientInfo.color = m_playerColor;

	if (m_lobbyId != UINT8_MAX)
	{
		clientInfo.position = Graphics::getInstance()->getCamera(0).getPosition();
		clientInfo.rotation = Graphics::getInstance()->getCamera(0).getRotation();
	}
	else
	{
		clientInfo.position = float3(0, 0, 0);
		clientInfo.rotation = float3(0, 0, 0);
	}

	sf::Packet packet;
	packet << clientInfo;
	m_udpSocketMutex.lock();
	m_udpSocket.send(packet, m_serverIP, SERVER_PORT);
	m_udpSocketMutex.unlock();
}

/*void Client::sendCommand(std::string s)
{
	ChatMessage cm;
	cm.stringMsg = s;
	cm.timeStamp = convertNowToString();

	ClientToServerMessage csm;
	csm.chatMessage = cm;
	csm.iLobby = m_lobbyId;
	csm.clientId = m_clientId;
	sendClientToServer(csm);
}*/


bool Client::attemptConnection()
{
	m_tcpSocket.setBlocking(true);
	bool connected = false;
	m_connectingTo = ConnectTo::Server;
	sf::Socket::Status status = m_tcpSocket.connect(m_serverIP, SERVER_PORT, sf::seconds(2));

	if (status == sf::Socket::Status::Done)
	{
		connected = true;
		m_lobbyId = UINT8_MAX;
		m_chatText.append("Connected to server\n");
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
			//ClientToServer::ChatMessage cm;
			//cm.stringMsg = inputStr;
			//cm.timeStamp = convertNowToString();
			//m_csm.chatMessage = cm;

			m_tcpPacket << ClientToServer::packageType::Chat;
			m_tcpPacket << inputStr;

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
			static float3 newColor = m_playerColor;
			ImGui::ColorEdit3("Color", &newColor.x);

			if (ImGui::Button("Set Name"))
			{
				//sendCommand("/setName " + newName);
				m_tcpPacket << ClientToServer::packageType::SetName;
				m_tcpPacket << newName;
			}

			ImGui::SameLine();
			if (ImGui::Button("Set Color"))
			{
				/*std::string command = "/setColor ";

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
*/
				
				m_playerColor = newColor;
				//sendCommand(command);
				m_tcpPacket << ClientToServer::packageType::SetColor;
				m_tcpPacket << newColor;
			}

			for (int i = 0; i < m_playersInfoString.size(); i++)
			{
				ImGui::BulletText(m_playersInfoString.at(i).data.c_str());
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
					//std::string command = "/join ";
					//command.append(lobbyId.c_str());
					//sendCommand(command.c_str());

					joinLobby(m_lobbys.at(i).lobbyID);
				}
				ImGui::Text("Current players: %i", m_lobbys.at(i).nrOfPlayers);
			}
		}
	}
	ImGui::End();
}

void Client::simpleImgui()
{
	float winPosX = Graphics::getInstance()->getScreenSize().x / 2.0f - 130.0f;
	float winPosY = Graphics::getInstance()->getScreenSize().y / 2.0f + 80.0f;
	ImGui::SetNextWindowPos(ImVec2(winPosX, winPosY));
	ImGui::SetNextWindowSize(ImVec2(240.0f, 60.0f));

	if (ImGui::Begin("Name Selector", NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse))
	{
		static std::string newName;
		ImGui::InputText("", &newName);
		ImGui::SameLine();
		if (ImGui::Button("Set Name"))
		{
			//sendCommand("/setName " + newName.substr(0, 12));
			m_tcpPacket << ClientToServer::packageType::SetName;
			m_tcpPacket << newName.substr(0, 12);
		}
			
	}
	ImGui::End();
}

bool Client::getNetworkActive() const
{
	return m_networkActive;
}

void Client::setNetworkActive(bool b)
{
	m_networkActive = b;
}

void Client::dealDamageToPlayer(int id, float dmg)
{
	if (m_connected)
	{
		ClientToServer::PlayerDamage de;
		de.playerId = id;
		de.dmg = dmg;
		//m_playerDamage.push_back(de);

		m_tcpPacket << ClientToServer::packageType::Damage;
		m_tcpPacket << de;
	}
}

void Client::dealDamageToMineral(int id, int dmg)
{
	if (m_connected)
	{
		ClientToServer::MineralDamage mde;
		//mde.playerId = m_clientId;
		mde.mineralId = id;
		mde.dmg = dmg;
		//m_mineralDamage.push_back(mde);
		m_tcpPacket << ClientToServer::packageType::Mineral;
		m_tcpPacket << mde;
	}
}

void Client::addScore(int score)
{
	//m_csm.scoreChange += score;

	m_tcpPacket << ClientToServer::packageType::Score;
	m_tcpPacket << score;
}

void Client::createDrop(float3 pos, int score)
{
	ClientToServer::PlayerDrop de;
	de.active = true;
	de.remove = false;
	de.dropId = std::stoi(std::to_string(m_clientId) + std::to_string(m_dropCounter++));
	de.sourceId = m_clientId;
	de.position = pos;
	de.score = score;

	m_tcpPacket << ClientToServer::packageType::Drop;
	m_tcpPacket << de;
}

void Client::removeDrop(int id)
{
	ClientToServer::PlayerDrop de;
	de.active = true;
	de.remove = true;
	de.dropId = id;
	de.recieverId = m_clientId;
	//m_csm.de.push_back(de);

	m_tcpPacket << ClientToServer::packageType::Drop;
	m_tcpPacket << de;
}

/*void Client::clearCSM()
{
	m_csm.clientId = m_clientId;
	m_csm.iLobby = m_lobbyId;

	m_csm.chatMessage.stringMsg = "";
	m_csm.chatMessage.timeStamp = convertNowToString();
	m_csm.playerDamage.clear();
	m_csm.mineralDamage.clear();
	m_csm.de.clear();
	m_csm.scoreChange = 0;
	m_csm.despositToBank = false;
	m_csm.dig = false;

	m_csm.gd.stopGrapple = false;
	m_csm.gd.startGrapple = false;
	m_csm.gd.grapplePos = float3(0.0f);
	m_csm.gd.grappleDir = float3(0.0f);

	m_csm.bd.clear();
}*/


void Client::addExplosion(ClientToServer::Explosion exp)
{
	if (m_connected)
	{
		exp.explosionId = m_clientId;
		
		m_tcpPacket << ClientToServer::packageType::ExplosionEvent;
		m_tcpPacket << exp;

		//m_explosionsToSend.push_back(exp);
	}
}

void Client::resetClientInfo()
{
	std::cout << "resetClientInfo(): Disconnecting..." << std::endl;
	m_runThread = false;
	m_tcpSocket.disconnect();
	m_runUdpThread = false;
	m_connected = false;
	m_clientId = NULL;
	m_lobbyId = UINT8_MAX;
	m_lobbys.clear();

	//ChatMessage cm;
	//cm.stringMsg = "";
	//cm.timeStamp = convertNowToString();
	//m_csm.chatMessage = cm;
	//m_csm.clientId = m_clientId;
	//m_csm.iLobby = m_lobbyId;

	m_tcpPacket.clear();
}

void Client::resetScoreBoard()
{
	for (size_t i = 0; i < 8; i++)
	{
		m_scoreBoard[i].playerName = "";
		m_scoreBoard[i].bankedScore = -1;
		m_scoreBoard[i].inventoryScore = -1;
		m_scoreBoard[i].id = -1;
		m_scoreBoard[i].color = float3(0, 0, 0);
	}
}

void Client::handleStatus(sf::Socket::Status _status)
{
	switch (_status)
	{
	case sf::Socket::Done:
		m_connected = true;
		m_tcpSocket.setBlocking(false);
		break;
	case sf::Socket::NotReady:
		break;
	case sf::Socket::Partial:
		m_chatText.append("Only partial connection to server\n");
		m_tcpSocket.disconnect();
		break;
	case sf::Socket::Disconnected:
		m_chatText.append("Disconnected while connecting to server\n");
		resetClientInfo();
		break;
	case sf::Socket::Error:
		m_chatText.append("Error connecting to server\n");
		m_tcpSocket.disconnect();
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

void Client::update()
{
#if DEV_MODE
	if (IO::get()->keyPressed(DirectX::Keyboard::O))
	{
		IO::get()->setMouseModeAbsolute();
		m_networkActive = !m_networkActive;
		m_bruteForceNetwork = !m_bruteForceNetwork;
	}
#endif

	if (m_networkActive)
	{
		ThreadPool::getInstance()->queue([this] {
			this->run();
			});

#if DEV_MODE
		imguiProperties();
#endif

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
				std::cout << "Destroying the TCP thread because we arent connected" << std::endl;
				m_receivePacketThread->join();
				delete m_receivePacketThread;
				m_receivePacketThread = nullptr;
			}

			if (m_udpReceiverThread != nullptr)
			{
				m_udpReceiverThread->join();
				std::cout << "Destroying the UDP thread because we arent connected" << std::endl;
				delete m_udpReceiverThread;
				m_udpReceiverThread = nullptr;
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
			m_udpTimer.update();
			if (m_udpTimer.getTimePassed() > 1)
				m_useUdp = false;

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

		if (m_timer.getTimePassed() > m_nextTick)
		{
			//TODO: Look into potential problems with += m_ticktime instead of using the actual time passed.
			m_nextTick += m_ticktime;

			if (m_lobbyId == UINT8_MAX)
			{
				//sendCommand("/getLobbyList");
				m_tcpPacket << ClientToServer::packageType::GetLobbyList;
			}
			else
			{
				//m_csm.ed = m_explosionsToSend;
				//m_csm.playerDamage = m_playerDamage;
				//m_csm.mineralDamage = m_mineralDamage;
				//m_csm.despositToBank = m_depositToBank;

				for (int i = 0; i < m_clientDynamites.size(); i++)
				{
					//BombData bd;
					ClientToServer::PlayerBomb bomb;
					bomb.bombId = m_clientDynamites.at(i)->getDynamiteId();
					bomb.ownerId = m_clientDynamites.at(i)->getOwner();
					bomb.position = m_clientDynamites.at(i)->getPosition();
					bomb.rotation = m_clientDynamites.at(i)->getRotation();
					bomb.exploded = m_clientDynamites.at(i)->haveExploded();

					if (m_clientDynamites.at(i)->haveExploded())
					{
						m_clientBombMutex->lock();
						m_clientDynamites.erase(m_clientDynamites.begin() + i);
						m_clientBombMutex->unlock();
					}

					//m_csm.bd.push_back(bd);
					m_tcpPacket << ClientToServer::packageType::Bomb;
					m_tcpPacket << bomb;
					
				}

				//ClientToServerMessage temp = m_csm;

				//clearCSM();
				//m_playerDamage.clear();
				//m_mineralDamage.clear();
				//m_explosionsToSend.clear();
				//m_depositToBank = false;

				//--UDP--
				sendClientInfoToServer();

				//--TCP--
				sf::Socket::Status status;

				sf::Packet temp = m_tcpPacket;

				m_tcpPacket.clear();

				ClientToServer::Header header;
				header.clientId = m_clientId;
				header.lobbyId = m_lobbyId;
				m_tcpPacket << header;

				status = m_tcpSocket.send(temp);

				handleStatus(status);
			}
		}
	}
}

void Client::setServerIP(std::string ip)
{
	m_tcpSocket.disconnect();
	resetClientInfo();
	m_connected = false;
	m_serverIP = ip;
}

std::vector<Enemy>* Client::getEnemies()
{
	return &m_enemies;
}

std::vector<Client::LobbyInfo>* Client::getLobbies()
{
	return &m_lobbys;
}

uint32_t Client::getSeed() const
{
	return m_seed;
}

uint8_t Client::getLobbyId() const
{
	return m_lobbyId;
}

bool Client::isConnected() const
{
	return m_connected;
}

Client::ConnectTo Client::getConnectTo() const
{
	return m_connectingTo;
}

bool Client::getInMatch() const
{
	return m_inMatch;
}

void Client::setConnectTo(const ConnectTo newConnection)
{
	m_connectingTo = newConnection;
}

std::vector<ExplosionData>* Client::getExplosionPositions()
{
	return &m_explosions;
}


std::vector<MineralDamageEvent>* Client::getMineralEvents()
{
	return &m_receivedMineralDamage;
}

std::shared_ptr<std::deque<BombData>> Client::getEnemyBombData()
{
	return m_bombDataStream;
}

float Client::getMyHealth() const
{
	return m_playerHealth;
}

void Client::addHealth(float health)
{
	dealDamageToPlayer(m_clientId, -health);
}

void Client::depositMinerals()
{
	m_depositToBank = true;
}

int Client::getMyScoreInventory() const
{
	return m_playerScoreInventory;
}

int Client::getMyScoreBank() const
{
	return m_playerScoreBank;
}

float3 Client::getMyColor() const
{
	return m_playerColor;
}

float Client::getGameTimeRemaining() const
{
	return m_gameTimeLimit;
}

bool Client::getGameOver() const
{
	return m_gameOver;
}

bool Client::getCountDownStarted() const
{
	return m_countDownStarted;
}

bool Client::getMatchStarted() const
{
	return m_matchStarted;
}

bool Client::getBruteForceNetwork() const
{
	return m_bruteForceNetwork;
}

double Client::getCountDownTimer() const
{
	return m_matchStartTimer;
}

void Client::setGameOver(bool gameOver)
{
	m_gameOver = gameOver;
}

std::vector<ReadySet>* Client::getReadySet()
{
	return &m_readySet;
}

ScoreBoardEntry* Client::getScoreBoard()
{
	return m_scoreBoard;
}

bool Client::isScoreBoardEmpty() const
{
	bool isEmpty = true;
	for (size_t i = 0; i < MAX_PLAYERS_LOBBY; i++)
	{
		if (m_scoreBoard[i].bankedScore > 0 || m_scoreBoard[i].inventoryScore > 0)
		{
			isEmpty = false;
			break;
		}

	}
	return isEmpty;
}

bool Client::getPostMatch() const
{
	return m_postMatch;
}

void Client::setPostMatch(bool value)
{
	m_postMatch = value;
}

bool Client::isUsingUDP()
{
	return m_useUdp;
}

void Client::setDig(bool state)
{
	//m_csm.dig = state;
	m_tcpPacket << ClientToServer::packageType::Dig;
	m_tcpPacket << state;
}

void Client::startGrapple(bool state, float3 pos, float3 dir)
{
	//m_csm.gd.startGrapple = state;
	//m_csm.gd.grapplePos = pos;
	//m_csm.gd.grappleDir = dir;

	ClientToServer::Grapple gd;
	gd.startGrapple = state;
	gd.grapplePos = pos;
	gd.grappleDir = dir;

	m_tcpPacket << ClientToServer::packageType::GrappleEvent;
	m_tcpPacket << gd;
}

void Client::stopGrapple(bool state)
{
	//m_csm.gd.stopGrapple = state;
	ClientToServer::Grapple gd;
	gd.stopGrapple = state;
	m_tcpPacket << ClientToServer::packageType::GrappleEvent;
	m_tcpPacket << gd;
}

int Client::getId() const
{
	return m_clientId;
}

void Client::addToClientDynamites(std::shared_ptr<Dynamite> d)
{
	if (m_connected)
	{
		m_clientBombMutex->lock();
		m_clientDynamites.push_back(d);
		m_clientBombMutex->unlock();
	}
}

std::shared_ptr<std::mutex> Client::getEnemyBombMutex()
{
	return m_enemyBombMutex;
}

void Client::setReady(bool status)
{
	m_tcpPacket << ClientToServer::packageType::SetReady;
	m_tcpPacket << status;
}

void Client::doneLoadingMap()
{
	m_tcpPacket << ClientToServer::packageType::Loaded;
}

void Client::resetReadySet()
{
	for (size_t i = 0; i < m_readySet.size(); i++)
	{
		m_readySet.at(i).readyState = false;
	}
	m_matchStartTimer = 4.0;
	m_countDownStarted = false;
	m_inMatch = false;
}

void Client::updateCountDown(double dt)
{
	if (m_countDownStarted)
	{
		m_matchStartTimer -= dt;
		if (m_matchStartTimer <= 0.0)
		{
			//Start the match
			m_inMatch = true;

			m_useUdp = true;
			m_udpTimer.reset();
		}
	}
	else
	{
		//Reset timer
		m_matchStartTimer = 4.0;
	}
}

void Client::joinLobby(int id)
{
	m_tcpPacket << ClientToServer::packageType::JoinLobby;
	m_tcpPacket << id;
}

void Client::leaveLobby()
{
	//Client::getInstance()->sendCommand("/leave");
	m_tcpPacket << ClientToServer::packageType::LeaveLobby;
	m_lobbyId = UINT8_MAX;
	m_readySet.clear();
	m_inMatch = false;
	m_gameOver = false;
	m_matchStarted = false;
	m_countDownStarted = false;
	m_gameTimeLimit = -1.0f;
}

std::string Client::getName() const
{
	return m_name;
}

std::shared_ptr<std::deque<DropEvent>> Client::getDropEvents() const
{
	return m_dropEvents;
}

std::vector<ScoreBoardData> Client::getPlayerInfoString()
{
	return m_playersInfoString;
}
