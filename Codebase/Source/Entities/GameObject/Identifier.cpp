#include "pch.h"
#include "Identifier.h"

int Identifier::s_idCounter;
int Identifier::s_classIDCounter;

Identifier::Identifier(ClassID classID)
{
	m_id = CreateID();
	m_classID = classID;
}

int Identifier::CreateID()
{
	return (InstanceID)s_idCounter++;
}

InstanceID Identifier::getID() const 
{
	return m_id;
}

ClassID Identifier::getClassID() const
{
	return m_classID;
}

bool Identifier::operator==(const Identifier& other) 
{
	return m_id == other.m_id;
}

bool Identifier::operator!=(const Identifier& other) 
{
	return !operator==(other);
}