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
	template<typename CLASS>
	static ClassID createClassID();
protected:
	template<typename CLASS>
	void setupClassID();
	Identifier();
public:
	InstanceID getID() const;
	ClassID getClassID() const;
	template<typename CLASS>
	static ClassID checkClassID();
	bool operator==(const Identifier& other);
	bool operator!=(const Identifier& other);
};

template<typename CLASS>
inline ClassID Identifier::createClassID()
{
	static ClassID classID = (ClassID)s_classIDCounter++;
	return classID;
}

template<typename CLASS>
inline void Identifier::setupClassID()
{
	m_classID = createClassID<CLASS>();
}

template<typename CLASS>
ClassID Identifier::checkClassID() {
	return createClassID<CLASS>();
}

