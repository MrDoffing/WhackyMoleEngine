#include "pch.h"
#include "LobbyListManager.h"
#include "ErrorLogger.h"

void LobbyListManager::listLobbyData(CSteamID lobbyID)
{
	int nData = SteamMatchmaking()->GetLobbyDataCount(lobbyID);
	char key[k_nMaxLobbyKeyLength];
	char value[k_cubChatMetadataMax];
	for (int i = 0; i < nData; ++i)
	{
		bool bSuccess = SteamMatchmaking()->GetLobbyDataByIndex(lobbyID, i, key, k_nMaxLobbyKeyLength, value, k_cubChatMetadataMax);
		if (bSuccess)
		{
			printf("Lobby Data %d, Key: \"%s\" - Value: \"%s\"\n", i, key, value);
		}
	}
}

void LobbyListManager::extractLobbyData(CSteamID lobbyID, std::vector<DataPair>& data) const
{
	int nData = SteamMatchmaking()->GetLobbyDataCount(lobbyID);
	char key[k_nMaxLobbyKeyLength];
	char value[k_cubChatMetadataMax];
	data.reserve(nData);
	for (int i = 0; i < nData; ++i)
	{
		bool bSuccess = SteamMatchmaking()->GetLobbyDataByIndex(lobbyID, i, key, k_nMaxLobbyKeyLength, value, k_cubChatMetadataMax);
		if (bSuccess)
			data.push_back({ std::string(key), std::string(value) });
	}
}

void LobbyListManager::extractLobbyInfo(CSteamID lobbyId, LobbyInfo& lobbyInfo) const
{
	{ // get game server
		uint32 serverIP;
		uint16 serverPort;
		CSteamID serverID;
		if (SteamMatchmaking()->GetLobbyGameServer(lobbyId, &serverIP, &serverPort, &serverID)) {
			if (serverID == k_steamIDNil) {
				ErrorLogger::logWarning("(LobbyListManager::OnLobbyMatchList) Call to GetLobbyGameServer returned empty game server!");
			}
			else {
				lobbyInfo.gameServer = serverID;
			}
		}
		else {
			ErrorLogger::logWarning("(LobbyListManager::OnLobbyMatchList) Failed fetching game server for lobby!");
		}
	}
	{ // get member limit
		lobbyInfo.playerCapacity = SteamMatchmaking()->GetLobbyMemberLimit(lobbyId);
	}
	{ // get member count
		lobbyInfo.playerCount = SteamMatchmaking()->GetNumLobbyMembers(lobbyId);
		//lobbyInfo.members.resize(lobbyInfo.playerCount);
		//for (int i = 0; i < lobbyInfo.playerCount; i++)
		//{
		//	MemberInfo& member = lobbyInfo.members[i];
		//	member.memberId = SteamMatchmaking()->GetLobbyMemberByIndex(lobbyId, i);
		//	SteamFriends()->RequestUserInformation(member.memberId, true);
		//	extractMemberData(member.data);
		//}
	}
	{ // get lobby owner
		lobbyInfo.owner = SteamMatchmaking()->GetLobbyOwner(lobbyId);
	}
	extractLobbyData(lobbyId, lobbyInfo.dataDictionary.data);
}

void LobbyListManager::addFilter_slotsAvailable(int slotsAvailable)
{
	SteamMatchmaking()->AddRequestLobbyListFilterSlotsAvailable(slotsAvailable);
}

void LobbyListManager::addCustomLobbiesSearchFilters()
{
	SteamMatchmaking()->AddRequestLobbyListNumericalFilter("isCustom", true, ELobbyComparison::k_ELobbyComparisonEqual); // only show custom lobbies
}

void LobbyListManager::addQuickmatchSearchFilters(MatchmakingFilterSettings filter)
{
	SteamMatchmaking()->AddRequestLobbyListNumericalFilter("isCustom", false, ELobbyComparison::k_ELobbyComparisonEqual); // ignore custom lobbies
	for (size_t i = 0; i < filter.m_gamemodeFilter.size(); i++)
	{
		bool bit = filter.m_gamemodeFilter[i];
		if (!bit) {
			SteamMatchmaking()->AddRequestLobbyListNumericalFilter("settings.gamemode", static_cast<int>(i), ELobbyComparison::k_ELobbyComparisonNotEqual); // ignore gamemode
		}
	}
}

bool LobbyListManager::isSearchingForLobbies() const
{
	return m_callResultLobbyMatchList.IsActive();
}

const std::vector<LobbyInfo>& LobbyListManager::getLobbies() const
{
	return m_lobbies;
}

void LobbyListManager::findLobbies()
{
	// SteamMatchmaking()->AddRequestLobbyListFilter*() functions would be called here, before RequestLobbyList()

	// always filter on game version
	SteamMatchmaking()->AddRequestLobbyListStringFilter("game_version", GAME_VERSION, ELobbyComparison::k_ELobbyComparisonEqual);

	SteamAPICall_t hSteamAPICall = SteamMatchmaking()->RequestLobbyList();
	m_callResultLobbyMatchList.Set(hSteamAPICall, this, &LobbyListManager::onLobbyMatchList);
}

void LobbyListManager::onLobbyMatchList(LobbyMatchList_t* pLobbyMatchList, bool bIOFailure)
{
	uint64 lobbyCount = pLobbyMatchList->m_nLobbiesMatching;
	m_lobbies.clear(); // reset data
	m_lobbies.resize(lobbyCount);
	for (size_t i = 0; i < lobbyCount; i++)
	{
		CSteamID lobbyId = SteamMatchmaking()->GetLobbyByIndex((int)i);
		extractLobbyInfo(lobbyId, m_lobbies[i]);
	}
}
