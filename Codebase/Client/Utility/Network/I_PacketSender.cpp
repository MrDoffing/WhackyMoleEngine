#include "pch.h"
#include "I_PacketSender.h"

DataStream I_PacketSender::createMessage(int id) const
{
    DataStream packet;
    packet << id;
    return packet;
}

void I_PacketSender::send(const DataStream& packet, bool reliable)
{
    _send(packet, reliable);
}

void I_PacketSender::send(int id, bool reliable)
{
    DataStream packet = createMessage(id);
    send(packet, reliable);
}
