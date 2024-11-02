#pragma once
#include "DataStream.h"

class I_PacketSender 
{
private:
	virtual void _send(const DataStream& packet, bool reliable = true) = 0;
public:
	virtual DataStream createMessage(int id) const;
	void send(const DataStream& packet, bool reliable = true);
	void send(int id, bool reliable = true);
	template<typename STRUCT>
	void send(int id, const STRUCT& data, bool reliable = true);
};

template<typename STRUCT>
inline void I_PacketSender::send(int id, const STRUCT& data, bool reliable)
{
	DataStream packet = createMessage(id);
	packet << data;
	send(packet, reliable);
}
