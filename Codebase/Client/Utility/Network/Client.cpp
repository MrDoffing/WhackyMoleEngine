#include "pch.h"
#include "Client.h"
#include "ErrorLogger.h"
#include "Graphics.h"
#include "Controls.h"
#include "Events.h"
#include "Settings.h"

Client Client::m_this;

Client::Client()
{
	m_clientId = NULL;
	m_name = "Player";
	m_connected = false;
	m_runThread = false;
	m_chatText.clear();
	m_chatText.append("Client initialised\n");
	m_nextTick = m_timer.getTimePassed();

	m_ticktime = 1.0 / CLIENT_TICK_RATE;

	m_playerColor = float3(0.8f, 0.8f, 0.8f);

	m_bombDataStream = std::make_shared<std::deque<NetShared::PlayerBomb>>();
	m_allMineralStream = std::make_shared<std::deque<NetShared::MineralDropData>>();
	m_dropEvents = std::make_shared<std::deque<NetShared::PlayerDrop>>();
	m_dropEventsMutex = std::make_shared<std::mutex>();
	m_powerupEvents = std::make_shared<std::deque<NetworkPowerup>>();
	m_powerupBoxEvents = std::make_shared<std::deque<NetworkPowerupBox>>();
	m_enemyBombMutex = std::make_shared<std::mutex>();
	m_clientBombMutex = std::make_shared<std::mutex>();
	m_powerupMutex = std::make_shared<std::mutex>();
	m_powerupBoxMutex = std::make_shared<std::mutex>();
	m_clientMineralDropMutex = std::make_shared<std::mutex>();
	m_allMineralDropMutex = std::make_shared<std::mutex>();

	ClientToServer::Header header;
	header.clientId = m_clientId;
	header.lobbyId = m_lobbyId;
	m_tcpPacket << header;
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

		int temp;

		ServerToClient::packageType type;
		while (incomingPacket >> type)
		{
			if (type == ServerToClient::packageType::Ping && m_lobbyId != UINT8_MAX)
			{
				ClientToServer::Header header;
				header.clientId = m_clientId;
				header.lobbyId = m_lobbyId;

				sf::Packet packet;
				packet << header;
				packet << ClientToServer::packageType::Ping;
				m_tcpSocket.send(packet); //Returned immediately
			}
			else if (type == ServerToClient::packageType::TimeLimit)
			{
				incomingPacket >> m_gameTimeLimit;
			}
			else if (type == ServerToClient::packageType::Explosion)
			{
				std::vector<NetShared::Explosion> vec;
				incomingPacket >> temp;
				incomingPacket >> vec;

				for (int i = 0; i < vec.size(); i++)
				{
					m_explosions.push_back(vec.at(i));
				}
			}
			else if (type == ServerToClient::packageType::Mineral)
			{
				std::vector<NetShared::MineralDamage> vec;
				incomingPacket >> temp;
				incomingPacket >> vec;

				for (int i = 0; i < vec.size(); i++)
				{
					m_receivedMineralDamage.push_back(vec.at(i));
				}
			}
			else if (type == ServerToClient::packageType::Drop)
			{
				std::vector<NetShared::PlayerDrop> vec;
				incomingPacket >> temp;
				incomingPacket >> vec;

				for (int i = 0; i < vec.size(); i++)
				{
					m_dropEventsMutex->lock();
					m_dropEvents->push_back(vec.at(i));
					m_dropEventsMutex->unlock();
				}
			}
			else if (type == ServerToClient::packageType::PowerupEvent)
			{
				std::vector<NetworkPowerup> vec;
				incomingPacket >> temp;
				incomingPacket >> vec;

				for (int i = 0; i < vec.size(); i++)
				{
					m_powerupMutex->lock();
					m_powerupEvents->push_back(vec.at(i));
					m_powerupMutex->unlock();
				}
			}
			else if (type == ServerToClient::packageType::PowerupBoxEvent)
			{
				std::vector<NetworkPowerupBox> vec;
				incomingPacket >> temp;
				incomingPacket >> vec;

				for (int i = 0; i < vec.size(); i++)
				{
					m_powerupBoxMutex->lock();
					m_powerupBoxEvents->push_back(vec.at(i));
					m_powerupBoxMutex->unlock();
				}
			}
			else if (type == ServerToClient::packageType::ReadyData)
			{
				m_readySet.clear();
				bool allReady = true;

				std::vector<ServerToClient::ReadySet> vec;
				incomingPacket >> temp;
				incomingPacket >> vec;

				for (size_t i = 0; i < vec.size(); i++)
				{
					m_readySet.push_back(vec.at(i));

					if (allReady)
					{
						allReady = vec.at(i).readyState;
					}
				}

				if (allReady)
				{
					//Start countdown
					m_countDownStarted = true;
					m_matchStarted = false;
				}
			}
			else if (type == ServerToClient::packageType::PlayerData)
			{
				std::vector<PlayerData> vec;
				incomingPacket >> temp;
				incomingPacket >> vec;

				if (!m_useUdp)
				{
					handlePlayerData(vec);
				}
			}
			else if (type == ServerToClient::packageType::ClientId)
			{
				incomingPacket >> m_clientId;
				clearTcpPacket(); //Ceate new header with correct clientId.
			}
			else if (type == ServerToClient::packageType::LobbyList)
			{
				std::vector<ServerToClient::Lobby> vec;
				incomingPacket >> temp;
				incomingPacket >> vec;

				for (int i = 0; i < vec.size(); i++)
				{
					LobbyInfo newLobby;
					newLobby.lobbyID = vec.at(i).id;
					newLobby.nrOfPlayers = vec.at(i).nrPlayer;
					newLobby.inLobby = vec.at(i).inLobby;

					//Do we already have this lobby?
					bool foundLobby = false;
					for (size_t i = 0; i < m_lobbys.size(); i++)
					{
						if (m_lobbys.at(i).lobbyID == newLobby.lobbyID)
						{
							foundLobby = true;
							m_lobbys.at(i).nrOfPlayers = newLobby.nrOfPlayers;
							m_lobbys.at(i).inLobby = newLobby.inLobby;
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
			else if (type == ServerToClient::packageType::LobbyId)
			{
				incomingPacket >> m_lobbyId;
				clearTcpPacket(); //Ceate new header with correct lobbyId

				std::string temp = "Joined lobby " + std::to_string(m_lobbyId) + "\n";
				m_chatText.append(temp);

				m_tcpPacket << ClientToServer::packageType::SetName;
				m_tcpPacket << m_name;
			}
			else if (type == ServerToClient::packageType::LobbySettings)
			{
				incomingPacket >> m_lobbySettings;
				m_teams = m_lobbySettings.teams;
			}
			else if (type == ServerToClient::packageType::Chat)
			{
				std::string chat;
				incomingPacket >> chat;
				m_chatText.append(chat);
			}
			else if (type == ServerToClient::packageType::GameOver)
			{
				resetReadySet();
				m_gameOver = true;

				m_clientMineralDropMutex->lock();
				m_clientMineralStream.clear();
				m_clientMineralDropMutex->unlock();

				m_allMineralDropMutex->lock();
				m_allMineralStream->clear();
				m_allMineralDropMutex->unlock();

				if (m_spectator)
					m_lobbyId = UINT8_MAX;

				m_spectator = false;
			}
			else if (type == ServerToClient::packageType::ScoreBoard)
			{
				resetScoreBoard();
				std::vector<ServerToClient::ScoreBoardEntry> vec;
				incomingPacket >> temp;
				incomingPacket >> vec;
				for (size_t i = 0; i < vec.size(); i++)
				{
					m_scoreBoard[i] = vec.at(i);
				}
			}
			else if (type == ServerToClient::packageType::Loaded)
			{
				m_clientMineralDropMutex->lock();
				m_clientMineralStream.clear();
				m_clientMineralDropMutex->unlock();

				m_allMineralDropMutex->lock();
				m_allMineralStream->clear();
				m_allMineralDropMutex->unlock();

				m_matchStarted = true;
			}
			else if (type == ServerToClient::packageType::Dig)
			{
				std::vector<int> vec;
				incomingPacket >> temp;
				incomingPacket >> vec;
				for (int j = 0; j < vec.size(); j++)
				{
					if (vec.at(j) != m_clientId)
					{
						for (int i = 0; i < m_enemies.size(); i++)
						{
							if (m_enemies.at(i).id == vec.at(j))
								m_enemies.at(i).digging = true;
						}
					}
				}

			}
			else if (type == ServerToClient::packageType::SpectateLobby)
			{
				incomingPacket >> m_lobbyId;
				incomingPacket >> m_lobbySettings;

				m_spectator = true;
				m_teams = m_lobbySettings.teams;

				ClientToServer::Header header;
				header.clientId = m_clientId;
				header.lobbyId = m_lobbyId;

				sf::Packet packet;
				packet << header;
				packet << ClientToServer::packageType::GetHistory;
				m_tcpSocket.send(packet);

				m_matchStarted = true;
			}
			else if (type == ServerToClient::packageType::History)
			{
				std::cout << "History\n";
				std::vector<NetShared::Explosion> expVec;
				std::vector<NetShared::MineralDamage> minVec;
				incomingPacket >> temp;
				incomingPacket >> expVec;
				incomingPacket >> temp;
				incomingPacket >> minVec;

				for (int i = 0; i < expVec.size(); i++)
					m_explosions.push_back(expVec.at(i));

				for (int i = 0; i < minVec.size(); i++)
					m_receivedMineralDamage.push_back(minVec.at(i));
			}
			else if (type == ServerToClient::packageType::KillfeedData)
			{
				ServerToClient::Killfeed killfeedEntry;
				incomingPacket >> killfeedEntry;

				UpdateKillfeedEvent event;
				event.murder = std::wstring(killfeedEntry.killer.begin(), killfeedEntry.killer.end());
				event.victim = std::wstring(killfeedEntry.victim.begin(), killfeedEntry.victim.end());
				if (killfeedEntry.damageType == NetShared::DamageType::Dynamite)
				{
					event.weapon = L"bomb.svg";
				}
				else if (killfeedEntry.damageType == NetShared::DamageType::Pickaxe) {
					event.weapon = L"pickaxe.svg";
				}
				else 
				{
					event.weapon = L"crown.svg";
				}
				event.dispatch();
			}
			else if (type == ServerToClient::packageType::MineralDropStream)
			{
				std::vector<NetShared::MineralDropData> vec;
				incomingPacket >> temp;
				incomingPacket >> vec;

				for (int i = 0; i < vec.size(); i++)
				{
					if (vec.at(i).ownerId == m_clientId)
					{
						if (vec.at(i).claimed)
						{
							for (int j = 0; j < m_clientMineralStream.size(); j++)
							{
								if (m_clientMineralStream.at(j)->getDropId() == vec.at(i).mineralId)
								{
									m_clientMineralStream.at(j)->markForDeletion();
									m_clientMineralStream.erase(m_clientMineralStream.begin() + j);
								}
							}
						}
					}
					else
					{
						m_allMineralDropMutex->lock();
						m_allMineralStream->push_back(vec.at(i));
						m_allMineralDropMutex->unlock();
					}
				}
			}
		}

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
	m_playerStats.clear();
	for (int i = 0; i < playerData.size(); i++)
	{
		if (playerData.at(i).playerId == m_clientId)
			m_pingTime = playerData.at(i).pingTime;

		ServerToClient::ScoreBoardData sbd;
		sbd.name = playerData.at(i).playerName;
		sbd.color = playerData.at(i).color;
		sbd.ping = (float)playerData.at(i).pingTime;
		sbd.inventory = playerData.at(i).scoreInventory;
		sbd.bank = playerData.at(i).scoreBank;
		m_playerStats.push_back(sbd);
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
					m_enemies.at(j).dead = playerData.at(i).dead;
					m_enemies.at(j).scoreInventory = playerData.at(i).scoreInventory;
					m_enemies.at(j).scoreBank = playerData.at(i).scoreBank;
					m_enemies.at(j).dir = playerData.at(i).directions;
					m_enemies.at(j).rot = playerData.at(i).rotation;
					m_enemies.at(j).color = playerData.at(i).color;
					m_enemies.at(j).gd = playerData.at(i).gd;
					m_enemies.at(j).name = playerData.at(i).playerName;

					break;
				}
			}

			if (!exists)
			{
				Enemy e;
				e.id = playerData.at(i).playerId;
				e.name = playerData.at(i).playerName;
				e.pos = playerData.at(i).positions;
				e.health = playerData.at(i).health;
				e.dead = playerData.at(i).dead;
				e.scoreInventory = playerData.at(i).scoreInventory;
				e.scoreBank = playerData.at(i).scoreBank;
				e.rot = playerData.at(i).rotation;
				e.dir = playerData.at(i).directions;
				e.color = playerData.at(i).color;
				e.gd = playerData.at(i).gd;
				m_enemies.push_back(e);
			}
		}
		else
		{
			m_playerHealth = playerData.at(i).health;
			m_dead = playerData.at(i).dead;
			m_playerScoreInventory = playerData.at(i).scoreInventory;
			m_playerColor = playerData.at(i).color;
			if (!m_teams)
				m_playerScoreBank = playerData.at(i).scoreBank;
			m_placeInVector = i;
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

	std::cout << std::dec;
}

void Client::sendClientInfoToServer() //UDP
{
	ClientInformation clientInfo;
	clientInfo.lobbyIndex = m_lobbyId;
	clientInfo.clientId = m_clientId;
	clientInfo.color = m_playerColor;
	clientInfo.gd = m_grappleData;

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

//void Client::imguiProperties()
//{
//	static std::string inputStr = "";
//	if (ImGui::Begin("Server Chat Window", NULL, ImGuiWindowFlags_AlwaysAutoResize))
//	{
//		ImGui::InputTextMultiline("#420", &m_chatText, ImVec2(300, 250), ImGuiInputTextFlags_ReadOnly);
//		ImGui::SetNextItemWidth(200);
//		bool updated = ImGui::InputText("##69", &inputStr, ImGuiInputTextFlags_EnterReturnsTrue);
//		ImGui::SameLine();
//		ImGui::SetNextItemWidth(50);
//		if ((ImGui::Button("Send") || updated) && m_connected)
//		{
//			m_tcpPacket << ClientToServer::packageType::Chat;
//			m_tcpPacket << inputStr;
//
//			inputStr.clear();
//		}
//	}
//	ImGui::End();
//
//	if (ImGui::Begin("Lobby list"))
//	{
//		if (m_lobbyId < UINT8_MAX)
//		{
//			static std::string newName;
//			ImGui::InputText("Name", &newName);
//			static float3 newColor = m_playerColor;
//			ImGui::ColorEdit3("Color", &newColor.x);
//
//			if (ImGui::Button("Set Name"))
//			{
//				m_tcpPacket << ClientToServer::packageType::SetName;
//				m_tcpPacket << newName;
//			}
//
//			ImGui::SameLine();
//			if (ImGui::Button("Set Color"))
//			{
//				m_playerColor = newColor;
//				m_tcpPacket << ClientToServer::packageType::SetColor;
//				m_tcpPacket << newColor;
//			}
//
//			for (int i = 0; i < m_playerStats.size(); i++)
//			{
//				//ImGui::BulletText(m_playersInfoString.at(i).data.c_str());
//			}
//		}
//		else
//		{
//			for (size_t i = 0; i < m_lobbys.size(); i++)
//			{
//				std::string buttonName = "Join lobby ";
//				std::string lobbyId = std::to_string(m_lobbys.at(i).lobbyID);
//
//				buttonName.append(lobbyId.c_str());
//				if (ImGui::Button(buttonName.c_str()))
//				{
//					joinLobby(m_lobbys.at(i).lobbyID);
//				}
//				ImGui::Text("Current players: %i", m_lobbys.at(i).nrOfPlayers);
//			}
//		}
//	}
//	ImGui::End();
//}

void Client::simpleImgui()
{
	//float winPosX = Graphics::getInstance()->getScreenSize().x / 2.0f - 170.0f;
	//float winPosY = Graphics::getInstance()->getScreenSize().y / 2.0f + 130.0f;
	//ImGui::SetNextWindowPos(ImVec2(winPosX, winPosY));
	//ImGui::SetNextWindowSize(ImVec2(240.0f, 60.0f));

	//if (ImGui::Begin("Name Selector", NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse))
	//{
	//	static std::string newName;
	//	ImGui::InputText("", &newName);
	//	ImGui::SameLine();
	//	if (ImGui::Button("Set Name"))
	//	{
	//		m_tcpPacket << ClientToServer::packageType::SetName;
	//		m_tcpPacket << newName.substr(0, 12);
	//		m_name = newName.substr(0, 12);
	//		Settings::saveAllSettings();
	//	}

	//}
	//ImGui::End();
}

void Client::dealDamageToPlayer(int id, float dmg, int sourceID, NetShared::DamageType damageType)
{
	if (m_connected)
	{
		ClientToServer::PlayerDamage de;
		de.dmg = dmg;
		de.targetID = id;
		de.damageSourceID = sourceID;
		de.damageType = damageType;

		m_tcpPacket << ClientToServer::packageType::Damage;
		m_tcpPacket << de;
	}
}

void Client::dealDamageToMineral(int id, int dmg)
{
	if (m_connected)
	{
		NetShared::MineralDamage mde;
		mde.playerId = m_clientId;
		mde.mineralId = id;
		mde.dmg = dmg;

		m_tcpPacket << ClientToServer::packageType::Mineral;
		m_tcpPacket << mde;
	}
}

void Client::addScore(int score)
{
	m_tcpPacket << ClientToServer::packageType::Score;
	m_tcpPacket << score;
}

void Client::createDrop(float3 pos, int score)
{
	NetShared::PlayerDrop de;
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
	NetShared::PlayerDrop de;
	de.active = true;
	de.remove = true;
	de.dropId = id;
	de.recieverId = m_clientId;

	m_tcpPacket << ClientToServer::packageType::Drop;
	m_tcpPacket << de;
}

void Client::addExplosion(NetShared::Explosion exp)
{
	if (m_connected)
	{
		exp.explosionId = m_clientId;

		m_tcpPacket << ClientToServer::packageType::ExplosionEvent;
		m_tcpPacket << exp;
	}
}

void Client::respawn()
{
	if (m_connected)
	{
		m_tcpPacket << ClientToServer::packageType::Respawn;
	}
}

void Client::resetClientInfo()
{
	std::cout << "resetClientInfo(): Disconnecting..." << std::endl;
	m_runThread = false;
	m_tcpSocket.disconnect();
	m_runUdpThread = false;
	m_spectator = false;
	m_connected = false;
	m_gameOver = false;
	m_networkActive = false;
	m_clientId = NULL;
	m_lobbyId = UINT8_MAX;
	m_lobbys.clear();

	m_clientMineralDropMutex->lock();
	m_clientMineralStream.clear();
	m_clientMineralDropMutex->unlock();

	m_allMineralDropMutex->lock();
	m_allMineralStream->clear();
	m_allMineralDropMutex->unlock();

	m_enemies.clear();

	clearTcpPacket();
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
		m_disconnected = true;
		break;
	case sf::Socket::Error:
		m_chatText.append("Error connecting to server\n");
		m_tcpSocket.disconnect();
		break;
	default:
		break;
	}
}

void Client::update()
{
	if (m_networkActive)
	{
		ThreadPool::getInstance()->queue([this] {
			this->run();
			});

#if DEV_MODE
		//imguiProperties();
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
				m_tcpPacket << ClientToServer::packageType::GetLobbyList;
			}

			if (m_inMatch)
			{
				for (int i = 0; i < m_clientDynamites.size(); i++)
				{
					NetShared::PlayerBomb bomb;
					bomb.bombId = m_clientDynamites.at(i)->getDynamiteId();
					bomb.ownerId = m_clientDynamites.at(i)->getOwner();
					bomb.position = m_clientDynamites.at(i)->getPosition();
					bomb.rotation = m_clientDynamites.at(i)->getRotation();
					bomb.exploded = m_clientDynamites.at(i)->haveExploded();
					bomb.scale = m_clientDynamites.at(i)->getScale().x;
					bomb.fuseTime = m_clientDynamites.at(i)->getDetonationTime();
					bomb.cluster = m_clientDynamites.at(i)->isClusterBomb();

					if (m_clientDynamites.at(i)->haveExploded())
					{
						m_clientBombMutex->lock();
						m_clientDynamites.erase(m_clientDynamites.begin() + i);
						m_clientBombMutex->unlock();
					}

					m_tcpPacket << ClientToServer::packageType::Bomb;
					m_tcpPacket << bomb;
				}

				if (m_clientMineralStream.size() > 0)
				{
					for (int i = 0; i < m_clientMineralStream.size(); i++)
					{
						NetShared::MineralDropData shard;
						shard.mineralId = m_clientMineralStream.at(i)->getDropId();
						shard.ownerId = m_clientMineralStream.at(i)->getOwnerId();;
						shard.modelName = m_clientMineralStream.at(i)->getModelName();
						shard.color = m_clientMineralStream.at(i)->getColor();
						shard.position = m_clientMineralStream.at(i)->getPosition();
						shard.rotation = m_clientMineralStream.at(i)->getRotation();

						if (m_clientMineralStream.at(i)->isMarkedForDeletion())
						{
							m_clientMineralDropMutex->lock();
							m_clientMineralStream.erase(m_clientMineralStream.begin() + i);
							m_clientMineralDropMutex->unlock();
						}

						m_tcpPacket << ClientToServer::packageType::MineralDrop;
						m_tcpPacket << shard;
					}
				}
			}

			//--UDP--
			//if (!m_spectator)
				sendClientInfoToServer();

			//--TCP--
			sf::Socket::Status status;

			sf::Packet temp = m_tcpPacket;

			clearTcpPacket();

			status = m_tcpSocket.send(temp);

			handleStatus(status);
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

void Client::addHealth(float health)
{
	dealDamageToPlayer(m_clientId, -health, m_clientId, NetShared::DamageType::Max);
}

void Client::depositMinerals(int nrOfMinerals)
{
	m_tcpPacket << ClientToServer::packageType::Deposit;
	m_tcpPacket << nrOfMinerals;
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

void Client::changecolor(float3 color)
{
	m_tcpPacket << ClientToServer::packageType::SetColor;
	m_tcpPacket << color;
}

void Client::setLobbySettings(int gameTime, int pointsGoal, int mineralDensity, float mapsize, uint32_t seed, bool teams)
{
	m_lobbySettings.gameTime = gameTime;
	m_lobbySettings.pointsGoal = pointsGoal;
	m_lobbySettings.mineralDensity = mineralDensity;
	m_lobbySettings.mapsize = mapsize;
	m_lobbySettings.seed = seed;
	m_lobbySettings.teams = teams;
}

void Client::startDigAnimation()
{
	m_tcpPacket << ClientToServer::packageType::Dig;
	m_tcpPacket << m_clientId;
}

void Client::startGrapple(bool state, float3 pos, float3 dir)
{
	m_grappleData.startGrapple = true;
	m_grappleData.stopGrapple = false;
	m_grappleData.grapplePos = pos;
	m_grappleData.grappleDir = dir;
}

void Client::stopGrapple(bool state)
{
	m_grappleData.startGrapple = false;
	m_grappleData.stopGrapple = true;
	m_grappleData.grapplePos = float3(0, 0, 0);
	m_grappleData.grappleDir = float3(0, 0, 0);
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

void Client::addToClientMineralDropStream(std::shared_ptr<MineralShard> m)
{
	if (m_connected)
	{
		m_clientMineralDropMutex->lock();
		m_clientMineralStream.push_back(m);
		m_clientMineralDropMutex->unlock();
	}
}

void Client::claimMineralDrop(int id, int score)
{
	ClientToServer::Header header;
	header.clientId = m_clientId;
	header.lobbyId = m_lobbyId;
	sf::Packet packet;
	packet << header;
	packet << ClientToServer::packageType::ClaimMineralDrop;
	packet << id;
	packet << score;
	m_tcpSocket.send(packet);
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
	m_gameOver = false;
	m_tcpPacket << ClientToServer::packageType::JoinLobby;
	m_tcpPacket << id;
}

void Client::spectateLobby(int id)
{
	m_gameOver = false;
	m_tcpPacket << ClientToServer::packageType::JoinAsSpectator;
	m_tcpPacket << id;
}

void Client::leaveLobby()
{
	m_tcpPacket << ClientToServer::packageType::LeaveLobby;
	m_lobbyId = UINT8_MAX;
	m_readySet.clear();
	m_inMatch = false;
	m_gameOver = false;
	m_matchStarted = false;
	m_countDownStarted = false;
	m_gameTimeLimit = -1.0f;
}

void Client::clearTcpPacket()
{
	m_tcpPacket.clear();
	ClientToServer::Header header;
	header.clientId = m_clientId;
	header.lobbyId = m_lobbyId;
	m_tcpPacket << header;
}
