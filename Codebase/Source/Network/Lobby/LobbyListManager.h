#pragma once
#include "isteammatchmaking.h"
#include "LobbyCommon.h"

class LobbyListManager
{
private:
	CCallResult< LobbyListManager, LobbyMatchList_t > m_callResultLobbyMatchList;
	std::vector<LobbyInfo> m_lobbies;

	void listLobbyData(CSteamID lobbyID);
	void extractLobbyData(CSteamID lobbyID, std::vector<DataPair>& data) const;

	void extractLobbyInfo(CSteamID lobbyId, LobbyInfo& lobbyInfo) const;

public:

	void addFilter_slotsAvailable(int slotsAvailable);
	void addCustomLobbiesSearchFilters();
	void addQuickmatchSearchFilters(MatchmakingFilterSettings filter);

	bool isSearchingForLobbies() const;

	const std::vector<LobbyInfo>& getLobbies() const;

	void findLobbies();

	void onLobbyMatchList(LobbyMatchList_t* pLobbyMatchList, bool bIOFailure);
};