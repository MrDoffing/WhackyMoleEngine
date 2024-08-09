#include "pch.h"
#include "GameServer.h"
#include "Profiler.h"
#include "ErrorLogger.h"
#include "GameplayEvents.h"

GameServer::GameServer()
{
	m_netIdGen.initialize(m_netIdSys.allocRangeId());
}

GameServer::~GameServer()
{
	m_netIdSys.freeRangeId(m_netIdGen.getNetworkRangeId());
}

ClientID GameServer::getClientId() const
{
	return m_clientId;
}

NetworkIdGenerator& GameServer::getNetworkIdGenerator()
{
	return m_netIdGen;
}

void GameServer::loadedGame()
{
	m_hostLoadedGame = true;
}

const std::vector<std::shared_ptr<GameClientConnection>>& GameServer::getClients() const
{
	return m_clients;
}

std::shared_ptr<GameClientConnection> GameServer::getClient(ClientID clientId)
{
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients.at(i)->getConnection()->getClientId() == clientId)
		{
			return m_clients.at(i);
		}
	}
	return nullptr;
}

std::shared_ptr<GameClientConnection> GameServer::getClient(CSteamID steamId)
{
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients.at(i)->getConnection()->getSteamId() == steamId)
		{
			return m_clients.at(i);
		}
	}
	return nullptr;
}

void GameServer::update(double dt)
{
	Profiler::start("Update Network");
	ServerManagerP2P::update(dt);
	Profiler::stop();

	if (!m_matchStarted) {
		bool allLoaded = m_hostLoadedGame;
		for (auto& gameClient : m_clients)
		{
			if (gameClient->hasLoadedGame())
				allLoaded = false;
		}
		if (allLoaded) {
			// sync players
			for (auto& client : m_clients)
				client->getConnection()->send((int)ServerToClient::Message::StartMatch);
			// start match
			m_matchStarted = true;
			StartMatchEvent event;
			event.dispatch();
		}
	}

	imguiProperties();
}

void GameServer::imguiProperties()
{
	//if (ImGui::Begin("Lobbies"))
	//{

	//}
	//ImGui::End();
}

void GameServer::onConnect(std::shared_ptr<ClientConnection> client)
{
	std::shared_ptr<GameClientConnection> gameClient = std::make_shared<GameClientConnection>(client);
	m_clients.push_back(gameClient);

	{ // alloc network range id
		NetworkRangeID netRangeId = m_netIdSys.allocRangeId();
		gameClient->setNetworkRangeId(netRangeId);
		std::cout << "Client: " << gameClient->getClientId() << " Network Range Id: " << netRangeId << std::endl;
		// send message
		DataStream data;
		data << ServerToClient::Message::AllocNetworkRangeId << netRangeId;
		gameClient->getConnection()->send(data);
	}
}

void GameServer::onDisconnect(std::shared_ptr<ClientConnection> client)
{
	ClientID idToRemove = client->getClientId();
	std::shared_ptr<GameClientConnection> gameClient = getClient(idToRemove);

	if (gameClient.get() == nullptr) {
		std::cout << "(GameServer::onDisconnect) Tried disconnecting non-existing game client!" << std::endl;
		return;
	}

	// free network range id
	m_netIdSys.freeRangeId(gameClient->getNetworkRangeId());

	// remove from client list
	bool removed = false;
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients.at(i).get() == gameClient.get())
		{
			m_clients.at(i).reset();
			m_clients.erase(m_clients.begin() + i);
			removed = true;
			std::cout << "Client " << idToRemove << " removed from server!" << std::endl;
			break;
		}
	}
}

void GameServer::onMessage(const std::shared_ptr<ClientConnection>& clientConnection, int id, DataStream receivedPacket)
{
	ErrorLogger::log("(GameServer::onMessage) Received Message: " + std::to_string(id));
	ClientToServer::Message msgType = static_cast<ClientToServer::Message>(id);
	std::shared_ptr<GameClientConnection> gameClient = getClient(clientConnection->getSteamId());
	switch (msgType)
	{
	case ClientToServer::Message::LoadedGame: {
		if (gameClient)
			gameClient->setLoadedGame(true);
		break;
	}
	default:
		break;
	}

}
