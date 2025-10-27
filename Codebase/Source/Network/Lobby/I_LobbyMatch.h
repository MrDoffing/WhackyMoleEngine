#pragma once
#include "I_Lobby.h"
#include "I_LobbyMatchCom.h"

class I_LobbyMatch : public I_Lobby, public I_LobbyMatchCom {
public:
	I_LobbyMatch() = default;
	virtual ~I_LobbyMatch() = default;
};