#pragma once
#include "DataStream.h"

class I_ServerConnectionCallback {
public:
	virtual void onConnect() = 0;
	virtual void onConnectAttemptFailure() = 0;
	virtual void onDisconnect() = 0;
	virtual void onMessage(int id, DataStream packet) = 0;
};