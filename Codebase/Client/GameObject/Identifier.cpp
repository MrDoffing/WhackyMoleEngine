#include "pch.h"
#include "Identifier.h"

int Identifier::s_idCounter;

Identifier::Identifier()
{
	m_id = CreateID();
}

int Identifier::CreateID()
{
	return (InstanceID)s_idCounter++;
}

InstanceID Identifier::getID() const 
{
	return m_id;
}

bool Identifier::operator==(const Identifier& other) 
{
	return m_id == other.m_id;
}

bool Identifier::operator!=(const Identifier& other) 
{
	return !operator==(other);
}