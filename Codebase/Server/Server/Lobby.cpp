#include "pch.h"
#include "Lobby.h"
#include "Server.h"
#include "Profiler.h"

Lobby::Lobby(std::string name, int id, std::shared_ptr<sf::UdpSocket> udpSocket)
{
	//Players and game
	m_lobbyPlayers = std::make_shared<std::vector<std::shared_ptr<Player>>>();
	m_game = std::make_shared<Game>(m_lobbyPlayers);

	//Call these functions somewhere else in the future
	m_game->setWinCondition(500);
	m_game->setTimeLimit(600);
	m_game->startGame();

	//Lobby info
	m_lobbyName = name;
	m_id = id;

	m_udpSocket = udpSocket;

	//Timer
	m_nextTick = m_timer.getTimePassed();
	m_ticktime = 1.0 / SERVER_TICK_RATE;
}

Lobby::~Lobby()
{

}

void Lobby::handlePackages()
{
	//size_t nrOfPackages = m_packets.size(); //Because we dont want to dynamically increase the length of the loop when new packages come in
	while (m_packets.size() > 0)
	{
		sf::Packet packet;
		packet = m_packets.front();

		ClientToServer::packageType type;

		while (packet >> type)
		{
			if (type == ClientToServer::packageType::Chat)
			{
				std::cout << "CHAT";
				std::string chatMsg;
				packet >> chatMsg;
			}
			else if (type == ClientToServer::packageType::Bomb)
			{
				ClientToServer::PlayerBomb bomb;
				packet >> bomb;
			}
			else if (type == ClientToServer::packageType::Damage)
			{
				ClientToServer::PlayerDamage damage;
				packet >> damage;
			}
			else if (type == ClientToServer::packageType::Deposit)
			{
				int playerId;
				packet >> playerId;
			}
			else if (type == ClientToServer::packageType::Dig)
			{
				bool dig;
				packet >> dig;
			}
			else if (type == ClientToServer::packageType::Drop)
			{
				ClientToServer::PlayerDrop drop;
				packet >> drop;
			}
			else if (type == ClientToServer::packageType::ExplosionEvent)
			{
				
				ClientToServer::Explosion exp;
				packet >> exp;
				/*
				ExplosionData ed;
				ed.pos = exp.position;
				ed.radius = exp.radius;
				ed.explosionId = exp.explosionId;
				m_explosionQueue.push_back(ed);
				*/
			}
			else if (type == ClientToServer::packageType::Mineral)
			{
				ClientToServer::MineralDamage mineral;
				packet >> mineral;
			}
			else if (type == ClientToServer::packageType::Ping)
			{
				float time;
				packet >> time;
			}
			else if (type == ClientToServer::packageType::LeaveLobby)
			{

			}
			else if (type == ClientToServer::packageType::Loaded)
			{

			}
			else if (type == ClientToServer::packageType::Score)
			{
				int score;
				packet >> score;
			}
			else if (type == ClientToServer::packageType::SetColor)
			{
				float3 color;
				packet >> color;
			}
			else if (type == ClientToServer::packageType::SetName)
			{
				std::string name;
				packet >> name;
			}
		}

		if (m_packets.size() > 0)
		{
			m_receiverMutex.lock();
			m_packets.pop_front();
			m_receiverMutex.unlock();
		}

		/*
		std::shared_ptr<Player> player = getPlayer(csm.clientId);


		//Check for change in terrain
		if (csm.ed.size() > 0)
		{
			for (int i = 0; i < csm.ed.size(); i++)
			{
				ExplosionData ed;
				ed.pos = csm.ed.at(i).pos;
				ed.radius = csm.ed.at(i).radius;
				ed.explosionId = csm.ed.at(i).explosionId;
				m_explosionQueue.push_back(ed);
			}
		}

		m_game->distributeDamage(csm.playerDamage);
		player->addScoreToInventory(csm.scoreChange);
		if (csm.despositToBank)
			player->addScoreToBank();
		player->setDig(csm.dig);
		player->startGrapple(csm.gd.startGrapple, csm.gd.grapplePos, csm.gd.grappleDir);
		player->stopGrapple(csm.gd.stopGrapple);

		player->handleBombs(csm.bd);

		for (int i = 0; i < csm.de.size(); i++)
		{
			if (csm.de.at(i).active)
			{
				if (!csm.de.at(i).remove)
				{
					m_game->createDrop(csm.de.at(i));
				}
				else
				{
					m_game->removeDrop(csm.de.at(i));
				}

				m_dropQueue.push_back(csm.de.at(i));
			}
		}


		for (int i = 0; i < csm.mineralDamage.size(); i++)
		{
			//Not used for now. Might be useful if we want to save a copy of minerals on server.
			//m_game->damageMineral(csm.mineralDamage.at(i).mineralId, csm.mineralDamage.at(i).dmg);

			MineralDamageEvent mde;
			mde.playerId = csm.mineralDamage.at(i).playerId;
			mde.mineralId = csm.mineralDamage.at(i).mineralId;
			mde.dmg = csm.mineralDamage.at(i).dmg;
			m_mineralEventQueue.push_back(mde);
		}

		//Check for commands in chat window
		if (csm.chatMessage.stringMsg.substr(0, 1) != "/")
		{
			//Check string content
			if (csm.chatMessage.stringMsg != "")
			{
				m_chatMessages.push_back(csm.chatMessage);
			}
		}
		else
		{
			std::string tempStr = csm.chatMessage.stringMsg;
			if (tempStr.substr(0, 8) == "/retPing")
			{
				receivePing(csm.clientId);
			}
			else if (tempStr.substr(0, 8) == "/setName" && tempStr.size() > 8)
			{
				std::cout << "Request to change name from client: " << csm.clientId << ". New name: " << tempStr.substr(9, tempStr.size()) << std::endl;
				player->setName(tempStr.substr(9, tempStr.size()));
			}
			else if (tempStr.substr(0, 9) == "/setColor" && tempStr.size() > 9)
			{
				std::cout << "Request to change color from client: " << csm.clientId << ". New color: " << tempStr.substr(9, tempStr.size()) << std::endl;
				player->setColor(tempStr.substr(10, tempStr.size()));
			}
			else if (tempStr.substr(0, 6) == "/ready")
			{
				//Set ready
				std::cout << "Ready Request from " << csm.clientId << std::endl;
				player->setReadyStatus(true);

				sendString("Seed: " + std::to_string(m_seed), player->getSocket());
			}
			else if (tempStr.substr(0, 8) == "/unready")
			{
				//Set unready
				std::cout << "Unready Request from " << csm.clientId << std::endl;
				player->setReadyStatus(false);
			}
			else if (tempStr.substr(0, 6) == "/leave")
			{
				//Leave game
				std::cout << "Request to leave from " << csm.clientId << std::endl;
				if (!removePlayer(csm.clientId))
				{
					std::cout << "Error removing " << csm.clientId << " from lobby " << m_id << std::endl;
				}
			}
			else if (tempStr.substr(0, 7) == "/loaded")
			{
				//Set loaded
				std::cout << "Player " << player->getName() << " (" << csm.clientId << ") has loaded" << std::endl;
				player->setLoaded(true);
			}
		}
		*/

		

	}
}

void Lobby::updateGameLogic()
{
	//Not a whole lot to do here right now
	m_chatMessages.sort(compareChatMessage);

	if (!m_inLobby)
	{
		if (!m_inGame)
		{
			bool allLoaded = true;
			for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
			{
				if (!m_lobbyPlayers->at(i)->getLoaded())
				{
					allLoaded = false;
					break;
				}
			}
			if (allLoaded)
			{
				m_game->setWinCondition(100);
				m_game->setTimeLimit(600);
				m_game->startGame();
				m_inGame = true;
			}
		}
		if (m_inGame) //Dont else this as both if statements can happen
		{
			if (m_lobbyPlayers->empty())
				m_game->setTimeRemaining(0.0); //Fake game over

			m_game->update();
		}
	}
}

void Lobby::sendSnapShot()
{
	if (m_timer.getTimePassed() > m_nextTick) //<---------------
	{
		m_nextTick += m_ticktime;

		Profiler::start("1");
		//"Create the snapshot"
		std::string chatString;
		size_t nrOfMessages = m_chatMessages.size();
		for (size_t i = 0; i < nrOfMessages; i++)
		{
			chatString.append(m_chatMessages.front().stringMsg);
			chatString.append("\n");
			m_chatMessages.pop_front();
		}
		Profiler::stop();

		Profiler::start("2");
		//Send the snapshot to every player
		sf::Packet packet;
		SnapShot ss;
		ss.chatMessage = chatString;
		ss.gameTimeLimit = m_game->getTimeRemaining();
		Profiler::stop();

		Profiler::start("3");
		ss.explosionData = m_explosionQueue;
		//ss.bombData = m_bombQueue;
		ss.mineralData = m_mineralEventQueue;
		ss.dropEvents = m_dropQueue;
		ss.loaded = m_inGame;
		Profiler::stop();

		Profiler::start("4");
		//Ping clients
		if (m_pingCounter > SERVER_TICK_RATE)
		{
			m_pingCounter = 0;
			ss.ping = true;
			sendPing();
		}
		else
		{
			ss.ping = false;
			m_pingCounter++;
		}
		Profiler::stop();

		Profiler::start("5");
		if (m_game->gameOver())
		{
			//Do stuff here!
			ss.gameOver = true;

			std::vector<ScoreBoardEntry> tempScoreBoard;
			for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
			{
				ScoreBoardEntry tempEntry;
				tempEntry.playerName = m_lobbyPlayers->at(i)->getName();
				tempEntry.bankedScore = m_lobbyPlayers->at(i)->getScoreInBank();
				tempEntry.inventoryScore = m_lobbyPlayers->at(i)->getScoreInInventory();
				tempEntry.id = m_lobbyPlayers->at(i)->getId();
				tempEntry.color = m_lobbyPlayers->at(i)->getColor();
				tempScoreBoard.push_back(tempEntry);
			}
			ss.scoreBoard = tempScoreBoard;

			for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
			{
				m_lobbyPlayers->at(i)->setReadyStatus(false);
				m_lobbyPlayers->at(i)->setLoaded(false);
			}
			m_inLobby = true;
			m_inGame = false;
			m_game->resetGame();
			m_seed = rand();
		}
		Profiler::stop();

		Profiler::start("6");
		if (m_inLobby)
		{
			for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
			{
				ss.readyData.push_back(ReadySet(uint8_t(m_lobbyPlayers->at(i)->getId()), m_lobbyPlayers->at(i)->getReadyStatus(), m_lobbyPlayers->at(i)->getWideName(), m_lobbyPlayers->at(i)->getColor()));
			}
			attemptStartGame();
		}
		Profiler::stop();

		Profiler::start("6");
		//Playerdata over TCP
		for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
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
			pd.dig = m_lobbyPlayers->at(i)->getDig();
			pd.gd = m_lobbyPlayers->at(i)->getGrappleData();
			std::vector<BombData> bd = *m_lobbyPlayers->at(i)->getBombs();
			pd.bd = bd;
			ss.playerData.push_back(pd);
		}
		Profiler::stop();

		Profiler::start("7");
		//Playerdata over UDP
		std::vector<PlayerData> playerData;
		for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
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
			pd.dig = m_lobbyPlayers->at(i)->getDig();
			pd.gd = m_lobbyPlayers->at(i)->getGrappleData();

			std::vector<BombData> bd = *m_lobbyPlayers->at(i)->getBombs();
			pd.bd = bd;


			playerData.push_back(pd);
		}
		sf::Packet udpPacket;
		udpPacket << playerData;
		Profiler::stop();

		Profiler::start("8");
		for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
		{
			m_udpSocket->send(udpPacket, m_lobbyPlayers->at(i)->getIp(), m_lobbyPlayers->at(i)->getPort());
		}
		Profiler::stop();

		Profiler::start("9");
		if (packet << ss)// && chatString.size())
		{
			sf::Socket::Status status;
			for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
			{
				status = m_lobbyPlayers->at(i)->getSocket()->send(packet);


				switch (status)
				{
				case sf::Socket::Done:
					break;
				case sf::Socket::NotReady:
					break;
				case sf::Socket::Partial:
					break;
				case sf::Socket::Disconnected:
					std::cout << "Number of players before removal: " << m_lobbyPlayers->size() << std::endl;
					m_lobbyPlayers->at(i)->getSocket()->disconnect();
					m_lobbyPlayers->erase(m_lobbyPlayers->begin() + i);
					std::cout << "Number of players after removal: " << m_lobbyPlayers->size() << std::endl;
					break;
				case sf::Socket::Error:
					break;
				default:
					break;
				}
			}
			m_explosionQueue.clear();
			m_mineralEventQueue.clear();
			m_dropQueue.clear();
		}
		Profiler::stop();
	}
}

void Lobby::attemptStartGame()
{
	bool allReady = false;

	for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
	{
		allReady = m_lobbyPlayers->at(i)->getReadyStatus();
		if (!allReady) // At least one is not ready
		{
			break;
		}
	}

	if (allReady)
	{
		//Start the match
		m_inLobby = false;
		m_game->startGame();
		for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
		{
			m_lobbyPlayers->at(i)->setReadyStatus(false);
		}
	}
}

bool Lobby::initializeGame()
{
	return false;
}

bool Lobby::restartGame()
{
	return false;
}

bool Lobby::addPlayer(std::shared_ptr<sf::TcpSocket> socket, std::string name, int id)
{
	std::shared_ptr<Player> player(new Player(socket, name, id));

	player->setPingSendTime(std::chrono::steady_clock::now());
	player->setColor(m_colorList[id % 8]);
	m_lobbyPlayers->push_back(player);

	return false;
}

bool Lobby::removePlayer(std::shared_ptr<sf::TcpSocket> socket)
{
	bool result = false;
	size_t nrOfPlayers = m_lobbyPlayers->size();

	for (int i = 0; i < nrOfPlayers; i++)
	{
		if (m_lobbyPlayers->at(i)->getSocket() == socket)
		{
			m_lobbyPlayers->erase(m_lobbyPlayers->begin() + i);
			result = true;
			break;
		}
	}

	return result;
}

bool Lobby::removePlayer(int idToRemove)
{
	bool result = false;
	size_t nrOfPlayers = m_lobbyPlayers->size();

	for (int i = 0; i < nrOfPlayers; i++)
	{
		if (m_lobbyPlayers->at(i)->getId() == idToRemove)
		{
			m_lobbyPlayers->erase(m_lobbyPlayers->begin() + i);
			result = true;
			break;
		}
	}

	return result;
}

void Lobby::receiveMessages()
{
	/*ThreadPool* tp = ThreadPool::getInstance();
	for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
	{
		tp->queue([this, i] {
			sf::Packet packet;
			packet = GetPlayer(i)->recieveMessage();

			m_packets.push_back(packet);
			});
	}*/
}

void Lobby::endGame()
{
	m_game->setTimeRemaining(0.0);
}

void Lobby::pushBackPacket(sf::Packet packet)
{
	m_receiverMutex.lock();
	m_packets.push_back(packet);
	m_receiverMutex.unlock();
}

void Lobby::run()
{
	//Handle packages
	Profiler::start("handlePackages");
	handlePackages();
	Profiler::stop();

	//Update game logic
	Profiler::start("updateGameLogic");
	updateGameLogic();
	Profiler::stop();

	//Update the timer
	m_timer.update();

	//Send snapshot
	Profiler::start("sendSnapShot");
	sendSnapShot();
	Profiler::stop();
}

std::shared_ptr<Player> Lobby::getPlayer(std::shared_ptr<sf::TcpSocket> socket) const
{
	std::shared_ptr<Player> player(new Player());
	size_t nrOfPlayers = m_lobbyPlayers->size();

	for (int i = 0; i < nrOfPlayers; i++)
	{
		if (m_lobbyPlayers->at(i)->getSocket() == socket)
		{
			player = m_lobbyPlayers->at(i);
			break;
		}
	}

	return player;
}

std::shared_ptr<Player> Lobby::getPlayer(int id) const
{
	std::shared_ptr<Player> player(new Player());
	size_t nrOfPlayers = m_lobbyPlayers->size();

	for (int i = 0; i < nrOfPlayers; i++)
	{
		if (m_lobbyPlayers->at(i)->getId() == id)
		{
			player = m_lobbyPlayers->at(i);
			break;
		}
	}

	return player;
}

int Lobby::getID() const
{
	return m_id;
}

uint32_t Lobby::getSeed() const
{
	return m_seed;
}

size_t Lobby::getNrOfPlayers() const
{
	return m_lobbyPlayers->size();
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

void Lobby::sendPing()
{
	for (unsigned int i = 0; i < m_lobbyPlayers->size(); i++)
	{
		//Set time of ping sent
		m_lobbyPlayers->at(i)->setPingSendTime(std::chrono::steady_clock::now());
	}
}

void Lobby::receivePing(int clientId)
{
	//Set time of ping return
	std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

	//Get player who returend ping and set ping time
	std::shared_ptr<Player> player = getPlayer(clientId);
	std::chrono::duration<double, std::milli> pingTime = now - player->getPingSendTime();
	player->setPing(pingTime.count());// / 2.0);

	//Print player ping on server
	//std::cout << "Player " << clientId << " has ping " << player->getPing() << "ms\n";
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
