#include "pch.h"
#include "I_Connection.h"

uint64 I_Connection::m_clientIdCounter = 1;

ClientID I_Connection::CreateClientID()
{
    return m_clientIdCounter++;
}
