#pragma once

typedef int InstanceID;
typedef int ClassID;

class Identifier
{
private:
	static int s_idCounter;
	static int s_classIDCounter;

	ClassID m_classID = (ClassID)-1; // -1 means invalid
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

