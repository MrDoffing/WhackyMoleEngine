#pragma once
#include "I_LobbyMatch.h"
#include "I_LobbyCallback.h"
#include "Lobby_Group.h"
#include "MatchmakingManager.h"
#include "I_Matchmaking.h"
#include "CountDownTimer.h"

enum class LobbyMatchType {
	None,
	Sandbox,
	Online,
	Tutorial,
	ChallengeMode,
	LENGTH
};
static std::string LobbyMatchTypeToString(LobbyMatchType type) {
	switch (type)
	{
	case LobbyMatchType::None: return "None";
	case LobbyMatchType::Sandbox: return "Sandbox";
	case LobbyMatchType::Online: return "Online";
	case LobbyMatchType::Tutorial: return "Tutorial";
	case LobbyMatchType::ChallengeMode: return "ChallengeMode";
	default: return "Unknown";
	}
}

class LobbyManager : private I_Matchmaking {
private:

	LobbyMatchType m_type = LobbyMatchType::None;
	std::array<std::unique_ptr<I_LobbyMatch>, (int)LobbyMatchType::LENGTH> m_lobbyTypes;

	I_LobbyCallback* m_lobbyOnline = nullptr;

	std::unique_ptr<Lobby_Group> m_lobbyGroup;

	MatchmakingManager m_matchmakingManager;

	CLobbyID m_lobbyJoinRequestId = k_steamIDNil; // Lobby ID of the lobby request we are trying to join (received from OnGameLobbyJoinRequest)

	I_LobbyMatch& getActive() const;

	STEAM_CALLBACK(LobbyManager, OnGameLobbyJoinRequest, GameLobbyJoinRequested_t);

	STEAM_CALLBACK(LobbyManager, OnLobbyEnter, LobbyEnter_t);
	STEAM_CALLBACK(LobbyManager, OnLobbyDataUpdate, LobbyDataUpdate_t);

	STEAM_CALLBACK(LobbyManager, OnPersonaStateChange, PersonaStateChange_t);
	STEAM_CALLBACK(LobbyManager, OnLobbyChatMsg, LobbyChatMsg_t);
	STEAM_CALLBACK(LobbyManager, OnLobbyChatUpdate, LobbyChatUpdate_t);

	I_LobbyCallback* getLobbyCallback(CLobbyID lobbyId);

	/*
	* Non-host member will leave group.
	* Used for when non-host member makes an executive call, which is not allowed in groups.
	*/
	void handleNonGroupHostExecutiveCall();
	/*
	* Member will leave group.
	* Used for when any member makes a prohibited call.
	*/
	void handleProhibitedGroupExecutiveCall();

private:

	// Cooldown for sending Steam invites (overlay and direct invites)
	std::unique_ptr<CooldownTimer> m_inviteCooldown;
	float m_inviteCooldownDurationSeconds = 3.0f;

	/* I_Matchmaking Interface */
	void setFilterSettings(const MatchmakingFilterSettings& filter) override;
	void startMatchmaking() override;
	void stopMatchmaking() override;
	MatchmakingState getMatchmakingState() const override;
	std::wstring getMatchmakingFeedback() const override;
	float getMatchmakingDuration() const override;

public:

	/*
	* Returns true if lobby is created and has been connected to.
	* If an online lobby, then it might take a sec for player to actually connect.
	*/
	bool isConnectedToMatchLobby() const;
	LobbyStatus getMatchLobbyStatus() const;
	LobbyMatchType getType() const;
	/*
	* Returns lobby communication interface.
	* If type is None, it will return dummy interface.
	* Note: Might not be connected to lobby yet. Check with isConnectedToLobby().
	*/
	I_LobbyMatchCom& getLobby() const;

	//Join lobby (online)
	void joinMatchLobby(CLobbyID id, bool ignoreGroupLogic = false);

	// Leave lobby (sandbox/online)
	void leaveMatchLobby(bool ignoreGroupLogic = false);

	// Create lobby (online)
	void createMatchLobby(const LobbyCreationInfo& lobbyCreationInfo);
	// Create lobby (sandbox)
	void createLobby_Sandbox();
	// Create lobby (tutorial)
	void createLobby_Tutorial();
	// Create lobby (challenge mode)
	void createLobby_ChallengeMode();

	void inviteToMatchLobby();
	void inviteToMatchLobby(CSteamID steamIdInvitee);

	void createGroupLobby();
	void leaveGroupLobby();
	void inviteToGroupLobby();
	void inviteToGroupLobby(CSteamID steamIdInvitee);
	LobbyGroupInfo getGroupInfo() const;

	void update(float dt);
	
	void imGuiProperties();

	bool isReadyToDisplayLobby() const;

	I_Matchmaking& getMatchmaker() { return *this; }

	// Returns true if an invite can currently be sent (cooldown complete)
	bool canSendInvite() const;

	LobbyManager();
	~LobbyManager() = default;
};
