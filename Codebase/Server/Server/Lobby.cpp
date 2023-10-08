#include "pch.h"
#include "Lobby.h"
#include "Server.h"
#include "Profiler.h"

Lobby::Lobby(std::wstring name, int playerCapacity, bool lockedSettings, bool teams, bool isPrivate, int id)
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
	m_game->setTeams(teams);
	m_game->startGame();

	m_lobbySettings.lockedSettings = lockedSettings;
	m_lobbySettings.gameTime = 10;
	m_lobbySettings.pointsGoal = 100;
	m_lobbySettings.mineralDensity = 16;
	m_lobbySettings.hotSpotFrequency = 60;
	m_lobbySettings.powerUpFrequency = 8;
	m_lobbySettings.mapsize = 20.f;
	m_lobbySettings.seed = rand();
	m_lobbySettings.teams = teams;
	m_lobbySettings.playerCapacity = playerCapacity;

	//Lobby info
	m_isPrivate = isPrivate;
	m_lobbyName = name;
	m_id = id;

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

//void Lobby::handlePackages()
//{
//	while (m_packets.size() > 0)
//	{
//		ClientToServer::CSM csm;
//		csm = m_packets.front();
//
//		//Who the packet comes from
//		std::shared_ptr<GameClientConnection> client = getClient(csm.header.clientId);
//		std::shared_ptr<Player> player = getPlayer(csm.header.clientId); // might be nullptr
//		std::shared_ptr<ClientGroup> group;
//		if (client != nullptr)
//			group = getGroup(client->getConnectedGroupId());
//		bool isInGroup = (group != nullptr);
//		bool hasGroupAuthority = (isInGroup && group->getHost() == client);
//
//		ClientToServer::packageType type;
//
//		while (csm.packet >> type)
//		{
//			//printf("Received Enum: %i\n", type); // DEBUG
//			if (type == ClientToServer::packageType::Chat)
//			{
//				std::string chatMsg;
//				csm.packet >> chatMsg;
//
//				if (chatMsg != "")
//				{
//					m_chatMessages.push_back(chatMsg);
//				}
//			}
//			else if (type == ClientToServer::packageType::Bomb)
//			{
//				std::vector<NetShared::PlayerBomb> bombs;
//				csm.packet >> bombs;
//
//				player->handleBombs(bombs);
//			}
//			else if (type == ClientToServer::packageType::Damage)
//			{
//				ClientToServer::PlayerDamage damageInfo;
//				csm.packet >> damageInfo;
//				std::shared_ptr<Player> targetPlayer = getPlayer(damageInfo.targetID);
//				if (targetPlayer->getHealth() > 0)
//				{
//					if (targetPlayer->takeDamage(damageInfo.dmg))
//					{
//						std::shared_ptr<Player> sourcePlayer = getPlayer(damageInfo.damageSourceID);
//						if (sourcePlayer.get()) {
//							//Target died, add a event for the kill feed
//							m_killfeedQueue.push(ServerToClient::Killfeed(sourcePlayer->getClient()->getName(), targetPlayer->getClient()->getName(), damageInfo.damageType, targetPlayer->getScoreInInventory()));
//							// update scoreboard death
//							targetPlayer->addScoreToDeath(1);
//							// update scoreboard kill
//							if (targetPlayer->getClient()->getId() != sourcePlayer->getClient()->getId()) // if killed by another player (suicide doesnt count)
//								sourcePlayer->addScoreToKill(1);
//						}
//					}
//					// notify about damage (to all players)
//					for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
//					{
//						sf::Packet packet;
//						packet << ServerToClient::packageType::NotifyPlayerDamage;
//						packet << damageInfo;
//						m_lobbyPlayers->at(i)->getClient()->sendPacket(packet);
//					}
//				}
//			}
//			else if (type == ClientToServer::packageType::Deposit)
//			{
//				int amount;
//				csm.packet >> amount;
//				player->addScoreToBank(amount);
//			}
//			else if (type == ClientToServer::packageType::Dig)
//			{
//				int id;
//				csm.packet >> id;
//				m_playerDigAnimations.push_back(id);
//			}
//			else if (type == ClientToServer::packageType::Respawn)
//			{
//				player->respawn();
//			}
//			else if (type == ClientToServer::packageType::Drop)
//			{
//				NetShared::PlayerDrop drop;
//				csm.packet >> drop;
//
//				if (drop.active)
//				{
//					if (!drop.remove)
//					{
//						m_game->createDrop(drop);
//					}
//					else
//					{
//						m_game->removeDrop(drop);
//					}
//
//					m_dropQueue.push_back(drop);
//				}
//			}
//			else if (type == ClientToServer::packageType::ClaimMineralDrop)
//			{
//				int mineralId;
//				int amount;
//				csm.packet >> mineralId;
//				csm.packet >> amount;
//
//				if (player.get() == nullptr)
//					continue;
//				for (int i = 0; i < m_lobbyPlayers->size(); i++)
//				{
//					if (m_lobbyPlayers->at(i)->claimMineralShard(mineralId))
//					{
//						player->addScoreToInventory(amount);
//
//						// Notify the streamer to stop streaming shard.
//						sf::Packet packet;
//						packet << ServerToClient::packageType::ShardClaimed;
//						packet << mineralId;
//						m_lobbyPlayers->at(i)->getClient()->sendPacket(packet);
//					}
//				}
//			}
//			else if (type == ClientToServer::packageType::MineralDrop)
//			{
//				std::vector<NetShared::MineralDropData> vec;
//				csm.packet >> vec;
//
//				if (player.get() == nullptr)
//					continue;
//				player->handleMineralShards(vec);
//			}
//			else if (type == ClientToServer::packageType::ExplosionEvent)
//			{
//				NetShared::Explosion exp;
//				csm.packet >> exp;
//				m_explosionQueue.push_back(exp);
//				m_explosionHistory.push_back(exp);
//			}
//			else if (type == ClientToServer::packageType::Mineral)
//			{
//				NetShared::MineralDamage mineral;
//				csm.packet >> mineral;
//				m_mineralEventQueue.push_back(mineral);
//				m_mineralEventHistory.push_back(mineral);
//			}
//			else if (type == ClientToServer::packageType::Animation)
//			{
//				NetShared::AnimationEvent event;
//				csm.packet >> event;
//
//				if (player.get() == nullptr)
//					continue;
//				player->m_currentAnimation = event;
//			}
//			else if (type == ClientToServer::packageType::Ping)
//			{
//				receivePing(csm.header.clientId);
//			}
//			else if (type == ClientToServer::packageType::Loaded)
//			{
//				if (player.get() == nullptr)
//					continue;
//				std::cout << "Player " << player->getClient()->getName() << " (" << csm.header.clientId << ") has loaded" << std::endl;
//				player->setLoaded(true);
//			}
//			else if (type == ClientToServer::packageType::Score)
//			{
//				int score;
//				csm.packet >> score;
//				player->addScoreToInventory(score);
//			}
//			else if (type == ClientToServer::packageType::SetColor)
//			{
//				float3 color;
//				csm.packet >> color;
//
//				std::cout << "Request to change color from client: " << csm.header.clientId << ". New color: (" << color.x << ", " << color.y << ", " << color.z << ")." << std::endl;
//				if (player == nullptr) {
//					std::cout << "Client is a spectator! Not allowed to change color.\n" << std::endl;
//				}
//				else {
//
//					bool inUse = false;
//					for (int i = 0; i < m_lobbyPlayers->size(); i++)
//					{
//						if (m_lobbyPlayers->at(i)->getColor() == color)
//							inUse = true;
//					}
//
//					if (!inUse || m_lobbySettings.teams)
//						player->setColor(color);
//					else
//						std::cout << "Unable to change color! Already in use.\n" << std::endl;
//				}
//			}
//			else if (type == ClientToServer::packageType::SetName)
//			{
//				std::string name;
//				csm.packet >> name;
//				std::cout << "Request to change name from client: " << csm.header.clientId << ". New name: " << name << std::endl;
//				client->setName(name);
//			}
//			else if (type == ClientToServer::packageType::SetReady)
//			{
//				bool status;
//				csm.packet >> status;
//				player->setReadyStatus(status);
//			}
//			else if (type == ClientToServer::packageType::LeaveLobby)
//			{
//				if (isInGroup) {
//					if (hasGroupAuthority) {
//						std::cout << "Request from group " << group->getId() << " to leave lobby " << getID() << std::endl;
//						// group request
//						disconnect(group);
//					}
//					else {
//						std::cout << "Request from client " << group->getId() << " in group " << group->getId() << " to leave lobby " << getID() << std::endl;
//						// player request
//						group->disconnect(client, NetShared::LeaveGroupCause::Voluntary); // disconnect from group
//						disconnect(client); // disconnect from lobby
//					}
//				}
//				else {
//					std::cout << "Request from client " << csm.header.clientId << " to leave lobby " << getID() << std::endl;
//					// player request
//					disconnect(client);
//				}
//			}
//			else if (type == ClientToServer::packageType::SetGameTime)
//			{
//				int newGameTime;
//				csm.packet >> newGameTime;
//				if (newGameTime != -1)
//				{
//					m_lobbySettings.gameTime = newGameTime;
//				}
//			}
//			else if (type == ClientToServer::packageType::SetPointsToWin)
//			{
//				int newPointsToWin;
//				csm.packet >> newPointsToWin;
//				if (newPointsToWin != -1)
//				{
//					m_lobbySettings.pointsGoal = newPointsToWin;
//				}
//			}
//			else if (type == ClientToServer::packageType::SetWormCount)
//			{
//				int newWormCount;
//				csm.packet >> newWormCount;
//				if (newWormCount != -1)
//					m_lobbySettings.wormCount = newWormCount;
//			}
//			else if (type == ClientToServer::packageType::SetMineralDensity)
//			{
//				int newMineralDensity;
//				csm.packet >> newMineralDensity;
//				if (newMineralDensity != -1)
//				{
//					m_lobbySettings.mineralDensity = newMineralDensity;
//				}
//			}
//			else if (type == ClientToServer::packageType::SetMapSize)
//			{
//				float newMapSize;
//				csm.packet >> newMapSize;
//
//				if (newMapSize != -1.f)
//				{
//					m_lobbySettings.mapsize = newMapSize;
//				}
//			}
//			else if (type == ClientToServer::packageType::SetHotSpotFrequency)
//			{
//				int newHotSpotFrequency;
//				csm.packet >> newHotSpotFrequency;
//
//				if (newHotSpotFrequency != -1)
//				{
//					m_lobbySettings.hotSpotFrequency = newHotSpotFrequency;
//				}
//			}
//			else if (type == ClientToServer::packageType::SetPowerUpFrequency)
//			{
//				int newPowerUpFrequency;
//				csm.packet >> newPowerUpFrequency;
//
//				if (newPowerUpFrequency != -1)
//				{
//					m_lobbySettings.powerUpFrequency = newPowerUpFrequency;
//				}
//			}
//			else if (type == ClientToServer::packageType::SetSeed)
//			{
//				//Currently not in use
//				int newSeed;
//				csm.packet >> newSeed;
//				if (newSeed != -1)
//				{
//					m_lobbySettings.seed = newSeed;
//				}
//			}
//			else if (type == ClientToServer::packageType::SetTeams)
//			{
//				bool b;
//				csm.packet >> b;
//				m_lobbySettings.teams = b;
//				m_game->setTeams(b);
//			}
//			else if (type == ClientToServer::packageType::GetHistory)
//			{
//				sf::Packet packet;
//				packet << ServerToClient::packageType::History;
//				packet << m_explosionHistory;
//				packet << m_mineralEventHistory;
//				std::shared_ptr<Spectator> spectator = getSpectator(csm.header.clientId);
//				if (spectator.get() == nullptr)
//					continue;
//				spectator->getClient()->sendPacket(packet);
//			}
//			else if (type == ClientToServer::packageType::ClaimPowerUp)
//			{
//				NetworkPowerup p;
//				csm.packet >> p;
//
//				if (m_game->removePowerup(p))
//					m_powerUpEventQueue.push_back(p);
//			}
//			else if (type == ClientToServer::packageType::DamagePowerupBox)
//			{
//				NetworkPowerupBox p;
//				csm.packet >> p;
//				m_powerUpBoxEventQueue.push_back(p);
//
//				if (m_game->damagePowerupBox(p)) // True if it was destroyed
//				{
//					NetworkPowerup pow;
//					pow.claimId = -1;
//					pow.networkId = m_powerupCounter++;
//					pow.position = p.position;
//					pow.type = p.type;
//
//					m_game->addPowerUp(pow);
//					m_powerUpEventQueue.push_back(pow);
//				}
//			}
//			else if (type == ClientToServer::packageType::DamageDecor)
//			{
//				NetworkDecor d;
//
//				csm.packet >> d;
//				m_decorDestructionEventQueue.push_back(d);
//			}
//			else if (type == ClientToServer::packageType::LostUDP)
//			{
//				//UGLY!
//				client->setUDPState(false);
//			}
//			else if (type == ClientToServer::packageType::RegainUDP)
//			{
//				//UGLY!
//				client->setUDPState(true);
//			}
//			else if (type == ClientToServer::packageType::GeneralBroadcast)
//			{
//				sf::Packet packetToSend;
//				packetToSend << ServerToClient::packageType::GeneralBroadcast;
//				const char* dataPtr = (const char*)csm.packet.getData();
//				int headerByteSize = sizeof(int) + 5; // ClientToServer::Header size is 5 but sizeof() method returns incorrect size
//				dataPtr += headerByteSize; // offset to point at container data
//				packetToSend.append(dataPtr, csm.packet.getDataSize() - headerByteSize);
//				// Broadcast
//				for (int i = 0; i < m_lobbyPlayers->size(); i++)
//				{
//					if (m_lobbyPlayers->at(i)->getClient()->getId() != csm.header.clientId) // send to everyone except sender
//						m_lobbyPlayers->at(i)->getClient()->sendPacket(packetToSend);
//				}
//				break; // break out of while loop
//			}
//			else
//			{
//				std::cout << "Unknown enum! :" << static_cast<int>(type) << std::endl;
//				break;
//			}
//		}
//
//		if (m_packets.size() > 0)
//		{
//			m_receiverMutex.lock();
//			m_packets.pop_front();
//			m_receiverMutex.unlock();
//		}
//	}
//}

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
				for (int i = 0; i < m_lobbyPlayers->size(); i++)
					m_lobbyPlayers->at(i)->getClient()->getConnection()->send(ServerToClient::packageType::Loaded, sf::Packet());
				for (int i = 0; i < m_spectators->size(); i++)
					m_spectators->at(i)->getClient()->getConnection()->send(ServerToClient::packageType::Loaded, sf::Packet());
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

//void Lobby::sendTcpPackage()
//{
//	m_powerupTimer.update();
//	m_timer.update();
//	if (m_timer.getTimePassed() > m_ticktime)
//	{
//		m_timer.reset();
//
//		std::string chatString;
//		size_t nrOfMessages = m_chatMessages.size();
//		for (size_t i = 0; i < nrOfMessages; i++)
//		{
//			chatString.append(m_chatMessages.front());
//			chatString.append("\n");
//			m_chatMessages.pop_front();
//		}
//
//		/* Create the TCP packet and pack data. */
//		sf::Packet packet;
//
//		packet << ServerToClient::packageType::Chat;
//		packet << chatString;
//
//		packet << ServerToClient::packageType::TimeLimit;
//		packet << m_game->getTimeRemaining();
//
//		if (m_explosionQueue.size() > 0)
//		{
//			packet << ServerToClient::packageType::Explosion;
//			packet << m_explosionQueue;
//			m_explosionQueue.clear();
//		}
//
//		if (m_powerUpEventQueue.size() > 0)
//		{
//			packet << ServerToClient::packageType::PowerupEvent;
//			packet << m_powerUpEventQueue;
//			m_powerUpEventQueue.clear();
//		}
//
//		if (m_powerupTimer.getTimePassed() > m_lobbySettings.powerUpFrequency && m_inGame && m_lobbySettings.powerUpFrequency != 0)
//		{
//			m_powerupTimer.reset();
//
//			NetworkPowerupBox box;
//			box.networkId = m_powerupCounter++;
//			box.dmg = 0;
//			box.health = 60;
//			if ((int)m_lobbySettings.mapsize > 0)
//			{
//				box.position = float3((float)(rand() % int(m_lobbySettings.mapsize)), (float)(rand() % int(m_lobbySettings.mapsize)), (float)(rand() % int(m_lobbySettings.mapsize)));
//			}
//			else
//			{
//				box.position = float3(0, 0, 0);
//				std::cout << "Warning: Lobby Settings Map Size <= 0\n";
//			}
//
//
//			box.type = rand() % 3;
//			m_game->addPowerUpBox(box);
//			m_powerUpBoxEventQueue.push_back(box);
//		}
//
//		if (m_powerUpBoxEventQueue.size() > 0)
//		{
//			packet << ServerToClient::packageType::PowerupBoxEvent;
//			packet << m_powerUpBoxEventQueue;
//			m_powerUpBoxEventQueue.clear();
//		}
//
//		if (m_decorDestructionEventQueue.size() > 0)
//		{
//			packet << ServerToClient::packageType::DamageDecorEvent;
//			packet << m_decorDestructionEventQueue;
//			m_decorDestructionEventQueue.clear();
//		}
//
//		if (m_playerDigAnimations.size() > 0)
//		{
//			packet << ServerToClient::packageType::Dig;
//			packet << m_playerDigAnimations;
//			m_playerDigAnimations.clear();
//		}
//
//		if (m_mineralEventQueue.size() > 0)
//		{
//			packet << ServerToClient::packageType::Mineral;
//			packet << m_mineralEventQueue;
//			m_mineralEventQueue.clear();
//		}
//
//		/*if (m_animationQueue.size() > 0)
//		{
//			packet << ServerToClient::packageType::Animation;
//			packet << m_animationQueue;
//			m_animationQueue.clear();
//		}*/
//
//		if (m_dropQueue.size() > 0)
//		{
//			packet << ServerToClient::packageType::Drop;
//			packet << m_dropQueue;
//			m_dropQueue.clear();
//		}
//
//		/*std::vector<NetShared::MineralDropData> vec;
//		for (int i = 0; i < m_lobbyPlayers->size(); i++)
//		{
//			vec.insert(vec.end(), m_lobbyPlayers->at(i)->m_mineralShards.begin(), m_lobbyPlayers->at(i)->m_mineralShards.end());
//		}
//		packet << ServerToClient::packageType::MineralDropStream;
//		packet << vec;*/
//
//		if (m_pingCounter++ > SERVER_TICK_RATE)
//		{
//			m_pingCounter = 0;
//			packet << ServerToClient::packageType::Ping;
//
//			m_playerMutex->lock();
//			for (unsigned int i = 0; i < m_lobbyPlayers->size(); i++)
//			{
//				m_lobbyPlayers->at(i)->setPingSendTime(std::chrono::steady_clock::now());
//			}
//			m_playerMutex->unlock();
//		}
//
//		while (!m_killfeedQueue.empty())
//		{
//			packet << ServerToClient::packageType::KillfeedData;
//			packet << m_killfeedQueue.front();
//			m_killfeedQueue.pop();
//		}
//
//		if (m_game->gameOver())
//		{
//			//m_mineralShards.clear();
//			m_explosionHistory.clear();
//			m_mineralEventHistory.clear();
//
//			std::vector<ServerToClient::ScoreBoardEntry> tempScoreBoard;
//
//			m_playerMutex->lock();
//			for (int i = 0; i < m_lobbyPlayers->size(); i++)
//			{
//				std::shared_ptr<Player> player = m_lobbyPlayers->at(i);
//
//				m_lobbyPlayers->at(i)->setReadyStatus(false);
//				m_lobbyPlayers->at(i)->setLoaded(false);
//
//				ServerToClient::ScoreBoardEntry tempEntry = player->getScoreboardStats();
//				tempScoreBoard.push_back(tempEntry);
//			}
//			m_playerMutex->unlock();
//
//			m_inLobby = true;
//			m_inGame = false;
//			m_game->resetGame();
//			m_lobbySettings.seed = rand();
//
//			packet << ServerToClient::packageType::GameOver;
//			packet << ServerToClient::packageType::ScoreBoard;
//			packet << tempScoreBoard;
//		}
//
//		if (m_inLobby)
//		{
//			// handle queue dequeueing
//			// TODO unsafe thread code. Only read lists when mutex locked
//			while (m_lobbyPlayers->size() < m_lobbySettings.playerCapacity && m_spectators->size() > 0)
//			{
//				// move spectator to players
//				m_spectatorMutex->lock();
//				std::shared_ptr<Spectator> spectator = m_spectators->front();
//				m_spectatorMutex->unlock();
//				removeSpectator(spectator->getClient()->getId());
//
//				addPlayer(spectator->getClient());
//
//				m_spectatorMutex->lock();
//				packet << ServerToClient::packageType::ClientTypeTransfer;
//				packet << spectator->getClient()->getId();
//				packet << (uint8_t)ClientPlayerType::Player;
//				m_spectatorMutex->unlock();
//			}
//
//			// ready set
//			{
//				std::vector<ServerToClient::ReadySet> vec;
//				m_playerMutex->lock();
//				for (int i = 0; i < m_lobbyPlayers->size(); i++)
//				{
//					vec.push_back(ServerToClient::ReadySet(uint8_t(m_lobbyPlayers->at(i)->getClient()->getId()), m_lobbyPlayers->at(i)->getReadyStatus(), m_lobbyPlayers->at(i)->getClient()->getWideName(), m_lobbyPlayers->at(i)->getColor()));
//				}
//				m_playerMutex->unlock();
//				packet << ServerToClient::packageType::ReadyData;
//				packet << vec;
//			}
//			// lobby spectators
//			{
//				std::vector<ServerToClient::LobbySpectator> vec_spectators;
//				m_playerMutex->lock();
//				for (size_t i = 0; i < m_spectators->size(); i++)
//					vec_spectators.push_back(ServerToClient::LobbySpectator(m_spectators->at(i)->getClient()->getId(), m_spectators->at(i)->getClient()->getWideName()));
//				m_playerMutex->unlock();
//				packet << ServerToClient::packageType::LobbySpectators;
//				packet << vec_spectators;
//			}
//			// lobby settings
//			size_t connectedClientsInLobby = m_lobbyPlayers->size() + m_spectators->size();
//			if (m_oldLobbySettings != m_lobbySettings || m_oldNumberOfClients != connectedClientsInLobby)
//			{
//				m_lobbySettings.nrOfPlayers = (int)m_lobbyPlayers->size();
//				packet << ServerToClient::packageType::LobbySettings;
//				packet << m_lobbySettings;
//				m_oldLobbySettings = m_lobbySettings;
//				m_oldNumberOfClients = connectedClientsInLobby;
//			}
//
//			attemptStartGame();
//		}
//		else
//		{
//			m_oldNumberOfClients = 0;
//		}
//
//		/* Playerdata streaming*/
//		std::vector<PlayerData> pdVec;
//		m_playerMutex->lock();
//		for (int i = 0; i < m_lobbyPlayers->size(); i++)
//		{
//			PlayerData pd;
//			pd.playerId = m_lobbyPlayers->at(i)->getClient()->getId();
//			pd.positions = m_lobbyPlayers->at(i)->getPos();
//			pd.health = m_lobbyPlayers->at(i)->getHealth();
//			pd.scoreInventory = m_lobbyPlayers->at(i)->getScoreInInventory();
//			pd.scoreBank = m_lobbyPlayers->at(i)->getScoreInBank();
//			pd.directions = m_lobbyPlayers->at(i)->getDir();
//			pd.rotation = m_lobbyPlayers->at(i)->getRot();
//			pd.playerName = m_lobbyPlayers->at(i)->getClient()->getName();
//			pd.pingTime = m_lobbyPlayers->at(i)->getPing();
//			pd.color = m_lobbyPlayers->at(i)->getColor();
//			pd.gd = m_lobbyPlayers->at(i)->getGrappleData();
//			pd.bd = *m_lobbyPlayers->at(i)->getBombs();
//			pd.shards = m_lobbyPlayers->at(i)->m_mineralShards;
//			pd.anim = m_lobbyPlayers->at(i)->m_currentAnimation;
//			pdVec.push_back(pd);
//			m_lobbyPlayers->at(i)->cleanBombs();
//		}
//		m_playerMutex->unlock();
//
//		sf::Packet udpPacket;
//		udpPacket << pdVec;
//
//		m_playerMutex->lock();
//		for (int i = 0; i < m_lobbyPlayers->size(); i++)
//		{
//			sf::Packet tcpPacket = packet;
//
//			if (!m_lobbyPlayers->at(i)->getClient()->isUDPActive())
//			{
//				tcpPacket << ServerToClient::packageType::PlayerData;
//				tcpPacket << pdVec;
//			}
//
//			m_lobbyPlayers->at(i)->getClient()->sendPacket(tcpPacket);
//			m_udpSocket->send(udpPacket, m_lobbyPlayers->at(i)->getClient()->getIp(), m_lobbyPlayers->at(i)->getClient()->getPort());
//		}
//		m_playerMutex->unlock();
//
//		m_spectatorMutex->lock();
//		for (int i = 0; i < m_spectators->size(); i++)
//		{
//			sf::Packet tcpPacket = packet;
//
//			if (!m_spectators->at(i)->getClient()->isUDPActive())
//			{
//				tcpPacket << ServerToClient::packageType::PlayerData;
//				tcpPacket << pdVec;
//			}
//
//
//			m_spectators->at(i)->getClient()->sendPacket(tcpPacket);
//
//			m_udpSocket->send(udpPacket, m_spectators->at(i)->getClient()->getIp(), m_spectators->at(i)->getClient()->getPort());
//		}
//		m_spectatorMutex->unlock();
//	}
//}

void Lobby::sendDataToPlayers()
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
		std::list<sf::Packet> packetList;
		//sf::Packet packet;

		packetList.push_back(sf::Packet() << ServerToClient::packageType::Chat << chatString);

		packetList.push_back(sf::Packet() << ServerToClient::packageType::TimeLimit << m_game->getTimeRemaining());

		if (m_explosionQueue.size() > 0)
		{
			packetList.push_back(sf::Packet() << ServerToClient::packageType::Explosion << m_explosionQueue);
			m_explosionQueue.clear();
		}

		if (m_powerUpEventQueue.size() > 0)
		{
			packetList.push_back(sf::Packet() << ServerToClient::packageType::PowerupEvent << m_powerUpEventQueue);
			m_powerUpEventQueue.clear();
		}

		if (m_powerupTimer.getTimePassed() > m_lobbySettings.powerUpFrequency && m_inGame && m_lobbySettings.powerUpFrequency != 0)
		{
			m_powerupTimer.reset();

			NetworkPowerupBox box;
			box.networkId = m_powerupCounter++;
			box.dmg = 0;
			box.health = 30;
			if ((int)m_lobbySettings.mapsize > 0)
			{
				box.position = float3((float)(rand() % int(m_lobbySettings.mapsize)), (float)(rand() % int(m_lobbySettings.mapsize)), (float)(rand() % int(m_lobbySettings.mapsize)));
			}
			else
			{
				box.position = float3(0, 0, 0);
				std::cout << "Warning: Lobby Settings Map Size <= 0\n";
			}


			box.type = rand() % (int)PowerupType::LENGTH;
			m_game->addPowerUpBox(box);
			m_powerUpBoxEventQueue.push_back(box);
		}

		if (m_powerUpBoxEventQueue.size() > 0)
		{
			packetList.push_back(sf::Packet() << ServerToClient::packageType::PowerupBoxEvent << m_powerUpBoxEventQueue);
			m_powerUpBoxEventQueue.clear();
		}

		if (m_decorDestructionEventQueue.size() > 0)
		{
			packetList.push_back(sf::Packet() << ServerToClient::packageType::DamageDecorEvent << m_decorDestructionEventQueue);
			m_decorDestructionEventQueue.clear();
		}

		if (m_playerDigAnimations.size() > 0)
		{
			packetList.push_back(sf::Packet() << ServerToClient::packageType::Dig << m_playerDigAnimations);
			m_playerDigAnimations.clear();
		}

		if (m_mineralEventQueue.size() > 0)
		{
			packetList.push_back(sf::Packet() << ServerToClient::packageType::Mineral << m_mineralEventQueue);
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
			packetList.push_back(sf::Packet() << ServerToClient::packageType::Drop << m_dropQueue);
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
			packetList.push_back(sf::Packet() << ServerToClient::packageType::Ping);

			m_playerMutex->lock();
			for (unsigned int i = 0; i < m_lobbyPlayers->size(); i++)
			{
				m_lobbyPlayers->at(i)->setPingSendTime(std::chrono::steady_clock::now());
			}
			m_playerMutex->unlock();
		}

		while (!m_killfeedQueue.empty())
		{
			packetList.push_back(sf::Packet() << ServerToClient::packageType::KillfeedData << m_killfeedQueue.front());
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
				std::shared_ptr<Player> player = m_lobbyPlayers->at(i);

				m_lobbyPlayers->at(i)->setReadyStatus(false);
				m_lobbyPlayers->at(i)->setLoaded(false);

				ServerToClient::ScoreBoardEntry tempEntry = player->getScoreboardStats();
				tempScoreBoard.push_back(tempEntry);
			}
			m_playerMutex->unlock();

			m_inLobby = true;
			m_inGame = false;
			m_game->resetGame();
			m_lobbySettings.seed = rand();

			packetList.push_back(sf::Packet() << ServerToClient::packageType::GameOver);
			packetList.push_back(sf::Packet() << ServerToClient::packageType::ScoreBoard << tempScoreBoard);
		}

		if (m_inLobby)
		{
			// handle queue dequeueing
			// TODO unsafe thread code. Only read lists when mutex locked
			while (m_lobbyPlayers->size() < m_lobbySettings.playerCapacity && m_spectators->size() > 0)
			{
				// move spectator to players
				m_spectatorMutex->lock();
				std::shared_ptr<Spectator> spectator = m_spectators->front();
				m_spectatorMutex->unlock();
				removeSpectator(spectator->getClient()->getId());

				addPlayer(spectator->getClient());

				m_spectatorMutex->lock();
				packetList.push_back(sf::Packet() << ServerToClient::packageType::ClientTypeTransfer << spectator->getClient()->getId() << (uint8_t)ClientPlayerType::Player);
				m_spectatorMutex->unlock();
			}

			// ready set
			{
				std::vector<ServerToClient::ReadySet> vec;
				m_playerMutex->lock();
				for (int i = 0; i < m_lobbyPlayers->size(); i++)
				{
					vec.push_back(ServerToClient::ReadySet(uint8_t(m_lobbyPlayers->at(i)->getClient()->getId()), m_lobbyPlayers->at(i)->getReadyStatus(), m_lobbyPlayers->at(i)->getClient()->getWideName(), m_lobbyPlayers->at(i)->getColor()));
				}
				m_playerMutex->unlock();
				packetList.push_back(sf::Packet() << ServerToClient::packageType::ReadyData << vec);
			}
			// lobby spectators
			{
				std::vector<ServerToClient::LobbySpectator> vec_spectators;
				m_playerMutex->lock();
				for (size_t i = 0; i < m_spectators->size(); i++)
					vec_spectators.push_back(ServerToClient::LobbySpectator(m_spectators->at(i)->getClient()->getId(), m_spectators->at(i)->getClient()->getWideName()));
				m_playerMutex->unlock();
				packetList.push_back(sf::Packet() << ServerToClient::packageType::LobbySpectators << vec_spectators);
			}
			// lobby settings
			size_t connectedClientsInLobby = m_lobbyPlayers->size() + m_spectators->size();
			if (m_oldLobbySettings != m_lobbySettings || m_oldNumberOfClients != connectedClientsInLobby)
			{
				m_lobbySettings.nrOfPlayers = (int)m_lobbyPlayers->size();
				packetList.push_back(sf::Packet() << ServerToClient::packageType::LobbySettings << m_lobbySettings);
				m_oldLobbySettings = m_lobbySettings;
				m_oldNumberOfClients = connectedClientsInLobby;
			}

			attemptStartGame();
		}
		else
		{
			m_oldNumberOfClients = 0;
		}

		/* Playerdata streaming*/
		std::vector<PlayerData> pdVec;
		m_playerMutex->lock();
		for (int i = 0; i < m_lobbyPlayers->size(); i++)
		{
			PlayerData pd;
			pd.playerId = m_lobbyPlayers->at(i)->getClient()->getId();
			pd.positions = m_lobbyPlayers->at(i)->getPos();
			pd.health = m_lobbyPlayers->at(i)->getHealth();
			pd.scoreInventory = m_lobbyPlayers->at(i)->getScoreInInventory();
			pd.scoreBank = m_lobbyPlayers->at(i)->getScoreInBank();
			pd.directions = m_lobbyPlayers->at(i)->getDir();
			pd.rotation = m_lobbyPlayers->at(i)->getRot();
			pd.playerName = m_lobbyPlayers->at(i)->getClient()->getName();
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

		sf::Packet udpPacket = ClientConnection::createMessage(ServerToClient::packageType::PlayerData);
		udpPacket << pdVec;

		// send tcp/udp data to all players
		m_playerMutex->lock();
		for (size_t iPlayer = 0; iPlayer < m_lobbyPlayers->size(); iPlayer++)
		{
			const std::shared_ptr<ClientConnection>& conn = m_lobbyPlayers->at(iPlayer)->getClient()->getConnection();
			for (auto& packet : packetList)
				conn->send(packet);
			conn->send(udpPacket, ProtocolMode::TCP);
		}
		m_playerMutex->unlock();
		// send tcp/udp data to all spectators
		m_spectatorMutex->lock();
		for (size_t iSpectator = 0; iSpectator < m_spectators->size(); iSpectator++)
		{
			const std::shared_ptr<ClientConnection>& conn = m_spectators->at(iSpectator)->getClient()->getConnection();
			for (auto& packet : packetList)
				conn->send(packet);
			conn->send(udpPacket, ProtocolMode::TCP);
		}
		m_spectatorMutex->unlock();
	}
}

void Lobby::attemptStartGame()
{
	if (m_lobbyPlayers->size() == 0)
		return;

	bool allReady = true;
	m_playerMutex->lock();
	for (int i = 0; i < m_lobbyPlayers->size() && allReady; i++)
		if (!m_lobbyPlayers->at(i)->getReadyStatus())
			allReady = false;
	m_playerMutex->unlock();

	if (allReady)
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

void Lobby::addPlayer(std::shared_ptr<GameClientConnection> client)
{
	std::shared_ptr<Player> player = std::make_shared<Player>(client);
	player->setPingSendTime(std::chrono::steady_clock::now());
	if (m_game->getTeams())
	{
		int colIdx = player->getClient()->getId() % 4;
		player->setColor(m_teamColors.m_colorList[colIdx]);
	}
	else
	{
		for (int i = 0; i < m_teamColors.nrOfColors; i++)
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

	m_playerMutex->lock();
	m_lobbyPlayers->push_back(player);
	m_playerMutex->unlock();
}

void Lobby::addSpectator(std::shared_ptr<GameClientConnection> client)
{
	std::shared_ptr<Spectator> spec = std::make_shared<Spectator>(client);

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
		if (m_lobbyPlayers->at(i)->getClient()->getId() == idToRemove)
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
		if (m_spectators->at(i)->getClient()->getId() == idToRemove)
		{
			m_spectators->erase(m_spectators->begin() + i);
			result = true;
			break;
		}
	}
	m_spectatorMutex->unlock();

	return result;
}

bool Lobby::connect(std::shared_ptr<GameClientConnection> client)
{
	if (client == nullptr)
		return false;
	if (client->getConnectedLobbyId() != -1) {
		std::cout << "Warning: Client " << client->getId() << " is already in a lobby!" << std::endl;
		return false;
	}

	if (m_inGame) {
		// join as spectator
		addSpectator(client);

		std::cout << client->getName() << " (" << client->getId() << ") " << "has started spectating lobby " << getID() << std::endl;

		sf::Packet packet = client->getConnection()->createMessage(ServerToClient::packageType::SpectateLobby);
		packet << getID();
		packet << getLobbySettings();
		client->getConnection()->send(packet);
	}
	else {
		// in lobby
		if (isFull()) {
			// join as spectator
			addSpectator(client);

			std::cout << client->getName() << " (" << client->getId() << ") " << "has been transfered to lobby " << getID() << " as spectator" << std::endl;

			// notify client
			sf::Packet packet = client->getConnection()->createMessage(ServerToClient::packageType::LobbyId);
			packet << getID();
			packet << (int)ClientPlayerType::Spectator;
			client->getConnection()->send(packet);
		}
		else {
			// join as player
			addPlayer(client);

			std::cout << client->getName() << " (" << client->getId() << ") " << "has been transfered to lobby " << getID() << std::endl;

			// notify client
			sf::Packet packet = client->getConnection()->createMessage(ServerToClient::packageType::LobbyId);
			packet << getID();
			packet << (int)ClientPlayerType::Player;
			client->getConnection()->send(packet);
		}
	}
	client->setConnectedLobbyId(getID());
	return true;
}

bool Lobby::connect(std::shared_ptr<ClientGroup> group)
{
	if (group == nullptr)
		return false;
	if (group->getConnectedLobbyId() != -1) {
		std::cout << "Warning: Group " << group->getId() << " is already in a lobby!" << std::endl;
		return false;
	}

	for (size_t i = 0; i < group->getClients().size(); i++)
		connect(group->getClients()[i]);
	m_groups.push_back(group);
	group->setConnectedLobbyId(getID());
	group->setStatus(m_inLobby ? NetShared::GroupStatus::InLobby : NetShared::GroupStatus::InGame);
	std::cout << "Connecing group " << group->getId() << " to lobby " << getID() << std::endl;
	return true;
}

bool Lobby::disconnect(std::shared_ptr<GameClientConnection> client)
{
	if (client == nullptr)
		return false;

	bool removed = false;
	removed |= removePlayer(client->getConnection()->getId());
	removed |= removeSpectator(client->getConnection()->getId());
	if (removed) {
		client->getConnection()->send(ServerToClient::packageType::LeaveLobby, sf::Packet());

		client->setConnectedLobbyId(-1);

		m_timer_empty.reset();

		std::cout << "Disconnected client " << client->getConnection()->getId() << " from lobby " << getID() << std::endl;
	}
	else
		std::cout << "Warning: Failed disconnecting client " << client->getConnection()->getId() << " from lobby " << getID() << std::endl;
	return removed;
}

bool Lobby::disconnect(std::shared_ptr<ClientGroup> group)
{
	if (group == nullptr)
		return false;

	// find group
	int idx = -1;
	for (size_t i = 0; i < m_groups.size(); i++)
	{
		if (m_groups[i] == group) {
			idx = (int)i;
			break;
		}
	}
	if (idx != -1) {
		for (size_t i = 0; i < group->getClients().size(); i++)
			disconnect(group->getClients()[i]);
		group->setStatus(NetShared::GroupStatus::Idling); // returns to lobby
		group->setConnectedLobbyId(-1);
		m_groups.erase(m_groups.begin() + idx);
		std::cout << "Disconnected group " << group->getId() << " from lobby " << getID() << std::endl;
		return true;
	}
	std::cout << "Warning: Didnt find group " << group->getId() << " in lobby " << getID() << std::endl;
	return false; // didnt find group
}

//void Lobby::disconnectPlayer(int id)
//{
//	m_lobbyPlayers->at(id)->getReceiverSocket()->disconnect();
//	m_lobbyPlayers->at(id)->getSenderSocket()->disconnect();
//	m_lobbyPlayers->erase(m_lobbyPlayers->begin() + id);
//	std::cout << "Player " << id << " disconnected.\n";
//}
//
//void Lobby::disconnectSpectator(int id)
//{
//	m_spectators->at(id)->cReceiverSocket->disconnect();
//	m_spectators->at(id)->cSenderSocket->disconnect();
//	m_spectators->erase(m_spectators->begin() + id);
//	std::cout << "Spectator " << id << " disconnected.\n";
//}

void Lobby::endGame()
{
	m_game->setTimeRemaining(0.0);
}

void Lobby::onMessage(const std::shared_ptr<ClientConnection>& clientConnection, sf::Packet receivedPacket)
{
	int intType;
	receivedPacket >> intType;
	ClientToServer::LobbyMessage type = (ClientToServer::LobbyMessage)intType;
	ClientId cid = clientConnection->getId();

	//Who the packet comes from
	std::shared_ptr<GameClientConnection> client = getClient(cid);
	if (client.get() == nullptr)
		return; // client doesnt exist in lobby, ignore message
	std::shared_ptr<Player> player = getPlayer(cid); // might be nullptr (can be spectator)
	std::shared_ptr<ClientGroup> group;
	if (client != nullptr)
		group = getGroup(client->getConnectedGroupId());
	bool isInGroup = (group != nullptr);
	bool hasGroupAuthority = (isInGroup && group->getHost() == client);

	//printf("Received Enum: %i\n", type); // DEBUG
	if (type == ClientToServer::LobbyMessage::Chat)
	{
		std::string chatMsg;
		receivedPacket >> chatMsg;

		if (chatMsg != "")
		{
			m_chatMessages.push_back(chatMsg);
		}
	}
	else if (type == ClientToServer::LobbyMessage::Bomb)
	{
		std::vector<NetShared::PlayerBomb> bombs;
		receivedPacket >> bombs;

		player->handleBombs(bombs);
	}
	else if (type == ClientToServer::LobbyMessage::Damage)
	{
		ClientToServer::PlayerDamage damageInfo;
		receivedPacket >> damageInfo;
		std::shared_ptr<Player> targetPlayer = getPlayer(damageInfo.targetID);
		if (targetPlayer->getHealth() > 0)
		{
			if (targetPlayer->takeDamage(damageInfo.dmg))
			{
				std::shared_ptr<Player> sourcePlayer = getPlayer(damageInfo.damageSourceID);
				if (sourcePlayer.get()) {
					//Target died, add a event for the kill feed
					m_killfeedQueue.push(ServerToClient::Killfeed(sourcePlayer->getClient()->getName(), targetPlayer->getClient()->getName(), damageInfo.damageType, targetPlayer->getScoreInInventory()));
					// update scoreboard death
					targetPlayer->addScoreToDeath(1);
					// update scoreboard kill
					if (targetPlayer->getClient()->getId() != sourcePlayer->getClient()->getId()) // if killed by another player (suicide doesnt count)
						sourcePlayer->addScoreToKill(1);
				}
			}
			// notify about damage (to all players)
			for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
			{
				m_lobbyPlayers->at(i)->getClient()->getConnection()->send(ServerToClient::packageType::NotifyPlayerDamage, damageInfo);
			}
		}
	}
	else if (type == ClientToServer::LobbyMessage::Deposit)
	{
		int amount;
		receivedPacket >> amount;
		player->addScoreToBank(amount);
	}
	else if (type == ClientToServer::LobbyMessage::Dig)
	{
		int id;
		receivedPacket >> id;
		m_playerDigAnimations.push_back(id);
	}
	else if (type == ClientToServer::LobbyMessage::Respawn)
	{
		player->respawn();
	}
	else if (type == ClientToServer::LobbyMessage::Drop)
	{
		NetShared::PlayerDrop drop;
		receivedPacket >> drop;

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
	else if (type == ClientToServer::LobbyMessage::ClaimMineralDrop)
	{
		int mineralId;
		int amount;
		receivedPacket >> mineralId;
		receivedPacket >> amount;

		if (player.get()) {
			for (int i = 0; i < m_lobbyPlayers->size(); i++)
			{
				if (m_lobbyPlayers->at(i)->claimMineralShard(mineralId))
				{
					player->addScoreToInventory(amount);

					// Notify the streamer to stop streaming shard.
					m_lobbyPlayers->at(i)->getClient()->getConnection()->send(ServerToClient::packageType::ShardClaimed, mineralId);
				}
			}
		}
	}
	else if (type == ClientToServer::LobbyMessage::MineralDrop)
	{
		std::vector<NetShared::MineralDropData> vec;
		receivedPacket >> vec;

		if (player.get())
			player->handleMineralShards(vec);
	}
	else if (type == ClientToServer::LobbyMessage::ExplosionEvent)
	{
		NetShared::Explosion exp;
		receivedPacket >> exp;
		m_explosionQueue.push_back(exp);
		m_explosionHistory.push_back(exp);
	}
	else if (type == ClientToServer::LobbyMessage::Mineral)
	{
		NetShared::MineralDamage mineral;
		receivedPacket >> mineral;
		m_mineralEventQueue.push_back(mineral);
		m_mineralEventHistory.push_back(mineral);
	}
	else if (type == ClientToServer::LobbyMessage::Animation)
	{
		NetShared::AnimationEvent event;
		receivedPacket >> event;

		if (player.get())
			player->m_currentAnimation = event;
	}
	else if (type == ClientToServer::LobbyMessage::Ping)
	{
		receivePing(cid);
	}
	else if (type == ClientToServer::LobbyMessage::Loaded)
	{
		if (player.get()) {
			std::cout << "Player " << player->getClient()->getName() << " (" << cid << ") has loaded" << std::endl;
			player->setLoaded(true);
		}
	}
	else if (type == ClientToServer::LobbyMessage::Score)
	{
		int score;
		receivedPacket >> score;
		player->addScoreToInventory(score);
	}
	else if (type == ClientToServer::LobbyMessage::SetColor)
	{
		float3 color;
		receivedPacket >> color;

		std::cout << "Request to change color from client: " << cid << ". New color: (" << color.x << ", " << color.y << ", " << color.z << ")." << std::endl;
		if (player == nullptr) {
			std::cout << "Client is a spectator! Not allowed to change color.\n" << std::endl;
		}
		else {

			bool inUse = false;
			for (int i = 0; i < m_lobbyPlayers->size(); i++)
			{
				if (m_lobbyPlayers->at(i)->getColor() == color)
					inUse = true;
			}

			if (!inUse || m_lobbySettings.teams)
				player->setColor(color);
			else
				std::cout << "Unable to change color! Already in use.\n" << std::endl;
		}
	}
	else if (type == ClientToServer::LobbyMessage::SetReady)
	{
		bool status;
		receivedPacket >> status;
		player->setReadyStatus(status);
	}
	else if (type == ClientToServer::LobbyMessage::LeaveLobby)
	{
		if (isInGroup) {
			if (hasGroupAuthority) {
				std::cout << "Request from group " << group->getId() << " to leave lobby " << getID() << std::endl;
				// group request
				disconnect(group);
			}
			else {
				std::cout << "Request from client " << group->getId() << " in group " << group->getId() << " to leave lobby " << getID() << std::endl;
				// player request
				group->disconnect(client, NetShared::LeaveGroupCause::Voluntary); // disconnect from group
				disconnect(client); // disconnect from lobby
			}
		}
		else {
			std::cout << "Request from client " << cid << " to leave lobby " << getID() << std::endl;
			// player request
			disconnect(client);
		}
	}
	else if (type == ClientToServer::LobbyMessage::SetGameTime)
	{
		int newGameTime;
		receivedPacket >> newGameTime;
		if (newGameTime != -1)
		{
			m_lobbySettings.gameTime = newGameTime;
		}
	}
	else if (type == ClientToServer::LobbyMessage::SetPointsToWin)
	{
		int newPointsToWin;
		receivedPacket >> newPointsToWin;
		if (newPointsToWin != -1)
		{
			m_lobbySettings.pointsGoal = newPointsToWin;
		}
	}
	else if (type == ClientToServer::LobbyMessage::SetWormCount)
	{
		int newWormCount;
		receivedPacket >> newWormCount;
		if (newWormCount != -1)
			m_lobbySettings.wormCount = newWormCount;
	}
	else if (type == ClientToServer::LobbyMessage::SetMineralDensity)
	{
		int newMineralDensity;
		receivedPacket >> newMineralDensity;
		if (newMineralDensity != -1)
		{
			m_lobbySettings.mineralDensity = newMineralDensity;
		}
	}
	else if (type == ClientToServer::LobbyMessage::SetMapSize)
	{
		float newMapSize;
		receivedPacket >> newMapSize;

		if (newMapSize != -1.f)
		{
			m_lobbySettings.mapsize = newMapSize;
		}
	}
	else if (type == ClientToServer::LobbyMessage::SetHotSpotFrequency)
	{
		int newHotSpotFrequency;
		receivedPacket >> newHotSpotFrequency;

		if (newHotSpotFrequency != -1)
		{
			m_lobbySettings.hotSpotFrequency = newHotSpotFrequency;
		}
	}
	else if (type == ClientToServer::LobbyMessage::SetPowerUpFrequency)
	{
		int newPowerUpFrequency;
		receivedPacket >> newPowerUpFrequency;

		if (newPowerUpFrequency != -1)
		{
			m_lobbySettings.powerUpFrequency = newPowerUpFrequency;
		}
	}
	else if (type == ClientToServer::LobbyMessage::SetSeed)
	{
		//Currently not in use
		int newSeed;
		receivedPacket >> newSeed;
		if (newSeed != -1)
		{
			m_lobbySettings.seed = newSeed;
		}
	}
	else if (type == ClientToServer::LobbyMessage::SetTeams)
	{
		bool b;
		receivedPacket >> b;
		m_lobbySettings.teams = b;
		m_game->setTeams(b);
	}
	else if (type == ClientToServer::LobbyMessage::GetHistory)
	{
		std::shared_ptr<Spectator> spectator = getSpectator(cid);
		if (spectator.get()) {
			sf::Packet packet = spectator->getClient()->getConnection()->createMessage(ServerToClient::packageType::History);
			packet << m_explosionHistory;
			packet << m_mineralEventHistory;
			spectator->getClient()->getConnection()->send(packet);
		}
	}
	else if (type == ClientToServer::LobbyMessage::ClaimPowerUp)
	{
		NetworkPowerup p;
		receivedPacket >> p;

		if (m_game->removePowerup(p))
			m_powerUpEventQueue.push_back(p);
	}
	else if (type == ClientToServer::LobbyMessage::ActivatePowerUp)
	{
		NetworkPowerup p;
		receivedPacket >> p;

		sf::Packet msg;
		msg << ServerToClient::packageType::ActivatePowerup;
		msg << p;
		for (auto& iPlayer : *m_lobbyPlayers)
			iPlayer->getClient()->getConnection()->send(msg);
		for (auto& iSpectator : *m_spectators)
			iSpectator->getClient()->getConnection()->send(msg);
	}
	else if (type == ClientToServer::LobbyMessage::DamagePowerupBox)
	{
		NetworkPowerupBox p;
		receivedPacket >> p;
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
	else if (type == ClientToServer::LobbyMessage::DamageDecor)
	{
		NetworkDecor d;

		receivedPacket >> d;
		m_decorDestructionEventQueue.push_back(d);
	}
	else if (type == ClientToServer::LobbyMessage::PlayerData_UDP) {
		ClientInformation clientInfo;
		receivedPacket >> clientInfo;
		std::shared_ptr<Player> targetPlayer = getPlayer(clientInfo.clientId);
		if (targetPlayer.get()) {
			targetPlayer->setPos(clientInfo.position);
			targetPlayer->setRot(clientInfo.rotation);
			targetPlayer->startGrapple(clientInfo.gd.startGrapple, clientInfo.gd.grapplePos, clientInfo.gd.grappleDir);
			targetPlayer->stopGrapple(clientInfo.gd.stopGrapple);
		}
	}
	else if (type == ClientToServer::LobbyMessage::GeneralBroadcast)
	{
		sf::Packet packetToSend;
		packetToSend << ServerToClient::packageType::GeneralBroadcast;
		const char* dataPtr = (const char*)receivedPacket.getData();
		int headerByteSize = sizeof(int); // header only consist of id
		dataPtr += headerByteSize; // offset to point at container data
		packetToSend.append(dataPtr, receivedPacket.getDataSize() - headerByteSize);
		// Broadcast
		for (int i = 0; i < m_lobbyPlayers->size(); i++)
		{
			if (m_lobbyPlayers->at(i)->getClient()->getId() != cid) // send to everyone except sender
				m_lobbyPlayers->at(i)->getClient()->getConnection()->send(packetToSend);
		}
	}
	else
	{
		std::cout << "(Lobby) Unknown enum: " << static_cast<int>(type) << std::endl;
	}
}

//void Lobby::pushBackPacket(ClientToServer::CSM csm)
//{
//	m_receiverMutex.lock();
//	m_packets.push_back(csm);
//	m_receiverMutex.unlock();
//}

void Lobby::disconnectAll()
{
	for (int i = (int)m_groups.size() - 1; i >= 0; i--)
		disconnect(m_groups[i]);
	for (int i = (int)m_lobbyPlayers->size() - 1; i >= 0; i--)
		disconnect(m_lobbyPlayers->at(i)->getClient());
	for (int i = (int)m_spectators->size() - 1; i >= 0; i--)
		disconnect(m_spectators->at(i)->getClient());
}

std::shared_ptr<ClientGroup> Lobby::getGroup(GroupId gid)
{
	if (gid != -1) {
		for (size_t i = 0; i < m_groups.size(); i++)
		{
			if (m_groups[i]->getId() == gid)
				return m_groups[i];
		}
	}
	return std::shared_ptr<ClientGroup>();
}

void Lobby::run()
{
	if (getNrOfPlayers() == 0)
		m_timer_empty.update();

	//Profiler::start("handlePackages");
	//handlePackages();
	//Profiler::stop();

	Profiler::start("updateGameLogic");
	updateGameLogic();
	Profiler::stop();

	//Profiler::start("sendTcpPackage");
	//sendTcpPackage();
	//Profiler::stop();
	Profiler::start("sendDataToPlayers");
	sendDataToPlayers();
	Profiler::stop();
}

double Lobby::getTimeEmpty() const
{
	return m_timer_empty.getTimePassed();
}

std::shared_ptr<Player> Lobby::getPlayer(ClientId id) const
{
	std::shared_ptr<Player> player;
	m_playerMutex->lock();
	for (int i = 0; i < m_lobbyPlayers->size(); i++)
	{
		if (m_lobbyPlayers->at(i)->getClient()->getConnection()->getId() == id)
		{
			player = m_lobbyPlayers->at(i);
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

std::shared_ptr<Spectator> Lobby::getSpectator(ClientId id) const
{
	std::shared_ptr<Spectator> spectator;
	m_spectatorMutex->lock();
	for (int i = 0; i < m_spectators->size(); i++)
	{
		if (m_spectators->at(i)->getClient()->getConnection()->getId() == id)
		{
			spectator = m_spectators->at(i);
		}
	}
	m_spectatorMutex->unlock();

	return spectator;
}

std::shared_ptr<GameClientConnection> Lobby::getClient(ClientId id) const
{
	std::shared_ptr<Player> player = getPlayer(id);
	if (player.get())
		return player->getClient();

	std::shared_ptr<Spectator> spectator = getSpectator(id);
	if (spectator.get())
		return spectator->getClient();

	printf("(Lobby::getClient) Warning: didnt find id\n");
	return std::shared_ptr<GameClientConnection>();
}

int Lobby::getID() const
{
	return m_id;
}

uint32_t Lobby::getSeed() const
{
	return m_lobbySettings.seed;
}

size_t Lobby::getNrOfPlayers() const
{
	return m_lobbyPlayers->size();
}

size_t Lobby::getNrOfSpectators() const
{
	return m_spectators->size();
}

const NetShared::LobbySettings& Lobby::getSettings() const
{
	return m_lobbySettings;
}

std::wstring Lobby::getName() const
{
	return m_lobbyName;
}

bool Lobby::isPrivate() const
{
	return m_isPrivate;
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
	if (player.get()) {
		std::chrono::duration<double, std::milli> pingTime = now - player->getPingSendTime();
		player->setPing(pingTime.count());
	}
}

bool Lobby::joinable()
{
	bool joinable = false;
	if (m_inLobby && !m_inGame && m_lobbyPlayers->size() < m_lobbySettings.playerCapacity)
	{
		joinable = true;
	}
	return joinable;
}

bool Lobby::isFull() const
{
	return m_lobbyPlayers->size() >= m_lobbySettings.playerCapacity;
}
