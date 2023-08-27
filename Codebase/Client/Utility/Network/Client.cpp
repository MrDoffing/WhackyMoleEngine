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
	m_runThread = false;
	m_chatText.clear();
	m_chatText.append("Client initialised\n");
	m_nextTick = m_timer.getTimePassed();

	m_ticktime = 1.0 / CLIENT_TICK_RATE;

	m_playerColor = float3(0.8f, 0.8f, 0.8f);

	m_bombDataStream = std::make_shared<std::deque<std::vector<NetShared::PlayerBomb>>>();
	m_allMineralStream = std::make_shared<std::deque<std::vector<NetShared::MineralDropData>>>();
	m_dropEvents = std::make_shared<std::deque<NetShared::PlayerDrop>>();
	m_dropEventsMutex = std::make_shared<std::mutex>();
	m_powerupEvents = std::make_shared<std::deque<NetworkPowerup>>();
	m_powerupBoxEvents = std::make_shared<std::deque<NetworkPowerupBox>>();
	m_decorDestructionEvents = std::make_shared<std::deque<NetworkDecor>>();
	m_enemyBombMutex = std::make_shared<std::mutex>();
	m_clientBombMutex = std::make_shared<std::mutex>();
	m_powerupMutex = std::make_shared<std::mutex>();
	m_powerupBoxMutex = std::make_shared<std::mutex>();
	m_decorDestructionMutex = std::make_shared<std::mutex>();
	m_clientMineralDropMutex = std::make_shared<std::mutex>();
	m_allMineralDropMutex = std::make_shared<std::mutex>();

	//m_animationEvents = std::make_shared<std::deque<NetShared::AnimationEvent>>();
	//m_animationMutex = std::make_shared<std::mutex>();

	ClientToServer::Header header;
	header.clientId = m_clientId;
	header.lobbyId = m_lobbyId;
	m_tcpPacket << header;
}

Client::~Client()
{
	m_runThread = false;
	m_runUdpThread = false;

	m_senderThreadFence.notify_all();

	m_receiverTcpSocket.disconnect();
	m_senderTcpSocket.disconnect();
	m_gameState = ClientGameState::offline;
	if (m_receivePacketThread != nullptr)
	{
		m_receivePacketThread->join();
		delete m_receivePacketThread;
	}
	if (m_senderPacketThread != nullptr)
	{
		m_senderPacketThread->join();
		delete m_senderPacketThread;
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

void Client::imguiProperties()
{
	ImGui::BulletText("Player: %i", m_clientId);
	ImGui::BulletText("Name: %s", m_name);
	ImGui::BulletText("Queue: %i", m_outGoingPackets.size());

	ImGui::BulletText("TCP received/second: %i", m_tcpReceivedPerSecond);
	ImGui::BulletText("TCP sent/second: %i", m_tcpSentPerSecond);
	ImGui::BulletText("UDP received/second: %i", m_udpReceivedPerSecond);
	ImGui::BulletText("UDP sent/second: %i", m_udpSentPerSecond);
}

void Client::handlePackages()
{
	while (m_receivedPackets.size() > 0)
	{
		m_receivedPacketsMutex.lock();
		sf::Packet incomingPacket = m_receivedPackets.front();
		m_receivedPacketsMutex.unlock();

		ServerToClient::packageType type;
		while (incomingPacket >> type)
		{
			if (type == ServerToClient::packageType::Ping && m_lobbyId != UINT8_MAX)
			{
				m_tcpPacket << ClientToServer::packageType::Ping;
			}
			else if (type == ServerToClient::packageType::TimeLimit)
			{
				incomingPacket >> m_gameTimeLimit;
			}
			else if (type == ServerToClient::packageType::Explosion)
			{
				std::vector<NetShared::Explosion> vec;
				incomingPacket >> vec;

				for (int i = 0; i < vec.size(); i++)
				{
					m_explosions.push_back(vec.at(i));
				}
			}
			else if (type == ServerToClient::packageType::Mineral)
			{
				std::vector<NetShared::MineralDamage> vec;
				incomingPacket >> vec;

				for (int i = 0; i < vec.size(); i++)
				{
					m_receivedMineralDamage.push_back(vec.at(i));
				}
			}
			else if (type == ServerToClient::packageType::Drop)
			{
				std::vector<NetShared::PlayerDrop> vec;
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
				incomingPacket >> vec;

				for (int i = 0; i < vec.size(); i++)
				{
					m_powerupMutex->lock();
					m_powerupEvents->push_back(vec.at(i));
					m_powerupMutex->unlock();
				}
			}
			else if(type == ServerToClient::packageType::ActivatePowerup) 
			{
				NetworkPowerup p;
				incomingPacket >> p;

				m_powerupMutex->lock();
				m_powerupEvents->push_back(p);
				m_powerupMutex->unlock();
			}
			else if (type == ServerToClient::packageType::PowerupBoxEvent)
			{
				std::vector<NetworkPowerupBox> vec;
				incomingPacket >> vec;

				for (int i = 0; i < vec.size(); i++)
				{
					m_powerupBoxMutex->lock();
					m_powerupBoxEvents->push_back(vec.at(i));
					m_powerupBoxMutex->unlock();
				}
			}
			else if (type == ServerToClient::packageType::DamageDecorEvent)
			{
				std::vector<NetworkDecor> vec;
				incomingPacket >> vec;

				for (int i = 0; i < vec.size(); i++)
				{
					m_decorDestructionMutex->lock();
					m_decorDestructionEvents->push_back(vec.at(i));
					m_decorDestructionMutex->unlock();
				}
			}
			else if (type == ServerToClient::packageType::ReadyData)
			{
				std::vector<ServerToClient::ReadySet> vec;
				incomingPacket >> vec;
				m_readySet.clear();
				m_readySet = vec;

				//Check ready state
				bool allReady = true;
				for (size_t i = 0; i < vec.size(); i++)
					allReady &= vec.at(i).readyState;

				if (allReady && vec.size() > 0)
					m_gameState = ClientGameState::countdown;
			}
			else if (type == ServerToClient::packageType::LobbySpectators) {
				std::vector<ServerToClient::LobbySpectator> vec;
				incomingPacket >> vec;
				m_lobbySpectators = vec;
			}
			else if (type == ServerToClient::packageType::PlayerData)
			{
				std::vector<PlayerData> vec;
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

				// Set name
				m_tcpPacket << ClientToServer::packageType::SetName;
				m_tcpPacket << m_name;
			}
			else if (type == ServerToClient::packageType::LobbyList)
			{
				std::vector<NetShared::LobbyInfo> vec;
				incomingPacket >> vec;
				m_lobbys = vec;
			}
			else if (type == ServerToClient::packageType::LobbyId)
			{
				m_gameState = ClientGameState::lobby;

				incomingPacket >> m_lobbyId;
				int clientType;
				incomingPacket >> clientType;
				m_clientType = (ClientPlayerType)clientType;
				clearTcpPacket(); //Ceate new header with correct lobbyId

				std::string temp = "Joined lobby " + std::to_string(m_lobbyId) + "\n";
				m_chatText.append(temp);

				m_tcpPacket << ClientToServer::packageType::SetName;
				m_tcpPacket << m_name;
			}
			else if (type == ServerToClient::packageType::MatchmakingInfo)
			{
				incomingPacket >> m_matchmakingInfo;
			}
			else if (type == ServerToClient::packageType::JoinedMatchmaking)
			{
				m_inMatchmaking = true;
			}
			else if (type == ServerToClient::packageType::LeftMatchmaking)
			{
				m_inMatchmaking = false;
			}
			else if (type == ServerToClient::packageType::UpdateGroup)
			{
				incomingPacket >> m_isGroupHost;
				incomingPacket >> m_groupInfo;
				m_inGroup = true;
			}
			else if (type == ServerToClient::packageType::LeaveGroup)
			{
				uint8_t leaveCause;
				incomingPacket >> leaveCause;
				m_groupInfo = NetShared::GroupInfo();
				m_isGroupHost = false;
				m_inGroup = false;
			}
			else if (type == ServerToClient::packageType::ClientTypeTransfer)
			{
				int targetClientId;
				uint8_t clientType; // enum ClientPlayerType
				incomingPacket >> targetClientId;
				incomingPacket >> clientType;

				if (m_clientId == targetClientId)
					m_clientType = (ClientPlayerType)clientType;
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
				m_gameState = ClientGameState::scoreboard;

				m_clientMineralDropMutex->lock();
				m_clientMineralStream.clear();
				m_clientMineralDropMutex->unlock();

				m_allMineralDropMutex->lock();
				m_allMineralStream->clear();
				m_allMineralDropMutex->unlock();

				m_claimedMineralShards.clear();
			}
			else if (type == ServerToClient::packageType::ScoreBoard)
			{
				resetScoreBoard();
				std::vector<ServerToClient::ScoreBoardEntry> vec;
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

				if (m_gameState != ClientGameState::spectateGame)
					m_gameState = ClientGameState::inGame;
			}
			/*else if (type == ServerToClient::packageType::Dig)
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

			}*/
			else if (type == ServerToClient::packageType::SpectateLobby)
			{
				incomingPacket >> m_lobbyId;
				incomingPacket >> m_lobbySettings;

				clearTcpPacket(); //Ceate new header with correct lobbyId

				m_teams = m_lobbySettings.teams;

				m_clientType = ClientPlayerType::Spectator;

				m_tcpPacket << ClientToServer::packageType::GetHistory;

				m_tcpPacket << ClientToServer::packageType::SetName;
				m_tcpPacket << m_name;

				m_gameState = ClientGameState::spectateGame;
			}
			else if (type == ServerToClient::packageType::History)
			{
				std::cout << "History\n";
				std::vector<NetShared::Explosion> expVec;
				std::vector<NetShared::MineralDamage> minVec;
				incomingPacket >> expVec;
				incomingPacket >> minVec;

				for (int i = 0; i < expVec.size(); i++)
					m_explosions.push_back(expVec.at(i));

				for (int i = 0; i < minVec.size(); i++)
					m_receivedMineralDamage.push_back(minVec.at(i));
			}
			else if (type == ServerToClient::packageType::LeaveLobby)
			{
				m_lobbyId = UINT8_MAX;
				m_readySet.clear();
				m_gameState = ClientGameState::lobbyList;
				m_gameTimeLimit = -1.0f;
			}
			else if (type == ServerToClient::packageType::KillfeedData)
			{
				ServerToClient::Killfeed killfeedEntry;
				incomingPacket >> killfeedEntry;

				UpdateKillfeedEvent event;
				event.murder = std::wstring(killfeedEntry.killer.begin(), killfeedEntry.killer.end());
				event.victim = std::wstring(killfeedEntry.victim.begin(), killfeedEntry.victim.end());
				if (killfeedEntry.damageType == NetShared::DamageType::Dynamite)
					event.weapon = L"bomb.svg";
				else if (killfeedEntry.damageType == NetShared::DamageType::Pickaxe)
					event.weapon = L"pickaxe.svg";
				else if (killfeedEntry.damageType == NetShared::DamageType::Bug)
				{
					event.murder = L"Larry"; // overwrite murderer
					event.weapon = L"bugKill.svg";
				}
				else
					event.weapon = L"crown.svg";
				event.dispatch();
			}
			else if (type == ServerToClient::packageType::MineralDropStream)
			{
				/*
				std::vector<NetShared::MineralDropData> vec;
					incomingPacket >> temp;
					incomingPacket >> vec;

					m_allMineralDropMutex->lock();
					m_allMineralStream->push_back(vec);
					m_allMineralDropMutex->unlock();
				*/
			}
			else if (type == ServerToClient::packageType::ShardClaimed)
			{
				int id;
				incomingPacket >> id;

				for (int i = 0; i < m_clientMineralStream.size(); i++)
				{
					if (m_clientMineralStream.at(i)->getDropId() == id)
					{
						m_clientMineralStream.at(i)->markForDeletion();
						m_clientMineralStream.erase(m_clientMineralStream.begin() + i);
						break;
					}
				}
			}
			/*else if (type == ServerToClient::packageType::Animation)
			{
				std::vector<NetShared::AnimationEvent> animations;
				incomingPacket >> temp;
				incomingPacket >> animations;

				m_animationMutex->lock();
				for (int i = 0; i < animations.size(); i++)
					m_animationEvents->push_back(animations.at(i));
				m_animationMutex->unlock();
			}*/
			else if (type == ServerToClient::packageType::NotifyPlayerDamage)
			{
				ClientToServer::PlayerDamage damageInfo;
				incomingPacket >> damageInfo;

				PlayerDamagedEvent playerDamagedEvent;
				playerDamagedEvent.damage = damageInfo.dmg;
				playerDamagedEvent.sourceId = damageInfo.damageSourceID;
				playerDamagedEvent.targetId = damageInfo.targetID;
				playerDamagedEvent.damageType = damageInfo.damageType;
				playerDamagedEvent.dispatch();
			}
			else if (type == ServerToClient::GeneralBroadcast)
			{
				// read packet
				int networkID;
				incomingPacket >> networkID;

				// add message to storage
				ObjectMessages* objMessages = nullptr;
				for (size_t i = 0; i < m_objectMessages.size(); i++)
				{
					if (m_objectMessages[i].m_networkID == networkID)
					{
						objMessages = &m_objectMessages[i];
						break;
					}
				}
				if (objMessages == nullptr)
				{
					m_objectMessages.push_back(ObjectMessages(networkID));
					objMessages = &m_objectMessages.back();
				}
				objMessages->m_messageQueue.push(incomingPacket);
				break; // have to break loop
			}
		}

		m_receivedPacketsMutex.lock();
		m_receivedPackets.pop_front();
		m_receivedPacketsMutex.unlock();
	}
}

void Client::receivePackageForMultithreaded()
{
	sf::Packet packet;
	while (m_runThread)
	{
		if (m_gameState != ClientGameState::offline)
		{
			sf::Socket::Status status = m_receiverTcpSocket.receive(packet);

			switch (status)
			{
			case sf::Socket::Done:
				m_receivedPacketsMutex.lock();
				m_receivedPackets.push_back(packet);
				m_receivedPacketsMutex.unlock();

				m_tcpReceiveCounter++;
				break;
			case sf::Socket::NotReady:
				break;
			case sf::Socket::Partial:
				while (status == sf::Socket::Partial)
				{
					status = m_receiverTcpSocket.receive(packet);
				}
				break;
			case sf::Socket::Disconnected:
				ErrorLogger::logWarning("Disconnected while receiving packages");
				resetClientInfo();
				break;
			case sf::Socket::Error:
				ErrorLogger::logError("Error receiving packages");
				resetClientInfo();
				break;
			default:
				ErrorLogger::logError("Unhandled Error receiving packages");
				break;
			}
		}
		else
		{
			Yield();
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
				incomingPacket >> playerData;

				if (playerData.size() > 0)
				{
					if (!m_useUdp)
					{
						m_tcpPacket << ClientToServer::packageType::RegainUDP;
					}

					m_useUdp = true;
					m_udpTimer.reset();

					m_workMutex.lock();
					handlePlayerData(playerData);
					m_workMutex.unlock();
				}

				m_udpReceiveCounter++;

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

void Client::senderThreadWork()
{
	Timer loopTimer;
	while (m_runThread)
	{
		while (m_outGoingPackets.size() > 0)
		{
			//Send the packet at the front of the queue
			sf::Socket::Status status = m_senderTcpSocket.send(m_outGoingPackets.front());

			if (status == sf::Socket::Status::Disconnected)
			{
				ErrorLogger::logWarning("Disconnected while sending packets");
				resetClientInfo();
				m_outGoingMutex.lock();
				while (m_outGoingPackets.size() > 0)
				{
					m_outGoingPackets.pop();
				}
				m_outGoingMutex.unlock();
			}
			else
			{
				//Safely pop the queue
				m_outGoingMutex.lock();
				m_outGoingPackets.pop();
				m_outGoingMutex.unlock();
				m_tcpSendCounter++;
			}
		}

		{
			//Lock that unlocks when falling out of scope (Might be super heavy to run)
			std::unique_lock<std::mutex> lock(m_senderThreadMutex);
			m_senderThreadFence.wait(lock, [this] {return m_outGoingPackets.size() > 0 || !m_runThread; });
		}

	}
}

void Client::handlePlayerData(std::vector<PlayerData> playerData)
{
	//Create info string for lobby list
	m_playerStats.clear(); //Todo: Rewrite this to make smarter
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
		sbd.id = playerData.at(i).playerId;
		m_playerStats.push_back(sbd);
	}

	std::vector<NetShared::PlayerBomb> activeBombs;
	std::vector<NetShared::MineralDropData> activeMineralShards;
	//Update or create enemy players
	for (int i = 0; i < playerData.size(); i++)
	{
		activeBombs.insert(activeBombs.end(), playerData.at(i).bd.begin(), playerData.at(i).bd.end());
		activeMineralShards.insert(activeMineralShards.end(), playerData.at(i).shards.begin(), playerData.at(i).shards.end());

		if (playerData.at(i).playerId != m_clientId)
		{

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
					m_enemies.at(j).animation = playerData.at(i).anim;
					m_enemies.at(j).ping = playerData.at(i).pingTime;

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

			if (playerData.at(i).pingTime < 750)
				m_highPingTimer.reset();

			if (m_highPingTimer.getTimePassed() > 10)
			{
				resetClientInfo();
				m_gameState = ClientGameState::disconnected;
			}

		}
	}

	m_allMineralDropMutex->lock();
	m_allMineralStream->push_back(activeMineralShards);
	m_allMineralDropMutex->unlock();

	m_enemyBombMutex->lock();
	m_bombDataStream->push_back(activeBombs);
	m_enemyBombMutex->unlock();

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

bool Client::getPlayerStatsFromID(int serverID, ServerToClient::ScoreBoardData& stats)
{
	m_workMutex.lock();
	bool found = false;
	for (size_t ists = 0; ists < m_playerStats.size(); ists++)
	{
		if (m_playerStats[ists].id == serverID)
		{
			stats = m_playerStats[ists];
			found = true;
			break;
		}
	}
	m_workMutex.unlock();
	return found;
}

ServerToClient::ScoreBoardData Client::getPlayerStats(size_t idx)
{
	m_workMutex.lock();
	ServerToClient::ScoreBoardData ret = m_playerStats[idx];
	m_workMutex.unlock();
	return ret;
}

size_t Client::getPlayerStatCount()
{
	m_workMutex.lock();
	size_t count = m_playerStats.size();
	m_workMutex.unlock();
	return count;
}

void Client::startReceivingThread()
{
	//Start regular receiver thread
	m_runThread = true;
	m_receivePacketThread = new std::thread(&Client::receivePackageForMultithreaded, this);
	m_senderPacketThread = new std::thread(&Client::senderThreadWork, this);

	std::cout << "TCP receiver thread ID :" << std::hex << m_receivePacketThread->get_id() << std::endl;
	std::cout << "TCP sender thread ID :" << std::hex << m_senderPacketThread->get_id() << std::endl;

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
		clientInfo.rotation = DirectX::SimpleMath::Quaternion();
	}

	sf::Packet packet;
	packet << clientInfo;
	m_udpSocketMutex.lock();
	m_udpSocket.send(packet, m_serverIP, SERVER_PORT);
	m_udpSocketMutex.unlock();

	m_udpSendCounter++;
}

bool Client::attemptConnection()
{
	bool connected = false;
	const int attempts = 5;
	for (size_t i = 0; i < 5 && !connected; i++)
	{

		sf::Socket::Status status = m_senderTcpSocket.connect(m_serverIP, SERVER_PORT, sf::seconds(3));

		//This doesnt look so good, but its basically either both connect, or we disconnect
		switch (status)
		{
		case sf::Socket::Done:
			//One socket is connected, attempt second
			status = m_receiverTcpSocket.connect(m_serverIP, SERVER_PORT + 1);
			switch (status)
			{
			case sf::Socket::Done:
				//Both sockets are connected, we are online
				connected = true;
				m_lobbyId = UINT8_MAX;
				m_chatText.append("Connected to server\n");
				m_gameState = ClientGameState::lobbyList;
				break;
			case sf::Socket::Partial:
				while (status == sf::Socket::Status::Partial)
					status = m_receiverTcpSocket.connect(m_serverIP, SERVER_PORT + 1);
				switch (status)
				{
				case sf::Socket::Done:
					//Both sockets are connected, we are online
					connected = true;
					m_lobbyId = UINT8_MAX;
					m_chatText.append("Connected to server\n");
					m_gameState = ClientGameState::lobbyList;
					break;
				default:
					std::cout << "Error connecting to Server. Step 3. Code " << status << std::endl;
					resetClientInfo();
					break;
				}
				break;
			default:
				std::cout << "Error connecting to Server. Step 2. Code " << status << std::endl;
				resetClientInfo();
				break;
			}
			break;
		default:
			std::cout << "Error connecting to Server. Step 1. Code " << status << std::endl;
			resetClientInfo();
			break;
		}
		if (!connected)
		{
			Sleep(5000 / attempts);
		}
	}

	return connected;
}

void Client::dealDamageToPlayer(int id, float dmg, int sourceID, NetShared::DamageType damageType)
{
	if (m_gameState != ClientGameState::offline)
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
	if (m_gameState != ClientGameState::offline)
	{
		NetShared::MineralDamage mde;
		mde.playerId = m_clientId;
		mde.mineralId = id;
		mde.dmg = dmg;

		m_tcpPacket << ClientToServer::packageType::Mineral;
		m_tcpPacket << mde;
	}
}

std::queue<sf::Packet>* Client::getObjectMessageQueue(int networkID)
{
	for (size_t i = 0; i < m_objectMessages.size(); i++)
		if (m_objectMessages[i].m_networkID == networkID)
			return &m_objectMessages[i].m_messageQueue;
	return nullptr;
}

sf::Packet Client::createClientPacket() const
{
	sf::Packet packet;
	ClientToServer::Header header;
	header.clientId = m_clientId;
	header.lobbyId = m_lobbyId;
	packet << header;
	return packet;
}

void Client::addScore(int score)
{
	if (m_gameState != ClientGameState::offline)
	{
		m_tcpPacket << ClientToServer::packageType::Score;
		m_tcpPacket << score;
	}

}

void Client::createDrop(float3 pos, int score)
{
	if (m_gameState != ClientGameState::offline)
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
}

void Client::removeDrop(int id)
{
	if (m_gameState != ClientGameState::offline)
	{
		NetShared::PlayerDrop de;
		de.active = true;
		de.remove = true;
		de.dropId = id;
		de.recieverId = m_clientId;

		m_tcpPacket << ClientToServer::packageType::Drop;
		m_tcpPacket << de;
	}
}

void Client::addExplosion(NetShared::Explosion exp)
{
	if (m_gameState != ClientGameState::offline)
	{
		exp.explosionId = m_clientId;

		m_tcpPacket << ClientToServer::packageType::ExplosionEvent;
		m_tcpPacket << exp;
	}
}

void Client::respawn()
{
	if (m_gameState != ClientGameState::offline)
	{
		m_tcpPacket << ClientToServer::packageType::Respawn;
	}
}

void Client::resetClientInfo()
{
	std::cout << "resetClientInfo(): Disconnecting..." << std::endl;
	m_runThread = false;
	m_senderThreadFence.notify_all();
	m_senderTcpSocket.disconnect();
	m_receiverTcpSocket.disconnect();
	m_runUdpThread = false;
	m_networkActive = false;
	m_clientId = NULL;
	m_lobbyId = UINT8_MAX;
	m_lobbys.clear();
	m_gameState = ClientGameState::offline;
	m_inGroup = false;
	m_groupInfo = NetShared::GroupInfo();
	m_isGroupHost = false;
	m_clientMineralDropMutex->lock();
	m_clientMineralStream.clear();
	m_clientMineralDropMutex->unlock();

	m_allMineralDropMutex->lock();
	m_allMineralStream->clear();
	m_allMineralDropMutex->unlock();

	m_playerStats.clear();
	m_enemies.clear();

	m_outGoingMutex.lock();
	while (m_outGoingPackets.size() > 0)
		m_outGoingPackets.pop();
	m_outGoingMutex.unlock();

	clearTcpPacket();
}

void Client::resetScoreBoard()
{
	for (size_t i = 0; i < m_scoreBoard.size(); i++)
		m_scoreBoard[i] = ServerToClient::ScoreBoardEntry();
}
void Client::update(double dt)
{
	m_performanceTimer += dt;
	if (m_performanceTimer > 1.0)
	{
		m_udpReceivedPerSecond = m_udpReceiveCounter - m_udpReceiveCounterPrevious;
		m_udpSentPerSecond = m_udpSendCounter - m_udpSendCounterPrevious;
		m_tcpReceivedPerSecond = m_tcpReceiveCounter - m_tcpReceiveCounterPrevious;
		m_tcpSentPerSecond = m_tcpSendCounter - m_tcpSendCounterPrevious;

		m_performanceTimer = 0.0;
		m_udpReceiveCounterPrevious = m_udpReceiveCounter;
		m_udpSendCounterPrevious = m_udpSendCounter;
		m_tcpReceiveCounterPrevious = m_tcpReceiveCounter;
		m_tcpSendCounterPrevious = m_tcpSendCounter;
	}


	if (m_networkActive)
	{
		ThreadPool::getInstance()->queue([this] {
			this->run();
			});
	}
}

void Client::run()
{
	if (m_workMutex.try_lock())
	{
		//Only one thread to work with networking at any given time

		if (m_gameState == ClientGameState::offline)
		{

			if (m_receivePacketThread != nullptr)
			{
				//If we have a thread dedicated to receiving packets, not needed while not connected
				std::cout << "Destroying the TCP receiver thread because we arent connected" << std::endl;
				m_receivePacketThread->join();
				delete m_receivePacketThread;
				m_receivePacketThread = nullptr;
			}
			if (m_senderPacketThread != nullptr)
			{
				//If we have a thread dedicated to receiving packets, not needed while not connected
				std::cout << "Destroying the TCP sender thread because we arent connected" << std::endl;
				m_senderPacketThread->join();
				delete m_senderPacketThread;
				m_senderPacketThread = nullptr;
			}

			if (m_udpReceiverThread != nullptr)
			{
				m_udpReceiverThread->join();
				std::cout << "Destroying the UDP thread because we arent connected" << std::endl;
				delete m_udpReceiverThread;
				m_udpReceiverThread = nullptr;
			}

			//Connect to the server
			if (attemptConnection())
			{
				m_gameState = ClientGameState::lobbyList;
				startReceivingThread();
			}
		}

		if (m_gameState != ClientGameState::offline) //Dont else this as the two if statements can happen simultaneously
		{
			m_udpTimer.update();
			if (m_udpTimer.getTimePassed() > 1)
			{
				if ((m_gameState == ClientGameState::inGame || m_gameState == ClientGameState::spectateGame) && m_useUdp)
				{
					m_useUdp = false;
					m_tcpPacket << ClientToServer::packageType::LostUDP;
				}
			}

			tick();
			m_timer.update();

			handlePackages();
		}
		m_workMutex.unlock();
	}
}

void Client::tick()
{
	if (m_timer.getTimePassed() > m_nextTick)
	{
		//TODO: Look into potential problems with += m_ticktime instead of using the actual time passed.
		m_nextTick += m_ticktime;

		if (m_lobbyId == UINT8_MAX)
		{
			m_tcpPacket << ClientToServer::packageType::GetLobbyList;
		}

		if (m_gameState == ClientGameState::inGame)
		{
			std::vector<NetShared::PlayerBomb> myBombs;
			for (int i = 0; i < m_clientDynamites.size(); i++)
			{
				if (m_clientDynamites.at(i)->haveExploded())
				{
					m_clientBombMutex->lock();
					m_clientDynamites.erase(m_clientDynamites.begin() + i);
					m_clientBombMutex->unlock();
				}
				else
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
					myBombs.push_back(bomb);
				}
			}

			m_tcpPacket << ClientToServer::packageType::Bomb;
			m_tcpPacket << myBombs;

			m_tcpPacket << ClientToServer::packageType::Animation;
			m_tcpPacket << m_currentAnimation;


			if (m_clientMineralStream.size() > 0) //Clean the vector
			{
				for (int i = 0; i < m_clientMineralStream.size(); i++)
				{
					if (m_clientMineralStream.at(i)->isMarkedForDeletion())
					{
						m_clientMineralDropMutex->lock();
						m_clientMineralStream.erase(m_clientMineralStream.begin() + i);
						m_clientMineralDropMutex->unlock();
					}
				}
			}

			std::vector<NetShared::MineralDropData> vec;
			for (int i = 0; i < m_clientMineralStream.size(); i++)
			{
				NetShared::MineralDropData shard;
				shard.mineralId = m_clientMineralStream.at(i)->getDropId();
				shard.ownerId = m_clientMineralStream.at(i)->getOwnerId();;
				shard.modelName = m_clientMineralStream.at(i)->getModelName();
				shard.color = m_clientMineralStream.at(i)->getColor();
				shard.position = m_clientMineralStream.at(i)->getPosition();
				shard.rotation = m_clientMineralStream.at(i)->getRotation();

				vec.push_back(shard);
			}

			m_tcpPacket << ClientToServer::packageType::MineralDrop;
			m_tcpPacket << vec;
		}

		//--UDP--
		sendClientInfoToServer();

		//--TCP--
		sf::Socket::Status status = sf::Socket::Status::NotReady;

		sf::Packet temp = m_tcpPacket;

		clearTcpPacket();

		pushToOutGoingPackets(temp);
	}
}

void Client::setServerIP(std::string ip)
{
	m_senderTcpSocket.disconnect();
	m_receiverTcpSocket.disconnect();
	resetClientInfo();
	m_gameState = ClientGameState::offline;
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

	if (m_gameState == ClientGameState::offline)
		m_playerScoreBank++; // increment bank score if offline
}

bool Client::isScoreBoardEmpty() const
{
	bool isEmpty = true;
	for (size_t i = 0; i < m_scoreBoard.size(); i++)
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

bool Client::isConnected() const
{
	return m_gameState != ClientGameState::disconnected && m_gameState != ClientGameState::offline;
}

void Client::setLobbySettings(int gameTime, int pointsGoal, int wormCount, int mineralDensity, float mapsize, uint32_t seed, bool teams)
{
	m_lobbySettings.gameTime = gameTime;
	m_lobbySettings.pointsGoal = pointsGoal;
	m_lobbySettings.wormCount = wormCount;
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
	if (m_gameState != ClientGameState::offline)
	{
		m_clientBombMutex->lock();
		m_clientDynamites.push_back(d);
		m_clientBombMutex->unlock();
	}
}

void Client::addToClientMineralDropStream(std::shared_ptr<MineralShard> m)
{
	if (m_gameState != ClientGameState::offline)
	{
		m_clientMineralDropMutex->lock();
		m_clientMineralStream.push_back(m);
		m_clientMineralDropMutex->unlock();
	}
}

bool Client::claimMineralDrop(int id, int score)
{
	bool canBeClaimed = true;
	for (int i = 0; i < m_claimedMineralShards.size(); i++)
		if (m_claimedMineralShards.at(i) == id)
			canBeClaimed = false;

	if (canBeClaimed)
	{
		m_tcpPacket << ClientToServer::packageType::ClaimMineralDrop;
		m_tcpPacket << id;
		m_tcpPacket << score;

		m_claimedMineralShards.push_back(id);
	}

	return canBeClaimed;

}

void Client::pushToOutGoingPackets(const sf::Packet& packet)
{
	m_outGoingMutex.lock();
	m_outGoingPackets.push(packet);
	m_outGoingMutex.unlock();
	m_senderThreadFence.notify_all();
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
	m_matchStartTimer = c_matchStartTimerStartValue;
}

bool Client::updateCountDown(double dt)
{
	if (m_gameState == ClientGameState::countdown)
	{
		m_matchStartTimer -= dt;
		if (m_matchStartTimer <= 0.0)
		{
			if (m_clientType == ClientPlayerType::Player)
				m_gameState = ClientGameState::loadingGame;
			else if (m_clientType == ClientPlayerType::Spectator)
				m_gameState = ClientGameState::spectateGame;

			m_useUdp = true;
			m_udpTimer.reset();
			return true;
		}
		return false;
	}
	else
	{
		//Reset timer
		m_matchStartTimer = c_matchStartTimerStartValue;
		return true;
	}
}

void Client::joinLobby(int id)
{
	m_tcpPacket << ClientToServer::packageType::JoinLobby;
	m_tcpPacket << id;
}

void Client::spectateLobby(int id)
{
	m_tcpPacket << ClientToServer::packageType::JoinAsSpectator;
	m_tcpPacket << id;
}

void Client::leaveLobby()
{
	m_tcpPacket << ClientToServer::packageType::LeaveLobby;
}

void Client::createLobby(NetShared::LobbyCreationInfo lobbyCreationInfo, bool autoJoin)
{
	m_tcpPacket << ClientToServer::packageType::CreateLobby;
	m_tcpPacket << autoJoin;
	m_tcpPacket << lobbyCreationInfo;
}

void Client::createGroup()
{
	m_tcpPacket << ClientToServer::packageType::CreateGroup;
}

void Client::joinGroup(int groupId)
{
	m_tcpPacket << ClientToServer::packageType::JoinGroup;
	m_tcpPacket << groupId;
}

void Client::leaveGroup()
{
	m_tcpPacket << ClientToServer::packageType::LeaveGroup;
}

void Client::followGroup()
{
	m_tcpPacket << ClientToServer::packageType::FollowGroup;
}

void Client::joinMatchmaking(MatchmakingSearchInfo info)
{
	m_tcpPacket << ClientToServer::packageType::JoinMatchmaking;
	m_tcpPacket << info;
}

void Client::leaveMatchmaking()
{
	m_tcpPacket << ClientToServer::packageType::LeaveMatchmaking;
}

void Client::clearTcpPacket()
{
	m_tcpPacket.clear();
	ClientToServer::Header header;
	header.clientId = m_clientId;
	header.lobbyId = m_lobbyId;
	m_tcpPacket << header;
}
