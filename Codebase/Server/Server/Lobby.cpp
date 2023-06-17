#include "pch.h"
#include "Lobby.h"
#include "Server.h"
#include "Profiler.h"

Lobby::Lobby(std::string name, int id, std::shared_ptr<sf::UdpSocket> udpSocket)
{
	//Players and game
	m_playerMutex = std::make_shared<std::mutex>();
	m_spectatorMutex = std::make_shared<std::mutex>();
	m_lobbyPlayers = std::make_shared<std::vector<std::shared_ptr<Player>>>();
	m_spectators = std::make_shared<std::vector<std::shared_ptr<Spectator>>>();
	m_game = std::make_shared<Game>(m_lobbyPlayers, m_playerMutex);

	//Call these functions somewhere else in the future
	m_game->setWinCondition(500);
	m_game->setTimeLimit(600);
	m_game->startGame();

	m_lobbySettings.gameTime = 10;
	m_lobbySettings.pointsGoal = 100;
	m_lobbySettings.mineralDensity = 16;
	m_lobbySettings.hotSpotFrequency = 60;
	m_lobbySettings.powerUpFrequency = 8;
	m_lobbySettings.mapsize = 20.f;
	m_lobbySettings.seed = rand();
	m_lobbySettings.teams = false;

	//Lobby info
	m_lobbyName = name;
	m_id = id;

	m_udpSocket = udpSocket;

	//Timer
	m_ticktime = 1.0 / SERVER_TICK_RATE;
}

Lobby::~Lobby()
{

}

NetShared::LobbySettings Lobby::getLobbySettings() const
{
	return m_lobbySettings;
}

void Lobby::handlePackages()
{
	while (m_packets.size() > 0)
	{
		ClientToServer::CSM csm;
		csm = m_packets.front();

		//Who the packet comes from
		std::shared_ptr<Player> player = getPlayer(csm.header.clientId);

		ClientToServer::packageType type;

		while (csm.packet >> type)
		{
			if (type == ClientToServer::packageType::Chat)
			{
				std::string chatMsg;
				csm.packet >> chatMsg;

				if (chatMsg != "")
				{
					m_chatMessages.push_back(chatMsg);
				}
			}
			else if (type == ClientToServer::packageType::Bomb)
			{
				std::vector<NetShared::PlayerBomb> bombs;
				csm.packet >> bombs;

				player->handleBombs(bombs);
			}
			else if (type == ClientToServer::packageType::Damage)
			{
				ClientToServer::PlayerDamage damage;
				csm.packet >> damage;
				std::shared_ptr<Player> targetPlayer = getPlayer(damage.targetID);
				if (targetPlayer->getHealth() > 0)
				{
					if (targetPlayer->takeDamage(damage.dmg))
					{
						//Target died, add a event for the kill feed
						m_killfeedQueue.push(ServerToClient::Killfeed(getPlayer(damage.damageSourceID)->getName(), getPlayer(damage.targetID)->getName(), damage.damageType, getPlayer(damage.targetID)->getScoreInInventory()));
					}
					// notify about damage (to all players)
					for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
					{
						sf::Packet packet;
						packet << ServerToClient::packageType::NotifyPlayerDamage;
						packet << damage;
						m_lobbyPlayers->at(i)->sendPacket(packet);
					}
				}
			}
			else if (type == ClientToServer::packageType::Deposit)
			{
				int amount;
				csm.packet >> amount;
				player->addScoreToBank(amount);
			}
			else if (type == ClientToServer::packageType::Dig)
			{
				int id;
				csm.packet >> id;
				m_playerDigAnimations.push_back(id);
			}
			else if (type == ClientToServer::packageType::Respawn)
			{
				player->respawn();
			}
			else if (type == ClientToServer::packageType::Drop)
			{
				NetShared::PlayerDrop drop;
				csm.packet >> drop;

				if (drop.active)
				{
					if (!drop.remove)
					{
						m_game->createDrop(drop);
					}
					else
					{
						m_game->removeDrop(drop);
					}

					m_dropQueue.push_back(drop);
				}
			}
			else if (type == ClientToServer::packageType::ClaimMineralDrop)
			{
				int mineralId;
				int amount;
				csm.packet >> mineralId;
				csm.packet >> amount;

				for (int i = 0; i < m_lobbyPlayers->size(); i++)
				{
					if (m_lobbyPlayers->at(i)->claimMineralShard(mineralId))
					{
						getPlayer(csm.header.clientId)->addScoreToInventory(amount);

						// Notify the streamer to stop streaming shard.
						sf::Packet packet;
						packet << ServerToClient::packageType::ShardClaimed;
						packet << mineralId;
						m_lobbyPlayers->at(i)->sendPacket(packet);
					}
				}
			}
			else if (type == ClientToServer::packageType::MineralDrop)
			{
				std::vector<NetShared::MineralDropData> vec;
				csm.packet >> vec;

				getPlayer(csm.header.clientId)->handleMineralShards(vec);
			}
			else if (type == ClientToServer::packageType::ExplosionEvent)
			{
				NetShared::Explosion exp;
				csm.packet >> exp;
				m_explosionQueue.push_back(exp);
				m_explosionHistory.push_back(exp);
			}
			else if (type == ClientToServer::packageType::Mineral)
			{
				NetShared::MineralDamage mineral;
				csm.packet >> mineral;
				m_mineralEventQueue.push_back(mineral);
				m_mineralEventHistory.push_back(mineral);
			}
			else if (type == ClientToServer::packageType::Animation)
			{
				NetShared::AnimationEvent event;
				csm.packet >> event;

				getPlayer(csm.header.clientId)->m_currentAnimation = event;
			}
			else if (type == ClientToServer::packageType::Ping)
			{
				receivePing(csm.header.clientId);
			}
			else if (type == ClientToServer::packageType::Loaded)
			{
				std::cout << "Player " << player->getName() << " (" << csm.header.clientId << ") has loaded" << std::endl;
				player->setLoaded(true);
			}
			else if (type == ClientToServer::packageType::Score)
			{
				int score;
				csm.packet >> score;
				player->addScoreToInventory(score);
			}
			else if (type == ClientToServer::packageType::SetColor)
			{
				float3 color;
				csm.packet >> color;

				std::cout << "Request to change color from client: " << csm.header.clientId << ". New color: (" << color.x << ", " << color.y << ", " << color.z << ")." << std::endl;

				bool inUse = false;
				for (int i = 0; i < m_lobbyPlayers->size(); i++)
				{
					if (m_lobbyPlayers->at(i)->getColor() == color)
						inUse = true;
				}

				if (!inUse || m_game->getTeams())
					player->setColor(color);
				else
					std::cout << "Unable to change color! Already in use.\n" << std::endl;
			}
			else if (type == ClientToServer::packageType::SetName)
			{
				std::string name;
				csm.packet >> name;
				std::cout << "Request to change name from client: " << csm.header.clientId << ". New name: " << name << std::endl;
				player->setName(name);
			}
			else if (type == ClientToServer::packageType::SetReady)
			{
				bool status;
				csm.packet >> status;
				player->setReadyStatus(status);
			}
			else if (type == ClientToServer::packageType::LeaveLobby)
			{
				std::cout << "Request to leave from " << csm.header.clientId << std::endl;
				if (!removePlayer(csm.header.clientId) && !removeSpectator(csm.header.clientId))
				{
					std::cout << "Error removing " << csm.header.clientId << " from lobby " << m_id << std::endl;
				}
			}
			else if (type == ClientToServer::packageType::SetGameTime)
			{
				int newGameTime;
				csm.packet >> newGameTime;
				if (newGameTime != -1)
				{
					m_lobbySettings.gameTime = newGameTime;
				}
			}
			else if (type == ClientToServer::packageType::SetPointsToWin)
			{
				int newPointsToWin;
				csm.packet >> newPointsToWin;
				if (newPointsToWin != -1)
				{
					m_lobbySettings.pointsGoal = newPointsToWin;
				}
			}
			else if (type == ClientToServer::packageType::SetWormCount)
			{
				int newWormCount;
				csm.packet >> newWormCount;
				if (newWormCount != -1)
					m_lobbySettings.wormCount = newWormCount;
			}
			else if (type == ClientToServer::packageType::SetMineralDensity)
			{
				int newMineralDensity;
				csm.packet >> newMineralDensity;
				if (newMineralDensity != -1)
				{
					m_lobbySettings.mineralDensity = newMineralDensity;
				}
			}
			else if (type == ClientToServer::packageType::SetMapSize)
			{
				float newMapSize;
				csm.packet >> newMapSize;

				if (newMapSize != -1.f)
				{
					m_lobbySettings.mapsize = newMapSize;
				}
			}
			else if (type == ClientToServer::packageType::SetHotSpotFrequency)
			{
				int newHotSpotFrequency;
				csm.packet >> newHotSpotFrequency;

				if (newHotSpotFrequency != -1)
				{
					m_lobbySettings.hotSpotFrequency = newHotSpotFrequency;
				}
			}
			else if (type == ClientToServer::packageType::SetPowerUpFrequency)
			{
				int newPowerUpFrequency;
				csm.packet >> newPowerUpFrequency;

				if (newPowerUpFrequency != -1)
				{
					m_lobbySettings.powerUpFrequency = newPowerUpFrequency;
				}
			}
			else if (type == ClientToServer::packageType::SetSeed)
			{
				//Currently not in use
				int newSeed;
				csm.packet >> newSeed;
				if (newSeed != -1)
				{
					m_lobbySettings.seed = newSeed;
				}
			}
			else if (type == ClientToServer::packageType::SetTeams)
			{
				bool b;
				csm.packet >> b;
				m_lobbySettings.teams = b;
				m_game->setTeams(b);
			}
			else if (type == ClientToServer::packageType::GetHistory)
			{
				sf::Packet packet;
				packet << ServerToClient::packageType::History;
				packet << m_explosionHistory;
				packet << m_mineralEventHistory;
				getSpectator(csm.header.clientId)->sendPacket(packet);
			}
			else if (type == ClientToServer::packageType::ClaimPowerUp)
			{
				NetworkPowerup p;
				csm.packet >> p;

				if (m_game->removePowerup(p))
					m_powerUpEventQueue.push_back(p);
			}
			else if (type == ClientToServer::packageType::DamagePowerupBox)
			{
				NetworkPowerupBox p;
				csm.packet >> p;
				m_powerUpBoxEventQueue.push_back(p);

				if (m_game->damagePowerupBox(p)) // True if it was destroyed
				{
					NetworkPowerup pow;
					pow.claimId = -1;
					pow.networkId = m_powerupCounter++;
					pow.position = p.position;
					pow.type = p.type;

					m_game->addPowerUp(pow);
					m_powerUpEventQueue.push_back(pow);
				}
			}
			else if (type == ClientToServer::packageType::DamageDecor)
			{
				NetworkDecor d;

				csm.packet >> d;
				m_decorDestructionEventQueue.push_back(d);
			}
			else if (type == ClientToServer::packageType::LostUDP)
			{
				//UGLY!
				getPlayer(csm.header.clientId)->m_udpActive = false;
				getSpectator(csm.header.clientId)->m_udpActive = false;
			}
			else if (type == ClientToServer::packageType::RegainUDP)
			{
				//UGLY!
				getPlayer(csm.header.clientId)->m_udpActive = true;
				getSpectator(csm.header.clientId)->m_udpActive = true;
			}
			else if (type == ClientToServer::packageType::GeneralBroadcast)
			{
				sf::Packet packetToSend;
				packetToSend << ServerToClient::packageType::GeneralBroadcast;
				const char* dataPtr = (const char*)csm.packet.getData();
				int headerByteSize = sizeof(int) + 5; // ClientToServer::Header size is 5 but sizeof() method returns incorrect size
				dataPtr += headerByteSize; // offset to point at container data
				packetToSend.append(dataPtr, csm.packet.getDataSize() - headerByteSize);
				// Broadcast
				for (int i = 0; i < m_lobbyPlayers->size(); i++)
				{
					if (m_lobbyPlayers->at(i)->getId() != csm.header.clientId) // send to everyone except sender
						m_lobbyPlayers->at(i)->sendPacket(packetToSend);
				}
				break; // break out of while loop
			}
			else
			{
				std::cout << "Unknown enum! :" << static_cast<int>(type) << std::endl;
				break;
			}
		}

		if (m_packets.size() > 0)
		{
			m_receiverMutex.lock();
			m_packets.pop_front();
			m_receiverMutex.unlock();
		}
	}
}

void Lobby::updateGameLogic()
{
	if (!m_inLobby)
	{
		if (!m_inGame)
		{
			bool allLoaded = true;

			m_playerMutex->lock();
			for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
			{
				if (!m_lobbyPlayers->at(i)->getLoaded())
				{
					allLoaded = false;
					break;
				}
			}
			m_playerMutex->unlock();

			if (allLoaded)
			{
				//m_mineralShards.clear();
				m_game->setWinCondition(m_lobbySettings.pointsGoal);
				m_game->setTimeLimit(float(m_lobbySettings.gameTime * 60));
				m_game->startGame();
				m_inGame = true;

#if DEV_MODE
				std::cout << "Seed " << m_lobbySettings.seed << std::endl;
				std::cout << "Game time " << m_lobbySettings.gameTime << std::endl;
				std::cout << "Points goal " << m_lobbySettings.pointsGoal << std::endl;
				std::cout << "Worm Count " << m_lobbySettings.wormCount << std::endl;
				std::cout << "Mineral density " << m_lobbySettings.mineralDensity << std::endl;
				std::cout << "Map size " << m_lobbySettings.mapsize << std::endl;
				std::cout << "Hot spots " << m_lobbySettings.hotSpotFrequency << std::endl;
				std::cout << "Power ups " << m_lobbySettings.powerUpFrequency << std::endl;
#endif
				sf::Packet packet;
				packet << ServerToClient::packageType::Loaded;
				for (int i = 0; i < m_lobbyPlayers->size(); i++)
					m_lobbyPlayers->at(i)->sendPacket(packet);
				for (int i = 0; i < m_spectators->size(); i++)
					m_spectators->at(i)->sendPacket(packet);
			}
		}

		if (m_inGame) //Dont else this as both if statements can happen
		{
			for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
			{
				m_lobbyPlayers->at(i)->clampHealth();
			}

			if (m_lobbyPlayers->empty())
				m_game->setTimeRemaining(0.0); //Fake game over

			m_game->update();
		}
	}
}

void Lobby::sendTcpPackage()
{
	m_powerupTimer.update();
	m_timer.update();
	if (m_timer.getTimePassed() > m_ticktime)
	{
		m_timer.reset();

		std::string chatString;
		size_t nrOfMessages = m_chatMessages.size();
		for (size_t i = 0; i < nrOfMessages; i++)
		{
			chatString.append(m_chatMessages.front());
			chatString.append("\n");
			m_chatMessages.pop_front();
		}

		/* Create the TCP packet and pack data. */
		sf::Packet packet;

		packet << ServerToClient::packageType::Chat;
		packet << chatString;

		packet << ServerToClient::packageType::TimeLimit;
		packet << m_game->getTimeRemaining();

		if (m_explosionQueue.size() > 0)
		{
			packet << ServerToClient::packageType::Explosion;
			packet << m_explosionQueue;
			m_explosionQueue.clear();
		}

		if (m_powerUpEventQueue.size() > 0)
		{
			packet << ServerToClient::packageType::PowerupEvent;
			packet << m_powerUpEventQueue;
			m_powerUpEventQueue.clear();
		}

		if (m_powerupTimer.getTimePassed() > m_lobbySettings.powerUpFrequency && m_inGame && m_lobbySettings.powerUpFrequency != 0)
		{
			m_powerupTimer.reset();

			NetworkPowerupBox box;
			box.networkId = m_powerupCounter++;
			box.dmg = 0;
			box.health = 60;
			if ((int)m_lobbySettings.mapsize > 0)
			{
				box.position = float3((float)(rand() % int(m_lobbySettings.mapsize)), (float)(rand() % int(m_lobbySettings.mapsize)), (float)(rand() % int(m_lobbySettings.mapsize)));
			}
			else
			{
				box.position = float3(0, 0, 0);
				std::cout << "Warning: Lobby Settings Map Size <= 0\n";
			}


			box.type = rand() % 3;
			m_game->addPowerUpBox(box);
			m_powerUpBoxEventQueue.push_back(box);
		}

		if (m_powerUpBoxEventQueue.size() > 0)
		{
			packet << ServerToClient::packageType::PowerupBoxEvent;
			packet << m_powerUpBoxEventQueue;
			m_powerUpBoxEventQueue.clear();
		}

		if (m_decorDestructionEventQueue.size() > 0)
		{
			packet << ServerToClient::packageType::DamageDecorEvent;
			packet << m_decorDestructionEventQueue;
			m_decorDestructionEventQueue.clear();
		}

		if (m_playerDigAnimations.size() > 0)
		{
			packet << ServerToClient::packageType::Dig;
			packet << m_playerDigAnimations;
			m_playerDigAnimations.clear();
		}

		if (m_mineralEventQueue.size() > 0)
		{
			packet << ServerToClient::packageType::Mineral;
			packet << m_mineralEventQueue;
			m_mineralEventQueue.clear();
		}

		/*if (m_animationQueue.size() > 0)
		{
			packet << ServerToClient::packageType::Animation;
			packet << m_animationQueue;
			m_animationQueue.clear();
		}*/

		if (m_dropQueue.size() > 0)
		{
			packet << ServerToClient::packageType::Drop;
			packet << m_dropQueue;
			m_dropQueue.clear();
		}

		/*std::vector<NetShared::MineralDropData> vec;
		for (int i = 0; i < m_lobbyPlayers->size(); i++)
		{
			vec.insert(vec.end(), m_lobbyPlayers->at(i)->m_mineralShards.begin(), m_lobbyPlayers->at(i)->m_mineralShards.end());
		}
		packet << ServerToClient::packageType::MineralDropStream;
		packet << vec;*/

		if (m_pingCounter++ > SERVER_TICK_RATE)
		{
			m_pingCounter = 0;
			packet << ServerToClient::packageType::Ping;

			m_playerMutex->lock();
			for (unsigned int i = 0; i < m_lobbyPlayers->size(); i++)
			{
				m_lobbyPlayers->at(i)->setPingSendTime(std::chrono::steady_clock::now());
			}
			m_playerMutex->unlock();
		}

		while (!m_killfeedQueue.empty())
		{
			packet << ServerToClient::packageType::KillfeedData;
			packet << m_killfeedQueue.front();
			m_killfeedQueue.pop();
		}

		if (m_game->gameOver())
		{
			//m_mineralShards.clear();
			m_explosionHistory.clear();
			m_mineralEventHistory.clear();

			std::vector<ServerToClient::ScoreBoardEntry> tempScoreBoard;

			m_playerMutex->lock();
			for (int i = 0; i < m_lobbyPlayers->size(); i++)
			{
				m_lobbyPlayers->at(i)->setReadyStatus(false);
				m_lobbyPlayers->at(i)->setLoaded(false);

				ServerToClient::ScoreBoardEntry tempEntry;
				tempEntry.playerName = m_lobbyPlayers->at(i)->getName();
				tempEntry.bankedScore = m_lobbyPlayers->at(i)->getScoreInBank();
				tempEntry.inventoryScore = m_lobbyPlayers->at(i)->getScoreInInventory();
				tempEntry.id = m_lobbyPlayers->at(i)->getId();
				tempEntry.color = m_lobbyPlayers->at(i)->getColor();
				tempScoreBoard.push_back(tempEntry);
			}
			m_playerMutex->unlock();

			m_inLobby = true;
			m_inGame = false;
			m_game->resetGame();
			m_lobbySettings.seed = rand();

			packet << ServerToClient::packageType::GameOver;
			packet << ServerToClient::packageType::ScoreBoard;
			packet << tempScoreBoard;
		}

		if (m_inLobby && m_lobbyPlayers->size() > 0)
		{
			std::vector<ServerToClient::ReadySet> vec;

			m_playerMutex->lock();
			for (int i = 0; i < m_lobbyPlayers->size(); i++)
			{
				vec.push_back(ServerToClient::ReadySet(uint8_t(m_lobbyPlayers->at(i)->getId()), m_lobbyPlayers->at(i)->getReadyStatus(), m_lobbyPlayers->at(i)->getWideName(), m_lobbyPlayers->at(i)->getColor()));
			}
			m_playerMutex->unlock();

			packet << ServerToClient::packageType::ReadyData;
			packet << vec;
			if (m_oldLobbySettings != m_lobbySettings || m_oldNumberOfPlayers != m_lobbyPlayers->size())
			{
				m_lobbySettings.nrOfPlayers = (int)m_lobbyPlayers->size();
				packet << ServerToClient::packageType::LobbySettings;
				packet << m_lobbySettings;
				m_oldLobbySettings = m_lobbySettings;
				m_oldNumberOfPlayers = (uint8_t)m_lobbyPlayers->size();
			}
			attemptStartGame();
		}
		else
		{
			m_oldNumberOfPlayers = 0;
		}

		/* Playerdata streaming*/
		std::vector<PlayerData> pdVec;
		m_playerMutex->lock();
		for (int i = 0; i < m_lobbyPlayers->size(); i++)
		{
			PlayerData pd;
			pd.playerId = m_lobbyPlayers->at(i)->getId();
			pd.positions = m_lobbyPlayers->at(i)->getPos();
			pd.health = m_lobbyPlayers->at(i)->getHealth();
			pd.scoreInventory = m_lobbyPlayers->at(i)->getScoreInInventory();
			pd.scoreBank = m_lobbyPlayers->at(i)->getScoreInBank();
			pd.directions = m_lobbyPlayers->at(i)->getDir();
			pd.rotation = m_lobbyPlayers->at(i)->getRot();
			pd.playerName = m_lobbyPlayers->at(i)->getName();
			pd.pingTime = m_lobbyPlayers->at(i)->getPing();
			pd.color = m_lobbyPlayers->at(i)->getColor();
			pd.gd = m_lobbyPlayers->at(i)->getGrappleData();
			pd.bd = *m_lobbyPlayers->at(i)->getBombs();
			pd.shards = m_lobbyPlayers->at(i)->m_mineralShards;
			pd.anim = m_lobbyPlayers->at(i)->m_currentAnimation;
			pdVec.push_back(pd);
			m_lobbyPlayers->at(i)->cleanBombs();
		}
		m_playerMutex->unlock();

		sf::Packet udpPacket;
		udpPacket << pdVec;

		m_playerMutex->lock();
		for (int i = 0; i < m_lobbyPlayers->size(); i++)
		{
			sf::Packet tcpPacket = packet;

			if (!m_lobbyPlayers->at(i)->m_udpActive)
			{
				tcpPacket << ServerToClient::packageType::PlayerData;
				tcpPacket << pdVec;
			}

			m_lobbyPlayers->at(i)->sendPacket(tcpPacket);
			m_udpSocket->send(udpPacket, m_lobbyPlayers->at(i)->getIp(), m_lobbyPlayers->at(i)->getPort());
		}
		m_playerMutex->unlock();

		m_spectatorMutex->lock();
		for (int i = 0; i < m_spectators->size(); i++)
		{
			sf::Packet tcpPacket = packet;

			if (!m_spectators->at(i)->m_udpActive)
			{
				tcpPacket << ServerToClient::packageType::PlayerData;
				tcpPacket << pdVec;
			}


			m_spectators->at(i)->sendPacket(tcpPacket);

			m_udpSocket->send(udpPacket, m_spectators->at(i)->m_ip, m_spectators->at(i)->m_port);
		}
		m_spectatorMutex->unlock();

		if (m_inLobby)
			m_spectators->clear();
	}
}

void Lobby::attemptStartGame()
{
	bool allReady = true;

	m_playerMutex->lock();
	for (int i = 0; i < m_lobbyPlayers->size() && allReady; i++)
		if (!m_lobbyPlayers->at(i)->getReadyStatus())
			allReady = false;
	m_playerMutex->unlock();

	if (allReady && m_lobbyPlayers->size() > 0)
	{
		//Start the match
		m_inLobby = false;
		m_game->startGame();

		m_playerMutex->lock();
		for (int i = 0; i < m_lobbyPlayers->size(); i++)
			m_lobbyPlayers->at(i)->setReadyStatus(false);
		m_playerMutex->unlock();
	}
}

void Lobby::addPlayer(std::shared_ptr<ServerClient> client)
{
	std::shared_ptr<Player> player(new Player(client));
	player->setPingSendTime(std::chrono::steady_clock::now());
	if (m_game->getTeams())
	{
		if (player->getId() % 2 == 0)
			player->setColor(m_teamColors.red);
		else
			player->setColor(m_teamColors.blue);
	}
	else
	{
		for (int i = 0; i < 8; i++)
		{
			bool exists = false;

			for (int j = 0; j < m_lobbyPlayers->size(); j++)
			{
				if (m_lobbyPlayers->at(j)->getColor() == m_teamColors.m_colorList[i])
					exists = true;
			}

			if (!exists)
			{
				player->setColor(m_teamColors.m_colorList[i]);
				break;
			}
		}
	}
	player->m_outGoingQueue = client->cOutGoingQueue;
	player->m_threadAlive = client->cThreadAlive;
	player->m_outGoingMutex = client->cOutGoingMutex;
	player->m_senderThreadFence = client->cFence;

	m_playerMutex->lock();
	m_lobbyPlayers->push_back(player);
	m_playerMutex->unlock();
}

void Lobby::addSpectator(std::shared_ptr<ServerClient> client)
{
	std::shared_ptr<Spectator> spec = std::make_shared<Spectator>();
	spec->m_clientId = client->clientId;
	spec->cReceiverSocket = client->cReceiverSocket;
	spec->cSenderSocket = client->cSenderSocket;

	spec->cOutGoingQueue = client->cOutGoingQueue;
	spec->cOutGoingMutex = client->cOutGoingMutex;

	spec->cFence = client->cFence;

	m_spectatorMutex->lock();
	m_spectators->push_back(spec);
	m_spectatorMutex->unlock();
}

bool Lobby::removePlayer(int idToRemove)
{
	bool result = false;
	m_playerMutex->lock();
	for (int i = 0; i < m_lobbyPlayers->size(); i++)
	{
		if (m_lobbyPlayers->at(i)->getId() == idToRemove)
		{
			m_lobbyPlayers->erase(m_lobbyPlayers->begin() + i);
			result = true;
			break;
		}
	}
	m_playerMutex->unlock();

	return result;
}

bool Lobby::removeSpectator(int idToRemove)
{
	bool result = false;
	m_spectatorMutex->lock();
	for (int i = 0; i < m_spectators->size(); i++)
	{
		if (m_spectators->at(i)->m_clientId == idToRemove)
		{
			m_spectators->erase(m_spectators->begin() + i);
			result = true;
			break;
		}
	}
	m_spectatorMutex->unlock();

	return result;
}

void Lobby::disconnectPlayer(int id)
{
	m_lobbyPlayers->at(id)->getReceiverSocket()->disconnect();
	m_lobbyPlayers->at(id)->getSenderSocket()->disconnect();
	m_lobbyPlayers->erase(m_lobbyPlayers->begin() + id);
	std::cout << "Player " << id << " disconnected.\n";
}

void Lobby::disconnectSpectator(int id)
{
	m_spectators->at(id)->cReceiverSocket->disconnect();
	m_spectators->at(id)->cSenderSocket->disconnect();
	m_spectators->erase(m_spectators->begin() + id);
	std::cout << "Spectator " << id << " disconnected.\n";
}

void Lobby::endGame()
{
	m_game->setTimeRemaining(0.0);
}

void Lobby::pushBackPacket(ClientToServer::CSM csm)
{
	m_receiverMutex.lock();
	m_packets.push_back(csm);
	m_receiverMutex.unlock();
}

void Lobby::run()
{
	Profiler::start("handlePackages");
	handlePackages();
	Profiler::stop();

	Profiler::start("updateGameLogic");
	updateGameLogic();
	Profiler::stop();

	Profiler::start("sendTcpPackage");
	sendTcpPackage();
	Profiler::stop();
}

std::shared_ptr<Player> Lobby::getPlayer(int id) const
{
	std::shared_ptr<Player> player(new Player());

	m_playerMutex->lock();
	for (int i = 0; i < m_lobbyPlayers->size(); i++)
	{
		if (m_lobbyPlayers->at(i)->getId() == id)
		{
			player = m_lobbyPlayers->at(i);
			break;
		}
	}
	m_playerMutex->unlock();

	return player;
}

std::shared_ptr<Player> Lobby::getPlayerByIndex(size_t index) const
{
	if (index >= 0 && index < m_lobbyPlayers->size())
	{
		return m_lobbyPlayers->at(index);
	}
	else
	{
		return nullptr;
	}
}

std::shared_ptr<Spectator> Lobby::getSpectator(int id) const
{
	std::shared_ptr<Spectator> spectator(new Spectator());

	m_spectatorMutex->lock();
	for (int i = 0; i < m_spectators->size(); i++)
	{
		if (m_spectators->at(i)->m_clientId == id)
		{
			spectator = m_spectators->at(i);
			break;
		}
	}
	m_spectatorMutex->unlock();

	return spectator;
}

int Lobby::getID() const
{
	return m_id;
}

uint32_t Lobby::getSeed() const
{
	return m_lobbySettings.seed;
}

int Lobby::getNrOfPlayers() const
{
	return (int)m_lobbyPlayers->size();
}

bool Lobby::inLobby() const
{
	return m_inLobby;
}

bool Lobby::clearPlayerList()
{
	bool result = false;

	if (!m_game->isActive())
	{
		m_lobbyPlayers->clear();
		result = true;
	}

	return result;
}

void Lobby::receivePing(int clientId)
{
	//Set time of ping return
	std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

	//Get player who returend ping and set ping time
	std::shared_ptr<Player> player = getPlayer(clientId);
	std::chrono::duration<double, std::milli> pingTime = now - player->getPingSendTime();
	player->setPing(pingTime.count());
}

bool Lobby::joinable()
{
	bool joinable = false;
	if (m_inLobby && !m_inGame && m_lobbyPlayers->size() < MAX_PLAYERS_LOBBY)
	{
		joinable = true;
	}
	return joinable;
}
