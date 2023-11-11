#pragma once

typedef int InstanceID;
#define INSTANCE_ID_NULL -1
typedef int ClassID;
#define CLASS_ID_NULL -1

class Identifier
{
private:
	static int s_idCounter;
	static int s_classIDCounter;

	ClassID m_classID = CLASS_ID_NULL; // -1 means invalid
	InstanceID m_id;

	static InstanceID CreateID();
protected:
	Identifier(ClassID classID);
public:
	InstanceID getID() const;
	ClassID getClassID() const;
	/* Returns ClassID for template class */
	template<typename CLASS>
	static ClassID GetClassID();
	bool operator==(const Identifier& other);
	bool operator!=(const Identifier& other);
};

template<typename CLASS>
inline ClassID Identifier::GetClassID()
{
	static ClassID classID = (ClassID)s_classIDCounter++;
	return classID;
}

