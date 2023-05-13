#include "pch.h"
#include "Server.h"
#include "Profiler.h"

Server::Server()
{
	m_alive = true;

	sf::Socket::Status listeningStatus = m_receiverListenSocket.listen(SERVER_PORT);
	if (listeningStatus != sf::Socket::Done)
	{
		std::cout << "error listening: " << listeningStatus << std::endl;
		m_alive = false;
	}
	listeningStatus = m_senderListenSocket.listen(SERVER_PORT + 1);
	if (listeningStatus != sf::Socket::Done)
	{
		std::cout << "error listening: " << listeningStatus << std::endl;
		m_alive = false;
	}

	m_receiverListenSocket.setBlocking(false);
	//m_senderListenSocket.setBlocking(false);

	m_udpSocket = std::make_shared<sf::UdpSocket>();
	m_udpSocket->setBlocking(true);
	m_udpSocket->bind(SERVER_PORT);

	m_udpSelector.add(*m_udpSocket);

	createLobby();
}

Server::~Server()
{
	m_alive = false;

	m_udpSelector.clear();

	ThreadPool::getInstance()->WaitForAll();
	m_udpThread->join();
	m_udpThread.reset();
	while (m_clients.size() > 0)
	{
		removeClient(m_clients.at(0)->getId());
	}
	m_receiverListenSocket.close();
	m_senderListenSocket.close();
	m_udpSocket->unbind();
}

void Server::handlePackageDeque()
{
	size_t nrOfPackages = m_receivedMessages.size();
	for (size_t i = 0; i < nrOfPackages; i++)
	{
		//We know that all messages here are for the server
		handlePackage(m_receivedMessages.front());

		m_receiveMutex.lock();
		m_receivedMessages.pop_front();
		m_receiveMutex.unlock();
	}
}

void Server::handlePackage(ClientToServer::CSM csm)
{
	ClientToServer::packageType type;

	if (csm.packet >> type)
	{
		if (type == ClientToServer::packageType::JoinLobby)
		{
			int id;
			csm.packet >> id;

			std::cout << "Request from client: " << csm.header.clientId << " to join lobby " << id << std::endl;
			std::shared_ptr<GameClientConnection> clientPtr = getClient(csm.header.clientId);

			if (clientPtr != nullptr)
			{
				std::cout << "Sending client " << csm.header.clientId << " to lobby " << id << std::endl;
				joinLobby(clientPtr, id);
			}
			else
			{
				std::cout << "Error finding client in handlePackage" << std::endl;
			}
		}
		else if (type == ClientToServer::packageType::JoinAsSpectator)
		{
			int id;
			csm.packet >> id;

			std::cout << "Request from client: " << csm.header.clientId << " to spectate lobby " << id << std::endl;
			std::shared_ptr<GameClientConnection> clientPtr = getClient(csm.header.clientId);

			if (clientPtr != nullptr)
			{
				spectateLobby(clientPtr, id);
			}
			else
			{
				std::cout << "Error finding client in handlePackage" << std::endl;
			}
		}
		else if (type == ClientToServer::packageType::CreateLobby) {
			int clientId;
			NetShared::LobbyCreationInfo lobbyCreationInfo;
			csm.packet >> clientId;
			csm.packet >> lobbyCreationInfo;
			std::cout << "Request from client: " << csm.header.clientId << " to create a lobby" << std::endl;
			int lobbyId = createLobby(lobbyCreationInfo);
			if (lobbyId != -1) {
				std::shared_ptr<GameClientConnection> clientPtr = getClient(clientId);
				if (clientPtr.get() != nullptr) {
					std::cout << "Sending client " << csm.header.clientId << " to lobby " << lobbyId << std::endl;
					joinLobby(clientPtr, lobbyId);
				}
			}
		}
		else if (type == ClientToServer::packageType::CreateGroup) {
			std::shared_ptr<GameClientConnection> client = getClient(csm.header.clientId);
			std::cout << "Request from client: " << csm.header.clientId << " to create a group" << std::endl;
			GroupId gid = createGroup(client);
			if (gid != -1) {
				std::cout << "Sending client " << csm.header.clientId << " to group " << (int)gid << std::endl;
			}
		}
		else if (type == ClientToServer::packageType::JoinGroup) {
			GroupId gid;
			csm.packet >> gid;
			std::cout << "Request from client: " << csm.header.clientId << " to join group " << gid << std::endl;
			std::shared_ptr<GameClientConnection> client = getClient(csm.header.clientId);
			if (joinGroup(gid, client)) {
				std::cout << "Sending client " << csm.header.clientId << " to group " << (int)gid << std::endl;
			}
		}
		else if (type == ClientToServer::packageType::LeaveGroup) {
			GroupId gid;
			csm.packet >> gid;
			std::shared_ptr<GameClientConnection> client = getClient(csm.header.clientId);
			std::cout << "Request from client: " << csm.header.clientId << " to leave group " << gid << std::endl;
			if (removeClientFromGroup(gid, client, NetShared::LeaveGroupCause::Voluntary)) {
				std::cout << "Client: " << csm.header.clientId << " left group " << gid << std::endl;
			}
			else {
				std::cout << "Error: Failed to remove client " << csm.header.clientId << " from group " << gid << std::endl;
			}
		}
		else if (type == ClientToServer::packageType::SetName)
		{
			std::string name;
			csm.packet >> name;
			std::cout << "Request to change name from client: " << csm.header.clientId << ". New name: " << name << std::endl;
			getClient(csm.header.clientId)->setName(name);
		}
		else if (type == ClientToServer::packageType::GetLobbyList)
		{
			sf::Packet packet;
			packet << ServerToClient::packageType::LobbyList;

			std::vector<NetShared::LobbyInfo> vec;

			for (int i = 0; i < m_lobbys.size(); i++)
			{
				std::shared_ptr<Lobby> lobby = m_lobbys.at(i);
				NetShared::LobbyInfo temp;
				temp.id = lobby->getID();
				temp.name = lobby->getName();
				temp.nrOfPlayers = (int)lobby->getNrOfPlayers();
				temp.nrOfMaxPlayers = lobby->getSettings().playerCapacity;
				temp.nrOfSpectators = (int)lobby->getNrOfSpectators();
				temp.inLobby = lobby->inLobby();
				temp.lockedSettings = lobby->getSettings().lockedSettings;
				temp.gamemode = (lobby->getSettings().teams ? GameModeType::Teams : GameModeType::FreeForAll);

				vec.push_back(temp);
			}

			packet << vec;

			std::shared_ptr<GameClientConnection> client = getClient(csm.header.clientId);
			if (client != nullptr)
			{
				client->sendPacket(packet);
			}
		}
		else
		{
			std::cout << "Unhandled package!\n";
		}
	}
}

int Server::createLobby(NetShared::LobbyCreationInfo lobbyCreationInfo)
{
	int id = -1;
	//Find the lowest lobbyID we can use
	for (int iterId = 0; iterId < 128; iterId++)
	{
		bool exists = false;
		for (int iterLobby = 0; iterLobby < m_lobbys.size(); iterLobby++)
		{
			if (m_lobbys.at(iterLobby)->getID() == iterId)
			{
				exists = true;
			}
		}
		if (!exists)
		{
			id = iterId;
			break;
		}
	}

	if (id != -1)
	{
		lobbyCreationInfo.name;
		bool teams = (lobbyCreationInfo.gamemode == GameModeType::Teams);
		std::shared_ptr<Lobby> lobby(new Lobby(
			lobbyCreationInfo.name,
			(int)lobbyCreationInfo.playerCapacity,
			!lobbyCreationInfo.isCustom,
			teams,
			lobbyCreationInfo.isPrivate,
			id,
			m_udpSocket)
		);
		m_lobbys.push_back(lobby);
	}
	return id;
}

bool Server::removeLobby(int id)
{
	bool result = false;
	size_t nrOfLobbies = m_lobbys.size();

	for (int i = 0; i < nrOfLobbies; i++)
	{
		if (m_lobbys.at(i)->getID() == id)
		{
			m_lobbys.erase(m_lobbys.begin() + i);
			result = true;
			break;
		}
	}

	return result;
}

void Server::joinLobby(std::shared_ptr<GameClientConnection> client, int lobbyId)
{
	//Find the lobby
	size_t iLobby = -1;
	for (size_t i = 0; i < m_lobbys.size(); i++)
	{
		if (m_lobbys.at(i)->getID() == lobbyId)
		{
			iLobby = i;
			break;
		}
	}
	if (iLobby != -1) {
		std::shared_ptr<Lobby> lobby = m_lobbys.at(iLobby);
		if (lobby->isFull()) {
			// join as spectator
			//Transfer ownership of pointer
			lobby->addSpectator(client);

			//Output info
			std::cout << client->getName() << " (" << client->getId() << ") " << "has been transfered to lobby " << lobbyId << " as spectator" << std::endl;

			sf::Packet packet;
			packet << ServerToClient::packageType::LobbyId;
			packet << lobbyId;
			packet << (int)ClientPlayerType::Spectator;
			getClient(client->getId())->sendPacket(packet);
		}
		else {
			// join as player
			//Transfer ownership of pointer
			lobby->addPlayer(client);

			//Output info
			std::cout << client->getName() << " (" << client->getId() << ") " << "has been transfered to lobby " << lobbyId << std::endl;

			sf::Packet packet;
			packet << ServerToClient::packageType::LobbyId;
			packet << lobbyId;
			packet << (int)ClientPlayerType::Player;
			getClient(client->getId())->sendPacket(packet);
		}
	}
}

void Server::spectateLobby(std::shared_ptr<GameClientConnection> client, int lobbyId)
{
	//Find the lobby
	size_t iLobby = -1;
	for (size_t i = 0; i < m_lobbys.size(); i++)
	{
		if (m_lobbys.at(i)->getID() == lobbyId)
		{
			//Transfer ownership of pointer
			m_lobbys.at(i)->addSpectator(client);

			//Output info
			std::cout << client->getName() << " (" << client->getId() << ") " << "has started spectating lobby " << lobbyId << std::endl;

			sf::Packet packet;
			packet << ServerToClient::packageType::SpectateLobby;
			packet << lobbyId;
			packet << m_lobbys.at(i)->getLobbySettings();
			getClient(client->getId())->sendPacket(packet);
			break;
		}
	}
}

std::shared_ptr<ClientGroup> Server::getGroup(GroupId gid) const
{
	for (size_t i = 0; i < m_clientGroups.size(); i++)
	{
		if (m_clientGroups[i]->getId() == gid) {
			return m_clientGroups[i];
		}
	}
	return std::shared_ptr<ClientGroup>();
}

GroupId Server::newGroupId() const
{
	int range = 10000;
	if ((int)m_clientGroups.size() >= range)
		return -1; // max groups reached, return invalid groupId

	int id = rand() % range; // generate random number
	// increment id until not found
	bool safeId = false;
	while (!safeId)
	{
		std::shared_ptr<ClientGroup> group = getGroup(id);
		if (group.get() == nullptr)
			safeId = true; // didnt find id in existing groups. Considered safe group id.
	}
	return id;
}

GroupId Server::createGroup(std::shared_ptr<GameClientConnection> client)
{
	GroupId gid = newGroupId();
	if (gid != -1) {
		m_clientGroups.push_back(std::make_shared<ClientGroup>(gid, client));
		joinGroup(gid, client);
	}
	return gid;
}

bool Server::joinGroup(GroupId gid, std::shared_ptr<GameClientConnection> client)
{
	std::shared_ptr<ClientGroup> group = getGroup(gid);
	if (group.get()) {
		// add to list if not host (host already added)
		if (group->getHost() != client)
			group->addClient(client);
		// send group info to members
		group->notifyMembersOfInfo();
		return true;
	}
	return false;
}

bool Server::removeGroup(GroupId gid)
{
	for (size_t i = 0; i < m_clientGroups.size(); i++)
	{
		if (m_clientGroups[i]->getId() == gid) {
			// force members to leave
			m_clientGroups[i]->kickAllMembers();
			// erase group
			m_clientGroups.erase(m_clientGroups.begin() + i);
			return true;
		}
	}
	return false;
}

bool Server::removeClient(int idToRemove)
{
	std::shared_ptr<GameClientConnection> client = getClient(idToRemove);
	bool removed = false;

	for (size_t j = 0; j < m_lobbys.size(); j++)
	{
		if (m_lobbys.at(j)->removePlayer(idToRemove))
			std::cout << "Player " << idToRemove << " removed!" << std::endl;
		else if (m_lobbys.at(j)->removeSpectator(idToRemove))
			std::cout << "Spectator " << idToRemove << " removed!" << std::endl;
	}

	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients.at(i)->getId() == idToRemove)
		{
			std::shared_ptr<GameClientConnection> client = m_clients.at(i);
			client->disconnect();
			client.reset();
			m_clients.erase(m_clients.begin() + i);
			removed = true;
			std::cout << "Client " << idToRemove << " removed!" << std::endl;
			break;
		}
	}

	for (size_t i = 0; i < m_clientGroups.size(); i++)
		removeClientFromGroup(m_clientGroups[i]->getId(), client, NetShared::LeaveGroupCause::ServerKicked);

	return removed;
}

bool Server::removeClientFromGroup(GroupId gid, std::shared_ptr<GameClientConnection> client, NetShared::LeaveGroupCause leaveCause)
{
	std::shared_ptr<ClientGroup> group = getGroup(gid);
	if (group.get() != nullptr) {
		if (group->removeClient(client)) {
			// notify members
			group->notifyMembersOfInfo();
			
			// force member to leave
			sf::Packet packet;
			packet << ServerToClient::packageType::LeaveGroup;
			packet << (uint8_t)leaveCause;
			client->sendPacket(packet);

			// remove if group is empty
			if (group->isEmpty()) {
				if (removeGroup(gid)) {
					std::cout << "Group " << gid << " was removed due to becoming empty!" << std::endl;
				}
			}
			return true;
		}
	}
	return false;
}

std::shared_ptr<GameClientConnection> Server::getClient(int clientId)
{
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients.at(i)->getId() == clientId)
		{
			return m_clients.at(i);
		}
	}
	return nullptr;
}

uint8_t Server::getClientVectorIndex(std::shared_ptr<GameClientConnection> client) const
{
	for (uint8_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients.at(i)->getId() == client->getId())
		{
			return i;
		}
	}
	return NULL;
}

void Server::run()
{
	//Accept an incoming client if any
	Profiler::start("acceptClient");
	acceptClient();
	Profiler::stop();

	//Handle all packages received so far
	Profiler::start("handlePackages");
	handlePackageDeque();
	Profiler::stop();

	Profiler::start("lobby->run");
	//Run updates for the lobbies, should be one thread per lobby
	for (size_t i = 0; i < m_lobbys.size(); i++)
	{
		m_lobbys.at(i)->run();
	}
	Profiler::stop();

	Profiler::start("clearing disconnected clients");
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (!m_clients.at(i)->isConnected())
			removeClient(m_clients.at(i)->getId());
	}
	Profiler::stop();

	Profiler::start("imguiProperties");
	imguiProperties();
	Profiler::stop();

	//Start UDP thread
	if (!m_udpThreadStarted)
	{
		m_udpThread = std::make_shared<std::thread>(&Server::receiveUdpMessage, this);
		m_udpThreadStarted = true;
	}
}

void Server::imguiProperties()
{
	std::string lobbyName;
	std::string lobbyInfo;
	if (ImGui::Begin("Lobbies"/*, NULL, ImGuiWindowFlags_None*/))
	{
		for (size_t i = 0; i < m_lobbys.size(); i++)
		{
			lobbyName = "Lobby: " + std::to_string(m_lobbys.at(i)->getID());
			if (ImGui::Button("Kill"))
			{
				m_lobbys.at(i)->endGame();
			}
			ImGui::BulletText(lobbyName.c_str());
			lobbyInfo = "Players: " + std::to_string(m_lobbys.at(i)->getNrOfPlayers());
			if (!m_lobbys.at(i)->inLobby())
				lobbyInfo.append(" - In Game");
			else
				lobbyInfo.append(" - In Lobby");

			ImGui::Indent(15.0f);
			ImGui::BulletText(lobbyInfo.c_str());
			int nrShards = 0;
			for (int j = 0; j < m_lobbys.at(i)->getNrOfPlayers(); j++)
			{
				nrShards += (int)m_lobbys.at(i)->m_lobbyPlayers->at(j)->m_mineralShards.size();
			}
			std::string temp = "m_mineralShards: " + std::to_string(nrShards);
			ImGui::BulletText(temp.c_str());
			int nrBombs = 0;
			for (int j = 0; j < m_lobbys.at(i)->getNrOfPlayers(); j++)
			{
				nrBombs += (int)m_lobbys.at(i)->m_lobbyPlayers->at(j)->getBombs()->size();
			}
			temp = "m_bombs: " + std::to_string(nrBombs);
			ImGui::BulletText(temp.c_str());
			temp = "m_powerUpEventQueue: " + std::to_string(m_lobbys.at(i)->m_powerUpEventQueue.size());
			ImGui::BulletText(temp.c_str());
			temp = "m_powerUpBoxEventQueue: " + std::to_string(m_lobbys.at(i)->m_powerUpBoxEventQueue.size());
			ImGui::BulletText(temp.c_str());
			//temp = "m_animationQueue: " + std::to_string(m_lobbys.at(i)->m_animationQueue.size());
			//ImGui::BulletText(temp.c_str());
			temp = "m_dropQueue: " + std::to_string(m_lobbys.at(i)->m_dropQueue.size());
			ImGui::BulletText(temp.c_str());
			temp = "m_mineralDrops: " + std::to_string(m_lobbys.at(i)->m_mineralDrops.size());
			ImGui::BulletText(temp.c_str());
			temp = "m_killfeedQueue: " + std::to_string(m_lobbys.at(i)->m_killfeedQueue.size());
			ImGui::BulletText(temp.c_str());
			temp = "m_explosionQueue: " + std::to_string(m_lobbys.at(i)->m_explosionQueue.size());
			ImGui::BulletText(temp.c_str());
			if (ImGui::Button("Kill"))
			{
				m_lobbys.at(i)->endGame();
			}
			ImGui::Unindent(15.0f);
		}
		if (ImGui::Button("Create new lobby"))
		{
			createLobby();
		}
	}
	ImGui::End();
}

void Server::acceptClient()
{
	ThreadPool::getInstance()->queue([this]
		{
			if (m_newClientMutex.try_lock())//Only one thread should accept new clients at a time
			{

				std::shared_ptr<sf::TcpSocket> receiverSocket = std::make_shared<sf::TcpSocket>();
				std::shared_ptr<sf::TcpSocket> senderSocket = std::make_shared<sf::TcpSocket>();
				sf::Socket::Status acceptingStatus = m_receiverListenSocket.accept(*receiverSocket);
				sf::Socket::Status acceptingSenderStatus = sf::Socket::Status::NotReady;
				bool succeeded = false;
				std::shared_ptr<GameClientConnection> client = std::make_shared<GameClientConnection>();

				sf::Packet packet;
				switch (acceptingStatus)
				{
				case sf::Socket::Done:
					//Receiver connected
					acceptingSenderStatus = m_senderListenSocket.accept(*senderSocket);

					switch (acceptingSenderStatus)
					{
					case sf::Socket::Done:
						//Both connected, connection approved
						client->connect(createNewClientID(), senderSocket, receiverSocket);

						//Add the client to our list of clients
						m_clients.push_back(client);

						//Send the new id to the client
						packet << ServerToClient::packageType::ClientId;
						packet << client->getId();
						client->getSenderSocket()->send(packet); //New connection, doesnt need the multithreaded sending version

						//Output
						std::cout << client->getName() << "(" << client->getId() << ")" << " connected to server" << std::endl;

						activateClientThread(client);
						break;
					default:
#if DEV_MODE
						std::cout << "Error connecting with client at second socket. Error code " << acceptingSenderStatus << std::endl;
#endif
						receiverSocket->disconnect();
						senderSocket->disconnect();
						break;
					}

					break;
				case sf::Socket::NotReady:
					//No connection, do nothing
					break;
				default:
#if DEV_MODE
					std::cout << "Error connecting with client at first socket. Error code " << acceptingStatus << std::endl;
#endif
					receiverSocket->disconnect();
					break;
				}
				m_newClientMutex.unlock();
			}
		});
}

void Server::receiveMessage(std::shared_ptr<GameClientConnection> client)
{
#if DEV_MODE
	std::cout << "Thread(" << std::hex << std::this_thread::get_id() << std::dec << ") receiving for clientId " << client->getId() << std::endl;
#endif
	while (client->isConnected())
	{
		//Receive the packet
		sf::Packet incomingPacket;

		//ClientToServerMessage csm;
		ClientToServer::CSM csm;

		sf::Socket::Status status = client->receivePacket(incomingPacket);

		switch (status)
		{
		case sf::Socket::Done:
			incomingPacket >> csm.header;
			csm.packet = incomingPacket;

			if (csm.header.lobbyId == UINT8_MAX)
			{
				m_receiveMutex.lock();
				m_receivedMessages.push_back(csm); //Should be atomic and be support during MT
				m_receiveMutex.unlock();
			}
			else
			{
				for (size_t i = 0; i < m_lobbys.size(); i++)
				{
					if (m_lobbys.at(i)->getID() == csm.header.lobbyId)
					{
						m_lobbys.at(i)->pushBackPacket(csm);
						break;
					}
				}
			}
			break;
		case sf::Socket::NotReady:
			//std::cout << "Error receiving packet from " << client->clientId << "not ready" << std::endl;
			break;
		case sf::Socket::Partial:
			std::cout << "Error receiving packet from " << client->getId() << "Partial" << std::endl;
			break;
		case sf::Socket::Disconnected:
			std::cout << "Client " << client->getId() << " disconnected while receiving messages" << std::endl;
			client->disableConnection();
			break;
		case sf::Socket::Error:
			std::cout << "Error receiving packet from " << client->getId() << "Error" << std::endl;
			break;
		default:
			std::cout << "Error receiving packet from " << client->getId() << "Unhandled" << std::endl;
			break;
		}
	}
}

int Server::createNewClientID()
{
	int clientID = 0;
	bool found = true;
	while (found)
	{
		found = false;
		clientID++;
		for (size_t i = 0; i < m_clients.size(); i++)
		{
			if (m_clients.at(i)->getId() == clientID)
			{
				found = true;
				break;
			}

		}
	}
	return clientID;
}

void Server::receiveUdpMessage()
{
	while (m_alive)
	{
		if (m_udpSelector.wait(sf::seconds(0.1f)))
		{
			//Varibles used for receiving packet
			sf::Packet incomingPacket;
			ClientInformation clientInfo;
			sf::IpAddress sender;
			unsigned short port;

			//Receive packet. Sender and port are IP and port from packet source
			sf::Socket::Status status = m_udpSocket->receive(incomingPacket, sender, port);

			switch (status)
			{
			case sf::Socket::Done:
				incomingPacket >> clientInfo;

				if (clientInfo.lobbyIndex != UINT8_MAX)
				{
					for (size_t i = 0; i < m_lobbys.size(); i++)
					{
						if (m_lobbys.at(i)->getID() == clientInfo.lobbyIndex)
						{
							std::shared_ptr<Player> player = m_lobbys.at(i)->getPlayer(clientInfo.clientId);
							if (player.get()) {
								player->setPos(clientInfo.position);
								player->setRot(clientInfo.rotation);
								player->getClient()->setIpAndPort(sender, port);
								player->startGrapple(clientInfo.gd.startGrapple, clientInfo.gd.grapplePos, clientInfo.gd.grappleDir);
								player->stopGrapple(clientInfo.gd.stopGrapple);
							}

							std::shared_ptr<Spectator> spectator = m_lobbys.at(i)->getSpectator(clientInfo.clientId);
							if (spectator.get()) {
								spectator->getClient()->setIpAndPort(sender, port);
							}
							break;
						}
					}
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
}

//void Server::sendMessageForThread(std::shared_ptr<ServerClient> client)
//{
//#if DEV_MODE
//	std::cout << "Thread(" << std::hex << std::this_thread::get_id() << std::dec << ") sending clientId " << client->clientId << std::endl;
//#endif
//	Timer loopTimer;
//	while (*client->cThreadAlive)
//	{
//
//		while (client->cConnected && client->cOutGoingQueue->size() > 0)
//		{
//
//			sf::Socket::Status status = client->cSenderSocket->send(client->cOutGoingQueue->front());
//
//			switch (status)
//			{
//			case sf::Socket::Done:
//				client->cOutGoingMutex->lock();
//				client->cOutGoingQueue->pop();
//				client->cOutGoingMutex->unlock();
//				break;
//			case sf::Socket::NotReady:
//				break;
//			case sf::Socket::Partial:
//				while (status == sf::Socket::Partial)
//				{
//					status = client->cSenderSocket->send(client->cOutGoingQueue->front());
//				}
//				switch (status)
//				{
//				case sf::Socket::Done:
//					client->cOutGoingMutex->lock();
//					client->cOutGoingQueue->pop();
//					client->cOutGoingMutex->unlock();
//					break;
//				case sf::Socket::NotReady:
//					break;
//				case sf::Socket::Disconnected:
//					std::cout << "Client " << client->clientId << " disconnected while sending messages" << std::endl;
//					client->cConnected = false;
//					break;
//				case sf::Socket::Error:
//					break;
//				default:
//					break;
//				}
//				break;
//			case sf::Socket::Disconnected:
//				std::cout << "Client " << client->clientId << " disconnected while sending messages" << std::endl;
//				client->cConnected = false;
//				break;
//			case sf::Socket::Error:
//				break;
//			default:
//				break;
//			}
//		}
//		{
//			//Lock that unlocks when falling out of scope (Might be super heavy to run)
//			std::unique_lock<std::mutex> lock(client->cWorkMutex);
//			client->cFence->wait(lock, [client] {return client->cOutGoingQueue->size() > 0 || !*client->cThreadAlive; });
//		}
//	}
//}

void Server::activateClientThread(std::shared_ptr<GameClientConnection> client)
{
	//client->m_selector.add(*client->cReceiverSocket);
	client->setReceiverThread(std::make_shared<std::thread>(&Server::receiveMessage, this, client));

	client->startSenderThread();

	//client->m_selector.add(*client->cSenderSocket);
	//client->cSenderThread = std::make_shared<std::thread>(&Server::sendMessageForThread, this, client);
}

bool Server::isAlive() const
{
	return m_alive;
}