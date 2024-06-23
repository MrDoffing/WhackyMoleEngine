#pragma once
#include "isteammatchmaking.h"

class LobbyListManager
{
public:
	struct DataPair {
		std::string key;
		std::string value;
	};
	struct MemberInfo {
		std::vector<DataPair> data;
	};
	struct LobbyInfo {
		CSteamID owner = k_steamIDNil;
		int playerCount = 0;
		int playerCapacity = 0;
		CSteamID gameServer = k_steamIDNil;
		std::vector<DataPair> data;
		std::vector<MemberInfo> members;

		std::string getLobbyDataWithKey(std::string key) const {
			for (size_t i = 0; i < data.size(); i++)
			{
				if (data[i].key == key)
					return data[i].value;
			}
			return ""; // key not found
		}
		int getLobbyDataWithKey_asInt(std::string key, int defaultValue = 0) const {
			std::string value = getLobbyDataWithKey(key);
			int out;
			if (key == "")
				out = defaultValue;
			else
				out = std::atoi(value.c_str());
			return out;
		}
		bool getLobbyDataWithKey_asBool(std::string key, bool defaultValue = false) const {
			std::string value = getLobbyDataWithKey(key);
			bool out;
			if (key == "")
				out = defaultValue;
			else
				out = (bool)std::atoi(value.c_str());
			return out;
		}
		float getLobbyDataWithKey_asFloat(std::string key, float defaultValue = 0.f) const {
			std::string value = getLobbyDataWithKey(key);
			float out;
			if (key == "")
				out = defaultValue;
			else
				out = (float)std::atof(value.c_str());
			return out;
		}
	};
private:
	CCallResult< LobbyListManager, LobbyMatchList_t > m_callResultLobbyMatchList;
	std::vector<LobbyInfo> m_lobbies;

	void listLobbyData(CSteamID lobbyID);
	void extractLobbyData(CSteamID lobbyID, std::vector<DataPair>& data) const;

	void extractLobbyInfo(CSteamID lobbyId, LobbyInfo& lobbyInfo) const;

public:

	bool isSearchingForLobbies() const;

	const std::vector<LobbyListManager::LobbyInfo>& getLobbies() const;

	void findLobbies();

	void onLobbyMatchList(LobbyMatchList_t* pLobbyMatchList, bool bIOFailure);
};